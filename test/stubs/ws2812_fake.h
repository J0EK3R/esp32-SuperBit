/*
 * ws2812_fake.h - recording fake of superbitWs2812Write() for the host tests.
 * The real function (RMT) lives in src/SuperBitWs2812_esp32.cpp which is not built on the host.
 */
#ifndef SUPERBIT_TEST_WS2812_FAKE_H
#define SUPERBIT_TEST_WS2812_FAKE_H

#include <cstdint>
#include <vector>

namespace fake {
extern std::vector<std::vector<uint8_t>> ws2812Writes;  // payload of every write
extern int ws2812Gpio;                                  // GPIO of the last write
extern bool ws2812Ok;                                   // result returned by the fake
extern int ws2812Releases;                              // number of release calls
/** Clears the recorder. */
void ws2812Reset();
}  // namespace fake

#endif
