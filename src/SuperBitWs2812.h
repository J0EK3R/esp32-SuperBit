/*
 * SuperBitWs2812.h - the one function that puts bytes on a WS2812 data line.
 *
 * Kept separate so the pixel logic (SuperBitRgb.cpp) is host-testable: the unit tests link a
 * recording fake of this function, the ESP32 build links SuperBitWs2812_esp32.cpp (RMT).
 */
#ifndef SUPERBIT_WS2812_H
#define SUPERBIT_WS2812_H

#include <stddef.h>
#include <stdint.h>

/**
 * Sends `len` bytes (G R B per LED, or R G B) to the WS2812 strip on `gpio`, MSB first, and
 * returns after the line has been idle long enough to latch (>= 80 us).
 * Returns false when the peripheral or pin could not be set up.
 */
bool superbitWs2812Write(int gpio, const uint8_t* bytes, size_t len);

/** Releases the peripheral that was set up for `gpio` (no-op if none). */
void superbitWs2812Release(int gpio);

#endif
