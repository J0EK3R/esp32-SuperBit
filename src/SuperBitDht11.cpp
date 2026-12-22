/*
 * SuperBitDht11.cpp - DHT11 capture and decoding (see SuperBitDht11.h).
 *
 * Ported in behaviour from the Yahboom MakeCode driver SuperBitLibV2 (MIT, Copyright (C)
 * 2010-2019 Shenzhen Yahboom Tech); the timing code is new.
 */
#include "SuperBitDht11.h"

#include <Arduino.h>

namespace {
const uint16_t kStartLowMs = 20;      // host start pulse (datasheet 18 ms minimum; original 18)
const uint16_t kEdgeTimeoutUs = 120;  // longest legal level duration is about 80 us
const uint16_t kOneThresholdUs = 40;  // "0" ~27 us, "1" ~70 us

/**
 * Waits until the pin shows `level`; returns the microseconds waited or -1 on timeout.
 * Reading the clock around the loop keeps the measurement independent of the CPU speed.
 */
int32_t waitForLevel(uint8_t pin, int level, uint16_t timeoutUs) {
  const uint32_t start = micros();
  while (digitalRead(pin) != level) {
    if ((uint32_t)(micros() - start) > timeoutUs) return -1;
  }
  return (int32_t)(micros() - start);
}
}  // namespace

void dht11BitsFromHighTimes(const uint16_t highUs[kDht11Bits], uint8_t raw[5]) {
  for (uint8_t i = 0; i < 5; i++) raw[i] = 0;
  for (uint8_t bit = 0; bit < kDht11Bits; bit++) {
    if (highUs[bit] > kOneThresholdUs) raw[bit / 8] |= (uint8_t)(0x80 >> (bit % 8));
  }
}

SuperBitError dht11Decode(const uint8_t raw[5], Dht11Reading& out) {
  const uint8_t sum = (uint8_t)(raw[0] + raw[1] + raw[2] + raw[3]);
  if (sum != raw[4]) return SuperBitError::Checksum;
  out.humidity = raw[0];       // [0] humidity integer, [1] decimal (always 0 on a DHT11)
  out.temperatureC = raw[2];   // [2] temperature integer, [3] decimal
  return SuperBitError::Ok;
}

SuperBitError dht11Capture(int gpio, uint16_t highUs[kDht11Bits]) {
  const uint8_t pin = (uint8_t)gpio;
  // Start signal: pull the line low for >= 18 ms, then release it and let the pull-up raise it.
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delay(kStartLowMs);
  pinMode(pin, INPUT_PULLUP);

  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  SuperBitError result = SuperBitError::Ok;
  portENTER_CRITICAL(&mux);  // the bit timing is in the order of 10 us: no interrupts meanwhile
  // Response: sensor pulls low (~80 us), high (~80 us), then low again for the first bit.
  bool ok = waitForLevel(pin, LOW, kEdgeTimeoutUs) >= 0 && waitForLevel(pin, HIGH, kEdgeTimeoutUs) >= 0 &&
            waitForLevel(pin, LOW, kEdgeTimeoutUs) >= 0;
  for (uint8_t bit = 0; ok && bit < kDht11Bits; bit++) {
    // Each bit: ~50 us low, then a high of 27 us (0) or 70 us (1).
    ok = waitForLevel(pin, HIGH, kEdgeTimeoutUs) >= 0;
    if (!ok) break;
    int32_t high = waitForLevel(pin, LOW, kEdgeTimeoutUs);
    ok = high >= 0;
    if (ok) highUs[bit] = (uint16_t)high;
  }
  portEXIT_CRITICAL(&mux);
  if (!ok) result = SuperBitError::Timeout;
  return result;
}
