// Simulator version of the GFX library header: the real library's drawing code
// (Arduino_GFX, Arduino_TFT, Arduino_ILI9341) runs unchanged, but its "SPI bus"
// is SimBus below, which plays the ILI9341 chip: it keeps the column/page
// address window and stores the pixels the library sends into a 320x240 frame.
#pragma once
#include "Arduino_DataBus.h"
#include "Arduino_GFX.h"
#include "Arduino_TFT.h"
#include "display/Arduino_ILI9341.h"

namespace sim {
extern uint16_t fb[240][320];   // what the screen shows, RGB565
}

class Arduino_ESP32SPI : public Arduino_DataBus {
 public:
  Arduino_ESP32SPI(int8_t, int8_t, int8_t, int8_t, int8_t, uint8_t) {}
  bool begin(int32_t = 0, int8_t = 0) override { return true; }
  void beginWrite() override {}
  void endWrite() override {}
  void writeCommand(uint8_t c) override { cmd = c; argN = 0; if (c == 0x2C) { px = x0; py = y0; half = false; } }
  void writeCommand16(uint16_t c) override { writeCommand((uint8_t)c); }
  void writeCommandBytes(uint8_t *d, uint32_t n) override { while (n--) writeCommand(*d++); }
  void write(uint8_t b) override {
    if (cmd == 0x2C) {                      // pixel data comes as high byte, low byte
      if (!half) { hi = b; half = true; } else { half = false; pixel((uint16_t)(hi << 8) | b); }
    } else if (cmd == 0x2A || cmd == 0x2B) {
      if (argN < 4) args[argN++] = b;
      if (argN == 4) {
        uint16_t a = (args[0] << 8) | args[1], e = (args[2] << 8) | args[3];
        if (cmd == 0x2A) { x0 = a; x1 = e; } else { y0 = a; y1 = e; }
      }
    }
  }
  void write16(uint16_t d) override { write(d >> 8); write(d & 0xFF); }
  void writeRepeat(uint16_t p, uint32_t n) override { while (n--) write16(p); }
  void writeBytes(uint8_t *d, uint32_t n) override { while (n--) write(*d++); }
  void writePixels(uint16_t *d, uint32_t n) override { while (n--) write16(*d++); }
 private:
  void pixel(uint16_t c) {
    if (px < 320 && py < 240) sim::fb[py][px] = c;
    if (++px > x1) { px = x0; if (++py > y1) py = y0; }
  }
  uint8_t cmd = 0, argN = 0, args[4] = {0}, hi = 0;
  bool half = false;
  uint16_t x0 = 0, x1 = 319, y0 = 0, y1 = 239, px = 0, py = 0;
};
