#pragma once
#include "SPI.h"
struct TS_Point { int16_t x = 0, y = 0, z = 0; };
struct XPT2046_Touchscreen {
  XPT2046_Touchscreen(int, int = 255) {}
  bool begin(SPIClass &) { return true; }
  void setRotation(int) {}
  bool tirqTouched() { return false; }
  bool touched() { return false; }
  TS_Point getPoint() { return TS_Point(); }
};
