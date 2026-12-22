/*
 * Pca9685.h - register level driver of the PCA9685 16 channel PWM controller.
 *
 * Part of esp32-SuperBit. Constants and the register sequence are ported from the
 * Yahboom MakeCode drivers SuperBitLib / SuperBitLibV2 (MIT, Copyright (C) 2010-2019
 * Shenzhen Yahboom Tech); the structure and the error handling are new.
 *
 * The driver talks to the TwoWire it is given (never to a global Wire), checks every
 * I2C transaction and writes groups of channels in one transaction (register
 * auto-increment), so a motor's two channels always change together.
 */
#ifndef SUPERBIT_PCA9685_H
#define SUPERBIT_PCA9685_H

#include <Arduino.h>
#include <Wire.h>

#include "SuperBitTypes.h"

/** ON/OFF counter pair of one PWM channel (12 bit counters, bit 12 = "full" flag). */
struct SuperBitPwm {
  uint16_t on;
  uint16_t off;

  /** Duty 0..4095 of 4096 counts: 0 = full off, otherwise ON=0, OFF=duty. */
  static SuperBitPwm duty(uint16_t counts) {
    return counts == 0 ? fullOff() : SuperBitPwm{0, counts > 4095 ? (uint16_t)4095 : counts};
  }
  /** Output permanently high (full-ON bit). */
  static SuperBitPwm fullOn() { return SuperBitPwm{0x1000, 0}; }
  /** Output permanently low (full-OFF bit, wins over everything). */
  static SuperBitPwm fullOff() { return SuperBitPwm{0, 0x1000}; }
};

/** Driver for one PCA9685 chip. */
class Pca9685 {
 public:
  static const uint8_t kChannels = 16;       ///< channels of the chip
  static const uint8_t kDefaultAddress = 0x40;

  /** Creates a driver for the chip at `address` (not yet bound to a bus). */
  explicit Pca9685(uint8_t address = kDefaultAddress) : _address(address) {}

  /** Binds the driver to an I2C bus; nullptr is rejected by begin(). */
  void attach(TwoWire* wire) { _wire = wire; }
  /** Changes the I2C address (7 bit). */
  void setAddress(uint8_t address) { _address = address; }
  uint8_t address() const { return _address; }

  /**
   * Resets the chip (optional general call SWRST), sets the PWM frequency and switches
   * all channels off. SWRST resets every PCA9685 on the bus, hence the switch.
   */
  SuperBitError begin(uint16_t freqHz, bool generalCallReset = true);

  /** Sets the PWM frequency (valid prescale 3..255, about 24..1743 Hz). */
  SuperBitError setFrequency(uint16_t freqHz);

  /** Prescale register value for `freqHz`, or 0 when the frequency cannot be set. */
  static uint8_t prescaleFor(uint32_t freqHz);

  /** Writes `count` consecutive channels starting at `first` in ONE transaction. */
  SuperBitError writeChannels(uint8_t first, const SuperBitPwm* values, uint8_t count);

  /** Convenience: one channel, counter pair. */
  SuperBitError writeChannel(uint8_t channel, SuperBitPwm value) {
    return writeChannels(channel, &value, 1);
  }

  /** Switches all 16 channels off in one transaction (ALL_LED registers). */
  SuperBitError allOff();

  /** Frequency programmed by the last successful begin()/setFrequency(), 0 if none. */
  uint16_t frequency() const { return _freq; }

  /** Raw endTransmission() status of the last I2C transaction (0 = ok). */
  uint8_t lastStatus() const { return _lastStatus; }

 private:
  /** Writes `len` bytes (first one = register) to `address`; maps the status to an error. */
  SuperBitError transmit(uint8_t address, const uint8_t* bytes, uint8_t len);
  /** Writes one register. */
  SuperBitError writeRegister(uint8_t reg, uint8_t value);

  TwoWire* _wire = nullptr;
  uint8_t _address;
  uint16_t _freq = 0;
  uint8_t _lastStatus = 0;
};

#endif
