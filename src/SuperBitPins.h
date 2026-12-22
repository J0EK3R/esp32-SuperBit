/*
 * SuperBitPins.h - mapping of the micro:bit edge connector pins to ESP32 GPIOs.
 *
 * The Super:bit board is built for the micro:bit: its sensor ports, buzzer, RGB LEDs and I2C
 * lines are named after micro:bit pins (P0..P16, P19 = SCL, P20 = SDA). An ESP32 board that
 * is shaped like a micro:bit wires those pins to its own GPIOs; this class holds that table.
 * Every pin is configurable, two presets cover the boards known to work this way:
 *   - mPython (Labplus),  arduino-esp32 variant "mpython"  (no P12!)
 *   - Banana Pi BPI-BIT,  arduino-esp32 variant "bpi-bit"
 * Features whose pins are missing or unsuitable report an error instead of crashing.
 *
 * The port numbering (P4P6, P1P2, P0P3, P10P9, P7P8, P5P11) is taken from the Yahboom MakeCode
 * driver SuperBitLibV2 (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech).
 */
#ifndef SUPERBIT_PINS_H
#define SUPERBIT_PINS_H

#include <stdint.h>

#include "SuperBitTypes.h"

/** What a feature needs from a pin. */
enum class SuperBitPinNeed : uint8_t {
  None,    ///< the pin is not used by the feature
  Input,   ///< digital input
  Output,  ///< digital output / PWM (rules out the input-only GPIO34..39)
  Analog   ///< ADC input
};

/** Table micro:bit pin number -> GPIO (-1 = not wired). */
class SuperBitPins {
 public:
  static const uint8_t kMaxPin = 20;  ///< highest micro:bit pin number (P20 = SDA)

  /** Empty table: nothing is mapped. */
  SuperBitPins();

  /** Preset for the mPython board (SDA 23, SCL 22, no P12). */
  static SuperBitPins mPython();
  /** Preset for the Banana Pi BPI-BIT (SDA 21, SCL 22, P12 = GPIO2). */
  static SuperBitPins bpiBit();

  /** Maps micro:bit pin `microbitPin` to `gpio` (-1 removes it). Chainable. */
  SuperBitPins& set(uint8_t microbitPin, int8_t gpio);

  /** GPIO of a micro:bit pin, -1 when not mapped or out of range. */
  int8_t gpio(uint8_t microbitPin) const;

  int8_t sda() const { return gpio(20); }  ///< micro:bit P20
  int8_t scl() const { return gpio(19); }  ///< micro:bit P19

  /**
   * First/second micro:bit pin of a sensor port (e.g. PORT_P4P6 -> 4, 6).
   * Returns false for numbers outside 1..6.
   */
  static bool portPins(SuperBitPort port, uint8_t& first, uint8_t& second);

  /** Checks one micro:bit pin against `need` and returns its GPIO in `gpioOut`. */
  SuperBitError resolvePin(uint8_t microbitPin, SuperBitPinNeed need, int& gpioOut) const;

  /**
   * Resolves both pins of a sensor port. `second` may be None (only the first pin is used).
   * Errors: InvalidPort, PinUnavailable, PinNotOutput, PinNotAnalog. Nothing is touched.
   */
  SuperBitError resolvePort(SuperBitPort port, SuperBitPinNeed first, SuperBitPinNeed second,
                            int& gpioFirst, int& gpioSecond) const;

 private:
  int8_t _gpio[kMaxPin + 1];
};

#endif
