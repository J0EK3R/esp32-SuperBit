/*
 * SuperBitTypes.h - small value types shared by the whole library.
 *
 * esp32-SuperBit: Arduino port of the Yahboom Super:bit expansion board library.
 * The behaviour of the ported parts follows the MakeCode drivers SuperBitLib /
 * SuperBitLibV2, MIT licensed, Copyright (C) 2010-2019 Shenzhen Yahboom Tech.
 * See LICENSE and docs/porting-notes.md.
 */
#ifndef SUPERBIT_TYPES_H
#define SUPERBIT_TYPES_H

#include <stdint.h>

/**
 * Result of every operation that can fail. The library never throws and never
 * aborts: invalid arguments, missing pins or a missing board show up here.
 */
enum class SuperBitError : uint8_t {
  Ok = 0,
  NotInitialized,    ///< begin() was not called or failed
  I2cNack,           ///< the PCA9685 did not acknowledge (bus not started, wrong address, no board)
  I2cBusError,       ///< another I2C failure (see SuperBit::lastI2cStatus())
  InvalidArgument,   ///< number out of range, NaN, unknown channel
  InvalidPort,       ///< sensor port not 1..6 (or not allowed for this feature)
  PinUnavailable,    ///< the needed micro:bit pin is not mapped to a GPIO
  PinNotOutput,      ///< the GPIO cannot drive an output (e.g. input-only GPIO34..39)
  PinNotAnalog,      ///< the GPIO has no ADC channel
  PinInUse,          ///< the pin is already claimed by another feature (P12)
  WrongFrequency,    ///< feature needs a PWM frequency the board is not running at
  ChannelBusy,       ///< the PCA9685 channels are owned by a running stepper
  Timeout,           ///< a sensor did not answer in time
  Checksum           ///< a sensor answered with a damaged frame
};

/** Short readable name of an error code, e.g. "I2cNack". Never returns nullptr. */
const char* superBitErrorName(SuperBitError e);

/**
 * The six sensor ports of the Super:bit board. Numbering and names are those of the
 * original `mwDigitalNum` enum; each port uses two micro:bit pins (see SuperBitPins).
 */
enum SuperBitPort : uint8_t {
  PORT_P4P6 = 1,
  PORT_P1P2 = 2,
  PORT_P0P3 = 3,
  PORT_P10P9 = 4,
  PORT_P7P8 = 5,
  PORT_P5P11 = 6
};

/** Direction argument of the continuous rotation servos (original `enPos`). */
enum SuperBitServoDir : uint8_t {
  SERVO_FORWARD = 1,
  SERVO_REVERSE = 2,
  SERVO_STOP = 3
};

/** The two 28BYJ-48 stepper outputs (original `enSteppers`; the name B1 is taken by the Arduino core). */
enum SuperBitStepperId : uint8_t {
  STEPPER_B1 = 1,  ///< PCA9685 channels 8..11 (shares them with M1, M2)
  STEPPER_B2 = 2   ///< PCA9685 channels 12..15 (shares them with M3, M4)
};

// Turn amounts of the original `enTurns` block as degrees; any other number of degrees works too.
static const uint16_t TURN_1_4 = 90;
static const uint16_t TURN_1_2 = 180;
static const uint16_t TURN_1 = 360;
static const uint16_t TURN_2 = 720;
static const uint16_t TURN_3 = 1080;
static const uint16_t TURN_4 = 1440;
static const uint16_t TURN_5 = 1800;

/** Position of the analog rocker (joystick) module (original `enRocker`). */
enum SuperBitRocker : uint8_t {
  ROCKER_NONE = 0,
  ROCKER_UP,
  ROCKER_DOWN,
  ROCKER_LEFT,
  ROCKER_RIGHT
};

/** Result of one DHT11 reading. */
struct Dht11Reading {
  uint8_t humidity = 0;       ///< relative humidity in percent (integer part, like the original)
  int16_t temperatureC = 0;   ///< temperature in degrees Celsius (integer part)

  /** Temperature in degrees Fahrenheit, rounded like the original (Math.round(c * 9 / 5 + 32)). */
  int16_t temperatureF() const { return (int16_t)((temperatureC * 18 + 5) / 10 + 32); }
};

/** The eight colours of the RGB module (original `enColor`). */
enum SuperBitColor : uint8_t {
  COLOR_OFF = 0,
  COLOR_RED,
  COLOR_GREEN,
  COLOR_BLUE,
  COLOR_WHITE,
  COLOR_CYAN,
  COLOR_PINKISH,
  COLOR_YELLOW
};

/**
 * The built-in melodies (order of the original `enMusic`, without the Nyan Cat theme which is a
 * copyrighted tune). Own transcriptions / jingles, see docs/melodies.md.
 */
enum SuperBitMelody : uint8_t {
  MELODY_DADADADUM = 0,
  MELODY_ENTERTAINER,
  MELODY_PRELUDE,
  MELODY_ODE,
  MELODY_RINGTONE,
  MELODY_FUNK,
  MELODY_BLUES,
  MELODY_BIRTHDAY,
  MELODY_WEDDING,
  MELODY_FUNERAL,
  MELODY_PUNCHLINE,
  MELODY_BADDY,
  MELODY_CHASE,
  MELODY_BA_DING,
  MELODY_WAWAWAWAA,
  MELODY_JUMP_UP,
  MELODY_JUMP_DOWN,
  MELODY_POWER_UP,
  MELODY_POWER_DOWN,
  MELODY_COUNT  ///< number of melodies (not a melody)
};

#endif
