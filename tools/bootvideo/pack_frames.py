#!/usr/bin/env python3
"""Pack frames made with any tool (After Effects, Blender, HyperFrames, headless
Chrome, ...) into a Hakari Gauge boot video. See BOOT_SCENES_AGENT_GUIDE.md.

Input: a folder of numbered PNG or JPG frames at 4:3 (320x240 or larger, e.g.
960x720), in play order, at --fps (default 15). Each is resized to 320x240
and packed with render.py's packer, so the dash plays it like any other scene.

Usage:
  pack_frames.py FRAMES_DIR --label NAME --out DIR [--fps 15] [--quality 88] [--fade-in N] [--install]
  writes DIR/preview.mp4, DIR/poster.png, DIR/boot_video_data.h
  --fade-in N: the first N frames are a fade from black. Full-screen fades
  decode at only ~6-7 fps on the dash (they stutter), so the fade is moved to
  the backlight: each fade frame's brightness (gain) is measured and stored,
  and the frame is brightened back to full, so it differs from the next only
  where something moves (e.g. a truck rolling in). The dash sets the
  backlight to each frame's gain. Writes an HKV2 video; needs firmware with HKV2 support.
  --install copies boot_video_data.h into FourRunnerDash/ (not shared on GitHub)
"""
import argparse, glob, os, shutil, subprocess, sys, tempfile
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import render as R

BUDGET = 750 * 1024   # see the guide: ~800 KB is free in the 2,031,616-byte app slot


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("frames")
    ap.add_argument("--label", required=True, help="scene name written into the header comment (no customer names)")
    ap.add_argument("--out", required=True)
    ap.add_argument("--fps", type=int, default=15)
    ap.add_argument("--quality", type=int, default=88)
    ap.add_argument("--fade-in", type=int, default=0, metavar="N",
                    help="first N frames are a fade from black: play it with the backlight instead")
    ap.add_argument("--install", action="store_true")
    a = ap.parse_args()
    paths = sorted(p for p in glob.glob(os.path.join(a.frames, "*")) if p.lower().endswith((".png", ".jpg", ".jpeg")))
    if not paths:
        sys.exit(f"no PNG/JPG frames in {a.frames}")
    if len(paths) > 65535:
        sys.exit("too many frames")
    frames = []
    for p in paths:
        im = Image.open(p).convert("RGB")
        if abs(im.width * 3 - im.height * 4) > im.width // 50:
            print(f"warning: {os.path.basename(p)} is {im.width}x{im.height}, not 4:3; it will be stretched")
        if im.size != (R.W, R.H):
            im = im.resize((R.W, R.H), Image.LANCZOS)
        frames.append(np.asarray(im, np.uint8))
    fade = a.fade_in
    if fade < 0 or fade >= len(frames):
        sys.exit("--fade-in must be at least 0 and less than the number of frames")
    gains = []
    if fade:
        # Gain of each fade frame against the finished picture (frame N+1): the median
        # ratio over its brighter pixels, so moving things (a truck rolling in) don't skew it.
        ref = frames[fade].astype(np.float32)
        lit = ref > 30
        flt = [f.astype(np.float32) for f in frames[:fade]]
        gains = [min(max(float(np.median(f[lit] / ref[lit])) if lit.any() else 1.0, 0.0), 1.0) for f in flt]
        # Each fade frame brightened back to full, so it differs from the next only
        # where things move. Frames too dark to see (backlight under ~3%) repeat the
        # first visible one: brightening them would only amplify noise.
        vis = next((k for k, g in enumerate(gains) if g >= 0.2), fade)

        def unfade(f, g):
            # Per channel, map each faded level back to the finished picture's level
            # (median over pixels), since a fade is not exactly a multiply.
            if g >= 0.999:
                return f.astype(np.uint8)
            out = np.empty_like(f)
            for c in range(3):
                fc, rc = f[..., c].astype(np.int32), ref[..., c]
                lut = np.arange(256, dtype=np.float32) / max(g, 0.2)
                sums = np.bincount(fc.ravel(), rc.ravel(), 256)
                cnts = np.bincount(fc.ravel(), minlength=256)
                ok = cnts >= 20
                lut[ok] = sums[ok] / cnts[ok]
                lut = np.maximum.accumulate(lut)          # keep it monotonic
                out[..., c] = lut[fc]
            return np.clip(out, 0, 255).astype(np.uint8)

        full = [unfade(f, g) for f, g in zip(flt, gains)]
        # Brightening also amplifies the source's dark-frame noise, and fades are not
        # exactly a multiply (tone errors up to ~15 levels), which would make every
        # block "changed" (full-screen redraws again). An 8x8 block takes the new
        # frame only if something really moved there (grid lines, the truck).
        refu = frames[fade]
        def blocks(x, y):
            d = np.abs(x.astype(np.int16) - y.astype(np.int16)).max(axis=2)
            h, w = d.shape
            return d.reshape(h // 8, 8, w // 8, 8).max(axis=(1, 3))
        def up(m):
            return np.repeat(np.repeat(m, 8, 0), 8, 1)[..., None]
        def settle(prev, cur):
            # Blocks that already look like the finished picture take its exact
            # pixels (nothing left to redraw when the real frames start); blocks
            # where a real edge moved (> 64 levels: the truck, grid lines) take the
            # new frame; the rest keep what is on screen.
            final = blocks(cur, refu) <= 64
            moved = blocks(cur, prev) > 64
            return np.where(up(final), refu, np.where(up(moved), cur, prev))
        prev = None
        for k in range(fade):
            cur = full[max(k, vis)] if vis < fade else frames[fade]
            prev = settle(refu if prev is None else prev, cur)
            frames[k] = prev
        print(f"fade-in: {fade} frames, gains " + " ".join(f"{g:.2f}" for g in gains)
              + f"; frames 1-{vis} share frame {vis + 1}'s picture")
        if gains[0] > 0.25:
            print("warning: frame 1 is not near black; is this really a fade from black?")
    R.FPS = a.fps                      # pack() writes R.FPS into the blob header
    blob, shown = R.pack(frames, a.quality)
    if fade:   # HKV2 = HKV1 header, u16 fade frames, one gain byte per fade frame, then the frames
        assert blob[:4] == b"HKV1"
        blob = (b"HKV2" + bytes(blob[4:12]) + fade.to_bytes(2, "little")
                + bytes(round(g * 255) for g in gains) + bytes(blob[12:]))
    os.makedirs(a.out, exist_ok=True)
    hdr = os.path.join(a.out, "boot_video_data.h")
    R.write_header(blob, hdr, a.label, None)
    screen = [R.to_rgb565_dithered(f) for f in shown]
    for i in range(fade):              # preview shows the backlight fade: the dash sets the backlight
        # to gain^2.2 (linear light), which looks like pixel values scaled by gain
        screen[i] = (screen[i].astype(np.float32) * round(gains[i] * 255) / 255).astype(np.uint8)
    Image.fromarray(screen[-1]).resize((R.W * 3, R.H * 3), Image.LANCZOS).save(os.path.join(a.out, "poster.png"))
    with tempfile.TemporaryDirectory() as td:
        for i, f in enumerate(screen + [screen[-1]] * a.fps):
            Image.fromarray(f).save(os.path.join(td, f"f{i:04d}.png"))
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", str(a.fps), "-i", os.path.join(td, "f%04d.png"),
                        "-vf", "scale=960:720:flags=lanczos", "-r", "30", "-c:v", "libx264", "-pix_fmt", "yuv420p",
                        "-crf", "16", os.path.join(a.out, "preview.mp4")], check=True)
    kb = len(blob) / 1024
    print(f"{a.label}: {len(frames)} frames, {len(frames) / a.fps:.1f} s, {kb:.0f} KB packed -> {a.out}")
    if len(blob) > BUDGET:
        print(f"warning: over the {BUDGET // 1024} KB budget; it may not fit next to the firmware. "
              "Lower --quality, shorten it, or keep more of the frame still.")
    if a.install:
        shutil.copy(hdr, os.path.join(R.SKETCH, "boot_video_data.h"))
        print("installed FourRunnerDash/boot_video_data.h")


if __name__ == "__main__":
    main()
