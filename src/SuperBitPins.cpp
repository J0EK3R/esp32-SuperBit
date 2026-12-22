/*
 * SuperBitPins.cpp - pin table, presets and capability checks (see SuperBitPins.h).
 *
 * Preset numbers come from the arduino-esp32 variants "mpython" and "bpi-bit"
 * (variants/<name>/pins_arduino.h, checked against core 3.3.13).
 */
#include "SuperBitPins.h"

#include "SuperBitCompat.h"

SuperBitPins::SuperBitPins() {
  for (uint8_t i = 0; i <= kMaxPin; i++) _gpio[i] = -1;
}

SuperBitPins SuperBitPins::mPython() {
  SuperBitPins p;
  // P0..P3, P4..P7, P8..P11 (P12 does not exist on this board), P13..P16, SCL, SDA
  p.set(0, 33).set(1, 32).set(2, 35).set(3, 34);
  p.set(4, 39).set(5, 0).set(6, 16).set(7, 17);
  p.set(8, 26).set(9, 25).set(10, 36).set(11, 2);
  p.set(13, 18).set(14, 19).set(15, 21).set(16, 5);
  p.set(19, 22).set(20, 23);
  return p;
}

SuperBitPins SuperBitPins::bpiBit() {
  SuperBitPins p;
  p.set(0, 25).set(1, 32).set(2, 33).set(3, 13);
  p.set(4, 15).set(5, 35).set(6, 12).set(7, 14);
  p.set(8, 16).set(9, 17).set(10, 26).set(11, 27);
  p.set(12, 2).set(13, 18).set(14, 19);
  p.set(15, 23).set(16, 5);
  p.set(19, 22).set(20, 21);
  return p;
}

SuperBitPins& SuperBitPins::set(uint8_t microbitPin, int8_t gpioNumber) {
  if (microbitPin <= kMaxPin) _gpio[microbitPin] = gpioNumber;
  return *this;
}

int8_t SuperBitPins::gpio(uint8_t microbitPin) const {
  return microbitPin <= kMaxPin ? _gpio[microbitPin] : -1;
}

bool SuperBitPins::portPins(SuperBitPort port, uint8_t& first, uint8_t& second) {
  // Same table as the MakeCode drivers (value_DNum 1..6).
  static const uint8_t table[6][2] = {{4, 6}, {1, 2}, {0, 3}, {10, 9}, {7, 8}, {5, 11}};
  if (port < PORT_P4P6 || port > PORT_P5P11) return false;
  first = table[port - 1][0];
  second = table[port - 1][1];
  return true;
}

SuperBitError SuperBitPins::resolvePin(uint8_t microbitPin, SuperBitPinNeed need, int& gpioOut) const {
  gpioOut = -1;
  if (need == SuperBitPinNeed::None) return SuperBitError::Ok;
  int g = gpio(microbitPin);
  if (!superbit_compat::gpioValid(g)) return SuperBitError::PinUnavailable;
  if (need == SuperBitPinNeed::Output && !superbit_compat::gpioCanOutput(g))
    return SuperBitError::PinNotOutput;
  if (need == SuperBitPinNeed::Analog && !superbit_compat::gpioHasAdc(g))
    return SuperBitError::PinNotAnalog;
  gpioOut = g;
  return SuperBitError::Ok;
}

SuperBitError SuperBitPins::resolvePort(SuperBitPort port, SuperBitPinNeed first, SuperBitPinNeed second,
                                        int& gpioFirst, int& gpioSecond) const {
  gpioFirst = gpioSecond = -1;
  uint8_t pinA = 0, pinB = 0;
  if (!portPins(port, pinA, pinB)) return SuperBitError::InvalidPort;
  int a = -1, b = -1;
  SuperBitError e = resolvePin(pinA, first, a);
  if (e != SuperBitError::Ok) return e;
  e = resolvePin(pinB, second, b);
  if (e != SuperBitError::Ok) return e;
  gpioFirst = a;  // only published when both pins passed
  gpioSecond = b;
  return SuperBitError::Ok;
}
