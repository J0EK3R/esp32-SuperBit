/*
 * Pca9685.cpp - register level driver of the PCA9685 (see Pca9685.h).
 *
 * Ported from the Yahboom MakeCode drivers SuperBitLib / SuperBitLibV2
 * (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech); error handling is new.
 */
#include "Pca9685.h"

namespace {
// Register map of the PCA9685 (datasheet table 4).
const uint8_t kMode1 = 0x00;
const uint8_t kPrescale = 0xFE;
const uint8_t kLed0OnL = 0x06;     // channel n: 0x06 + 4*n, bytes ON_L ON_H OFF_L OFF_H
const uint8_t kAllLedOnL = 0xFA;   // writes all 16 channels at once

// MODE1 bits.
const uint8_t kMode1Sleep = 0x10;
const uint8_t kMode1Run = 0x00;
const uint8_t kMode1Restart = 0x80;
const uint8_t kMode1AutoIncrement = 0x20;
const uint8_t kMode1AllCall = 0x01;

const uint32_t kOscillatorHz = 25000000UL;  // internal oscillator
}  // namespace

uint8_t Pca9685::prescaleFor(uint32_t freqHz) {
  if (freqHz == 0) return 0;
  // prescale = round(osc / (4096 * f)) - 1, computed in integers: floor(x + 0.5).
  uint32_t rounded = (kOscillatorHz + 2048UL * freqHz) / (4096UL * freqHz);
  if (rounded < 4 || rounded > 256) return 0;  // prescale must be 3..255
  return (uint8_t)(rounded - 1);
}

SuperBitError Pca9685::transmit(uint8_t address, const uint8_t* bytes, uint8_t len) {
  if (_wire == nullptr) return SuperBitError::NotInitialized;
  _wire->beginTransmission(address);
  size_t written = _wire->write(bytes, len);
  _lastStatus = _wire->endTransmission();
  if (written != len) return SuperBitError::I2cBusError;  // TX buffer too small
  if (_lastStatus == 0) return SuperBitError::Ok;
  // 2 = NACK on address, 3 = NACK on data: nobody (or nothing sensible) answered.
  return (_lastStatus == 2 || _lastStatus == 3) ? SuperBitError::I2cNack : SuperBitError::I2cBusError;
}

SuperBitError Pca9685::writeRegister(uint8_t reg, uint8_t value) {
  const uint8_t bytes[2] = {reg, value};
  return transmit(_address, bytes, 2);
}

SuperBitError Pca9685::setFrequency(uint16_t freqHz) {
  uint8_t prescale = prescaleFor(freqHz);
  if (prescale == 0) return SuperBitError::InvalidArgument;
  // The prescaler can only be written while the oscillator sleeps. No read-back of
  // MODE1 is needed: after a reset the register is known (see begin()).
  SuperBitError e = writeRegister(kMode1, kMode1Sleep);
  if (e == SuperBitError::Ok) e = writeRegister(kPrescale, prescale);
  if (e == SuperBitError::Ok) e = writeRegister(kMode1, kMode1Run);
  if (e != SuperBitError::Ok) return e;
  delay(5);  // oscillator needs >= 500 us to settle
  e = writeRegister(kMode1, kMode1Restart | kMode1AutoIncrement | kMode1AllCall);
  if (e == SuperBitError::Ok) _freq = freqHz;
  return e;
}

SuperBitError Pca9685::begin(uint16_t freqHz, bool generalCallReset) {
  if (_wire == nullptr) return SuperBitError::NotInitialized;
  _freq = 0;
  if (generalCallReset) {
    // SWRST is a general call: address 0x00, data 0x06 (not the chip address).
    const uint8_t swrst[1] = {0x06};
    SuperBitError e = transmit(0x00, swrst, 1);
    if (e != SuperBitError::Ok) return e;
    delay(1);
  }
  SuperBitError e = setFrequency(freqHz);
  if (e != SuperBitError::Ok) return e;
  return allOff();
}

SuperBitError Pca9685::writeChannels(uint8_t first, const SuperBitPwm* values, uint8_t count) {
  if (count == 0 || first >= kChannels || first + count > kChannels)
    return SuperBitError::InvalidArgument;
  uint8_t buffer[1 + 4 * kChannels];
  buffer[0] = kLed0OnL + 4 * first;  // register of the first channel; auto-increment follows
  for (uint8_t i = 0; i < count; i++) {
    uint8_t* p = &buffer[1 + 4 * i];
    p[0] = values[i].on & 0xFF;
    p[1] = values[i].on >> 8;
    p[2] = values[i].off & 0xFF;
    p[3] = values[i].off >> 8;
  }
  return transmit(_address, buffer, 1 + 4 * count);
}

SuperBitError Pca9685::allOff() {
  // ALL_LED_ON_L/H = 0, ALL_LED_OFF_L = 0, ALL_LED_OFF_H = full-off bit.
  const uint8_t bytes[5] = {kAllLedOnL, 0x00, 0x00, 0x00, 0x10};
  return transmit(_address, bytes, 5);
}
