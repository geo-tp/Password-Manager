#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#define PROGMEM
#define IRAM_ATTR
inline uint32_t fakeMillis = 0;
inline uint32_t millis() { return fakeMillis; }
inline void (*onDelay)(unsigned long) = nullptr;
inline void delay(unsigned long ms) { if (onDelay) onDelay(ms); }
