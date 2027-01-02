#pragma once
#include <Arduino.h>
#define SPI_MODE0 0
struct SPISettings { SPISettings(uint32_t, uint8_t, uint8_t) {} };
struct FakeSPI { void begin(int, int, int, int); void end(); void beginTransaction(const SPISettings&) {} void endTransaction() {} void transfer(uint8_t); void writeBytes(const uint8_t*, size_t); };
extern FakeSPI SPI;
