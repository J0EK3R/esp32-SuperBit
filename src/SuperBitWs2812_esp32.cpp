/*
 * SuperBitWs2812_esp32.cpp - WS2812 output through the ESP32 RMT peripheral.
 *
 * The only file that calls RMT functions. Uses the RMT API of arduino-esp32 3.x / 4.x
 * (rmtInit / rmtWrite / rmtDeinit, identical in 3.3.13 and 4.0.0). The RMT hardware times the
 * bits, so WiFi or interrupts cannot distort them (unlike bit-banging).
 * Timing at a 10 MHz tick (0.1 us): bit 0 = 0.4 us high + 0.85 us low, bit 1 = 0.8 us high +
 * 0.45 us low (WS2812B datasheet, tolerance +-0.15 us); latch = 80 us low.
 */
#include <Arduino.h>

#include "SuperBitWs2812.h"

#if defined(ARDUINO_ARCH_ESP32) && SOC_RMT_SUPPORTED

namespace {
const uint32_t kTickHz = 10000000;        // 10 MHz -> 0.1 us per tick
const size_t kMaxBytes = 12;              // 4 LEDs * 3 bytes (the library never sends more)
const uint32_t kWriteTimeoutMs = 20;      // 96 bits take ~0.12 ms; generous for a loaded system
const unsigned int kLatchUs = 80;         // low time after the last bit that latches the colours

int g_gpio = -1;  // pin the RMT channel is currently set up for

/** One RMT symbol: `highTicks` high followed by `lowTicks` low. */
rmt_data_t symbol(uint16_t highTicks, uint16_t lowTicks) {
  rmt_data_t s;
  s.level0 = 1;
  s.duration0 = highTicks;
  s.level1 = 0;
  s.duration1 = lowTicks;
  return s;
}
}  // namespace

bool superbitWs2812Write(int gpio, const uint8_t* bytes, size_t len) {
  if (len > kMaxBytes) return false;
  if (g_gpio != gpio) {
    superbitWs2812Release(g_gpio);  // moving to another pin: free the old channel first
    // Two memory blocks hold the 96 symbols of four LEDs on every chip variant (48 or 64 per block).
    if (!rmtInit(gpio, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, kTickHz)) return false;
    g_gpio = gpio;
  }
  rmt_data_t items[kMaxBytes * 8];
  size_t n = 0;
  for (size_t i = 0; i < len; i++) {
    for (int bit = 7; bit >= 0; bit--) {  // MSB first
      items[n++] = (bytes[i] >> bit) & 1 ? symbol(8, 4) : symbol(4, 8);
    }
  }
  const bool ok = rmtWrite(gpio, items, n, kWriteTimeoutMs);
  delayMicroseconds(kLatchUs);  // the line idles low; wait for the latch time before returning
  return ok;
}

void superbitWs2812Release(int gpio) {
  if (gpio >= 0 && gpio == g_gpio) {
    rmtDeinit(gpio);
    g_gpio = -1;
  }
}

#endif
