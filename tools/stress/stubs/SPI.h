#pragma once
#define HSPI 2
#define VSPI 3
#define SPI_MODE0 0
struct SPIClass { SPIClass(int = 0) {} void begin(int = 0, int = 0, int = 0, int = 0) {} };
