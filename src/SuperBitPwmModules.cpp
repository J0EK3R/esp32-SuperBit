/*
 * SuperBitPwmModules.cpp - vibration motor and RGB module (PWM outputs on sensor port pins).
 *
 * Ported from V2 `SuperBitV2_PWM` of the Yahboom MakeCode driver SuperBitLibV2
 * (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech). Differences: 1 kHz PWM instead of the
 * micro:bit default of 50 Hz, P12 is guarded against double use, pins are validated.
 *
 * LEDC resolution note: the buzzer owns 10 bit (see SuperBitCompat.h); these modules use 12 bit
 * (vibration motor) and 8 bit (RGB module) so a tone can never retune their timer.
 */
#include "SuperBit.h"

namespace {
const uint32_t kModulePwmHz = 1000;
const uint8_t kVibrationBits = 12;  // input range 0..1023 is scaled to 0..4095
const uint8_t kRgbBits = 8;         // 0..255 as the original value range
const uint8_t kSlotRgb = 6;         // first RGB slot (red); green = +1, blue = +2
// micro:bit pins of the RGB module: value1 -> P13, value2 -> P14, value3 -> P12.
const uint8_t kRgbPins[3] = {13, 14, 12};
}  // namespace

SuperBitError SuperBit::pwmEnsure(uint8_t slot, int gpio, uint32_t freqHz, uint8_t bits) {
  if (_pwmGpio[slot] == gpio) return SuperBitError::Ok;  // already driving this pin
  pwmRelease(slot);                                      // pin table changed: move the slot
  if (!superbit_compat::pwmAttach(gpio, freqHz, bits)) return note(SuperBitError::PinInUse);
  _pwmGpio[slot] = (int8_t)gpio;
  return SuperBitError::Ok;
}

void SuperBit::pwmRelease(uint8_t slot) {
  if (_pwmGpio[slot] >= 0) superbit_compat::pwmDetach(_pwmGpio[slot]);
  _pwmGpio[slot] = -1;
}

SuperBitError SuperBit::claimP12(P12Owner who) {
  if (_p12Owner != P12_FREE && _p12Owner != who) return note(SuperBitError::PinInUse);
  _p12Owner = who;
  return SuperBitError::Ok;
}

SuperBitError SuperBit::vibrationMotor(SuperBitPort port, uint16_t speed) {
  int gpio = -1, unused = -1;
  SuperBitError e = resolvePort(port, SuperBitPinNeed::Output, SuperBitPinNeed::None, gpio, unused);
  if (e != SuperBitError::Ok) return e;
  e = pwmEnsure(port - 1, gpio, kModulePwmHz, kVibrationBits);
  if (e != SuperBitError::Ok) return e;
  const uint32_t clamped = speed > 1023 ? 1023 : speed;
  superbit_compat::pwmWrite(gpio, clamped * 4095UL / 1023UL);
  return SuperBitError::Ok;
}

SuperBitError SuperBit::rgbModule(uint8_t red, uint8_t green, uint8_t blue) {
  // All three pins must be usable before anything is touched.
  int gpio[3];
  for (uint8_t i = 0; i < 3; i++) {
    SuperBitError e = note(_pins.resolvePin(kRgbPins[i], SuperBitPinNeed::Output, gpio[i]));
    if (e != SuperBitError::Ok) return e;
  }
  SuperBitError e = claimP12(P12_RGB_MODULE);
  if (e != SuperBitError::Ok) return e;
  for (uint8_t i = 0; i < 3; i++) {
    e = pwmEnsure(kSlotRgb + i, gpio[i], kModulePwmHz, kRgbBits);
    if (e != SuperBitError::Ok) return e;
  }
  superbit_compat::pwmWrite(gpio[0], red);
  superbit_compat::pwmWrite(gpio[1], green);
  superbit_compat::pwmWrite(gpio[2], blue);
  return SuperBitError::Ok;
}

SuperBitError SuperBit::rgbModuleColor(SuperBitColor color) {
  // Truth table of the original RGB2 (red = P13, green = P14, blue = P12).
  static const uint8_t table[8][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                      {1, 1, 1}, {0, 1, 1}, {1, 0, 1}, {1, 1, 0}};
  if (color > COLOR_YELLOW) return note(SuperBitError::InvalidArgument);
  const uint8_t* on = table[color];
  return rgbModule(on[0] ? 255 : 0, on[1] ? 255 : 0, on[2] ? 255 : 0);
}

SuperBitError SuperBit::releaseRgbModule() {
  for (uint8_t i = 0; i < 3; i++) pwmRelease(kSlotRgb + i);
  if (_p12Owner == P12_RGB_MODULE) _p12Owner = P12_FREE;
  return SuperBitError::Ok;
}
