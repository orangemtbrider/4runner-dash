// =====================================================================
//  boot_player.h: plays a custom boot video at power-on
// =====================================================================
// The video is rendered on a Mac by tools/bootvideo/render.py, which writes
// boot_video_data.h (one per dash, not shared on GitHub). Each frame holds
// only the strips of the screen that changed, stored as small JPEGs. They are
// decoded by the ESP32's built-in JPEG decoder (in ROM, no library needed) and
// dithered from 24-bit to the screen's 16-bit colour, so gradients stay smooth.
// The Mac preview uses the same dither, so it shows what the screen shows.
//
// RAM while it plays: about 14 KB, freed when it ends. Frames are paced to
// the video's frame rate; if decoding is slower, the video simply runs a
// little longer (no frame is skipped, because each frame builds on the last).
// After a late frame the clock restarts from that frame, so the frames after
// it keep their normal spacing instead of rushing to catch up (heavy fade-in
// frames used to stall and then let the next few play back-to-back).
// lastLate / lastWorstMs report how many frames ran late and the slowest one.
//
// Fade-in (HKV2 videos): a fade from black redraws the whole screen every frame,
// and the ROM decoder manages only ~6-7 full-screen frames a second (154 ms
// measured), so fades stutter. pack_frames.py --fade-in N replaces the first N
// frames with the finished picture and stores N in the header; the player draws
// that picture with the backlight off, then raises the backlight over N frames.
// Same look, almost no decoding.
// ---------------------------------------------------------------------
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <rom/tjpgd.h>

namespace bootvid {

typedef void     (*PushFn)(int x, int y, uint16_t *pix, int w, int h);
typedef uint32_t (*MillisFn)();
typedef void     (*IdleFn)();
typedef void     (*BacklightFn)(float level);   // 0 = off .. 1 = the dash's normal brightness

static const int POOL_BYTES = 4096;     // decoder working memory
static int      lastLate = 0;           // frames that took longer than one frame time
static uint32_t lastWorstMs = 0;        // slowest frame (decode + draw), ms
static const int MAX_W = 320, MAX_ROWS = 16;
// 4x4 ordered dither; must match BAYER in tools/bootvideo/render.py
static const uint8_t DITHER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

struct Src {
  const uint8_t *p; uint32_t left;      // JPEG bytes still to read
  int ox, oy, w;                        // where this strip goes on screen, its width
  uint16_t *rows;                       // one row of decoded blocks
  PushFn push;
};

static UINT jpgIn(JDEC *jd, BYTE *buf, UINT n) {
  Src *s = (Src *)jd->device;
  if (n > s->left) n = s->left;
  if (buf) memcpy(buf, s->p, n);
  s->p += n; s->left -= n;
  return n;
}

// Called per 8x8 block, left to right, top to bottom. Blocks are collected
// into one row and sent to the screen when the row is complete.
static UINT jpgOut(JDEC *jd, void *bitmap, JRECT *r) {
  Src *s = (Src *)jd->device;
  int bw = r->right - r->left + 1, bh = r->bottom - r->top + 1;
  if (bh > MAX_ROWS || r->right >= s->w) return 0;
  const uint8_t *c = (const uint8_t *)bitmap;      // RGB888
  for (int y = 0; y < bh; y++) {
    int sy = s->oy + r->top + y;
    uint16_t *dst = s->rows + y * s->w + r->left;
    for (int x = 0; x < bw; x++, c += 3) {
      uint8_t d = DITHER[((sy & 3) << 2) | ((s->ox + r->left + x) & 3)];
      int R = c[0] + (d >> 1), G = c[1] + (d >> 2), B = c[2] + (d >> 1);
      if (R > 255) R = 255;
      if (G > 255) G = 255;
      if (B > 255) B = 255;
      dst[x] = (uint16_t)(((R & 0xF8) << 8) | ((G & 0xFC) << 3) | (B >> 3));
    }
  }
  if (r->right == s->w - 1) s->push(s->ox, s->oy + r->top, s->rows, s->w, bh);
  return 1;
}

static inline uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static inline uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }

// Play the video. Returns frames shown, -1 if memory is short or the data is
// not a boot video (then nothing was drawn), -2 if the data is cut short.
// Backlight level for a fade-in `t` of the way through (0..1): eased like the
// rendered fades, then squared-ish because the backlight is linear light and
// pixel values are gamma-encoded.
static inline float fadeLevel(float t) {
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  float e = t * t * (3 - 2 * t);
  return e * e * (0.5f + 0.5f * e);   // ~e^2.2 without powf
}

inline int play(const uint8_t *v, uint32_t len, PushFn push, MillisFn ms, IdleFn idle,
                BacklightFn bl = nullptr) {
  if (len < 12) return -1;
  bool v2 = memcmp(v, "HKV2", 4) == 0;
  if (!v2 && memcmp(v, "HKV1", 4) != 0) return -1;
  if (v2 && len < 14) return -1;
  int fps = rd16(v + 8), frames = rd16(v + 10);
  int fade = (v2 && bl) ? rd16(v + 12) : 0;           // frames of backlight fade-in
  if (rd16(v + 4) > MAX_W || fps < 1) return -1;
  void *pool = malloc(POOL_BYTES);
  uint16_t *rows = (uint16_t *)malloc(sizeof(uint16_t) * MAX_W * MAX_ROWS);
  if (!pool || !rows) { free(pool); free(rows); return -1; }
  uint32_t fadeMs = fade > 0 ? (uint32_t)fade * 1000u / (uint32_t)fps : 0, fadeStart = 0;
  bool fading = false;
  if (fade > 0) bl(0);
  uint32_t pos = v2 ? 14 : 12, start = ms();
  int shown = 0, result = 0, base = 0;  // frame `base` is due at `start`
  lastLate = 0; lastWorstMs = 0;
  for (int f = 0; f < frames && result == 0; f++) {
    uint32_t due = start + (uint32_t)(f - base) * 1000u / (uint32_t)fps;
    while ((int32_t)(ms() - due) < 0) {
      if (fading) {
        uint32_t el = ms() - fadeStart;
        bl(fadeLevel((float)el / (float)fadeMs));
        if (el >= fadeMs) fading = false;
      }
      idle();
    }
    uint32_t t0 = ms();
    if ((int32_t)(t0 - due) > 1000 / fps) {   // more than a frame behind: no catch-up burst
      start = t0; base = f; lastLate++;
    }
    if (pos + 2 > len) { result = -2; break; }
    int nr = rd16(v + pos); pos += 2;
    for (int i = 0; i < nr; i++) {
      if (pos + 8 > len) { result = -2; break; }
      int x = rd16(v + pos), y = rd16(v + pos + 2);
      uint32_t n = rd32(v + pos + 4);
      pos += 8;
      if (n > len - pos) { result = -2; break; }
      Src s = { v + pos, n, x, y, 0, rows, push };
      JDEC jd;
      if (jd_prepare(&jd, jpgIn, pool, POOL_BYTES, &s) == JDR_OK && x + (int)jd.width <= MAX_W) {
        s.w = jd.width;
        jd_decomp(&jd, jpgOut, 0);
      }
      pos += n;
    }
    uint32_t took = ms() - t0;
    if (took > lastWorstMs) lastWorstMs = took;
    if (f == 0 && fade > 0) {           // first picture is up (still dark): start the fade
      fadeStart = start = ms(); base = 0; fading = true;
    }
    shown++;
    idle();
  }
  if (fade > 0) bl(1);                  // never leave the screen dark, even on bad data
  free(pool); free(rows);
  return result ? result : shown;
}

}  // namespace bootvid
