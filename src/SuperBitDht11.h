/*
 * SuperBitDht11.h - DHT11 temperature / humidity sensor: bit capture and frame decoding.
 *
 * Ported in behaviour from `dht11value` of the Yahboom MakeCode driver SuperBitLibV2
 * (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech); the timing code is new: it measures
 * microseconds instead of counting loop passes, has timeouts and checks the checksum.
 * Decoding is pure (host tested); only dht11Capture() touches the pin.
 */
#ifndef SUPERBIT_DHT11_H
#define SUPERBIT_DHT11_H

#include "SuperBitTypes.h"

/** Number of data bits in a DHT11 frame (5 bytes). */
static const uint8_t kDht11Bits = 40;

/**
 * Turns 40 measured "high" times (microseconds) into 5 bytes: a high longer than 40 us is a
 * 1 bit (the sensor sends ~27 us for 0 and ~70 us for 1). MSB first.
 */
void dht11BitsFromHighTimes(const uint16_t highUs[kDht11Bits], uint8_t raw[5]);

/**
 * Checks the checksum (sum of the first four bytes) and extracts humidity and temperature
 * (integer parts, like the original). Returns Checksum on a mismatch.
 */
SuperBitError dht11Decode(const uint8_t raw[5], Dht11Reading& out);

/**
 * Talks to the sensor on `gpio` (must be output capable): start pulse, response, 40 bits.
 * Interrupts are disabled for the ~4 ms of the capture. Returns Timeout if the sensor does not
 * answer or stops answering; `highUs` receives the measured high times.
 */
SuperBitError dht11Capture(int gpio, uint16_t highUs[kDht11Bits]);

#endif
