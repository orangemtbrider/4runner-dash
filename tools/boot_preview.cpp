// Mac-side preview of the startup animation. boot_preview.sh pulls the
// BOOTANIM_CORE block out of FourRunnerDash.ino into core.inc, so this
// renders exactly the code that runs on the board, through the same
// band-by-band redraw logic, into a simulated 320x240 RGB565 screen.
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "core.inc"
#include "glcdfont.h"   // the board's built-in 5x7 font, copied in by boot_preview.sh

static uint16_t screen[240][320];
static int frameNo = 0;
static float fps = 30.0f;
static const char *outDir = ".";

static float now() { return frameNo / fps; }
static void push(int x, int y, uint16_t *pix, int w, int h) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (x + i >= 0 && x + i < 320 && y + j >= 0 && y + j < 240) screen[y + j][x + i] = pix[j * w + i];
}
static void tick() {
  char name[512];
  snprintf(name, sizeof name, "%s/f%04d.ppm", outDir, frameNo);
  FILE *f = fopen(name, "wb");
  if (!f) { fprintf(stderr, "Can't write %s (does the folder exist?)\n", name); exit(1); }
  fprintf(f, "P6\n320 240\n255\n");
  for (int y = 0; y < 240; y++)
    for (int x = 0; x < 320; x++) {
      uint16_t c = screen[y][x];   // expand RGB565 the way the panel shows it
      unsigned char p[3] = { (unsigned char)(((c >> 11) & 31) * 255 / 31),
                             (unsigned char)(((c >> 5) & 63) * 255 / 63),
                             (unsigned char)((c & 31) * 255 / 31) };
      fwrite(p, 1, 3, f);
    }
  fclose(f);
  frameNo++;
}

// The board's default font at size s (5x7 glyphs, 6 px advance), like gfx->print
static void text(const char *str, int cx, int y, int s, uint16_t col) {
  int x = cx - (int)strlen(str) * 6 * s / 2;
  for (; *str; str++, x += 6 * s)
    for (int c = 0; c < 5; c++) {
      uint8_t line = font[(unsigned char)*str * 5 + c];
      for (int r = 0; r < 8; r++)
        if (line & (1 << r))
          for (int a = 0; a < s; a++)
            for (int b = 0; b < s; b++) {
              int px = x + c * s + a, py = y + r * s + b;
              if (px >= 0 && px < 320 && py >= 0 && py < 240) screen[py][px] = col;
            }
    }
}

// The connection screen as splash() draws it (mirror any layout change there)
static void titlePreview() {
  const uint16_t BG = 0x0862;   // theme.h C_BG (mirror it if that changes)
  for (auto &row : screen) for (auto &p : row) p = BG;
  if (!bootanim::drawWordmark(-153.5f, 20, 66, push, BG)) return;
  text("D  A  S  H", 160, 74, 2, 0x05FF);
  text("Connecting...", 160, 120, 2, 0xFFFF);
  text("Looking for OBDII", 160, 150, 1, 0x8410);
  frameNo = 9999;   // written as f9999.ppm
  tick();
}

int main(int argc, char **argv) {
  if (argc > 1) outDir = argv[1];
  if (argc > 2) fps = (float)atof(argv[2]);
  int frames = bootanim::run(now, push, tick);
  printf("rendered %d frames (%d captured at %.0f fps)\n", frames, frameNo, fps);
  titlePreview();
  return frames > 0 ? 0 : 1;
}
