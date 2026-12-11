#!/usr/bin/env python3
"""Pack frames made with any tool (After Effects, Blender, HyperFrames, headless
Chrome, ...) into a Hakari Gauge boot video. See BOOT_SCENES_AGENT_GUIDE.md.

Input: a folder of numbered PNG or JPG frames at 4:3 (320x240 or larger, e.g.
960x720), in play order, at --fps (default 15). Each is resized to 320x240
and packed with render.py's packer, so the dash plays it like any other scene.

Usage:
  pack_frames.py FRAMES_DIR --label NAME --out DIR [--fps 15] [--quality 88] [--fade-in N] [--install]
  writes DIR/preview.mp4, DIR/poster.png, DIR/boot_video_data.h
  --fade-in N: the first N frames are a fade from black. They are replaced by
  frame N (the finished picture) and the dash raises its backlight over N
  frames instead, because full-screen fades decode at only ~6-7 fps (they
  stutter). Writes an HKV2 video; needs firmware with HKV2 support.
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
    if fade:
        lum = [float(f.mean()) for f in frames[:fade + 1]]
        print(f"fade-in: frames 1-{fade} replaced by frame {fade + 1}; mean brightness " + " ".join(f"{x:.1f}" for x in lum))
        if lum[0] > 0.25 * max(lum[-1], 1):
            print("warning: frame 1 is not near black; is this really a fade from black?")
        frames[:fade] = [frames[fade]] * fade
    R.FPS = a.fps                      # pack() writes R.FPS into the blob header
    blob, shown = R.pack(frames, a.quality)
    if fade:                           # HKV2: same as HKV1 plus u16 fade-in frames after the header
        assert blob[:4] == b"HKV1"
        blob = b"HKV2" + bytes(blob[4:12]) + fade.to_bytes(2, "little") + bytes(blob[12:])
    os.makedirs(a.out, exist_ok=True)
    hdr = os.path.join(a.out, "boot_video_data.h")
    R.write_header(blob, hdr, a.label, None)
    screen = [R.to_rgb565_dithered(f) for f in shown]
    for i in range(fade):              # preview shows the backlight fade: the dash sets the
        t = i / fade                   # backlight to ~e^2.2 (linear light), which looks like
        e = t * t * (3 - 2 * t)        # pixel values scaled by e
        screen[i] = (screen[i].astype(np.float32) * e).astype(np.uint8)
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
