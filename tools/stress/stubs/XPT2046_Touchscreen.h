// Stress-harness touch screen: the harness presses it (raw touch-chip units)
#pragma once
#include "SPI.h"
extern bool simTouchOn; extern int simTouchRawX, simTouchRawY;
struct TS_Point { int16_t x = 0, y = 0, z = 0; };
struct XPT2046_Touchscreen {
  XPT2046_Touchscreen(int, int = 255) {}
  bool begin(SPIClass &) { return true; }
  void setRotation(int) {}
  bool tirqTouched() { return simTouchOn; }
  bool touched() { return simTouchOn; }
  TS_Point getPoint() { TS_Point p; p.x = simTouchRawX; p.y = simTouchRawY; p.z = 1000; return p; }
};
