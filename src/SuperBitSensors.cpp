/*
 * SuperBitSensors.cpp - digital and analog sensor modules of the Super:bit sensor ports.
 *
 * Ported from V2 `SuperBitV2_Digital` / `SuperBitV2_Analog` of the Yahboom MakeCode driver
 * SuperBitLibV2 (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech). Differences (see
 * docs/porting-notes.md): ports and pins are validated, the ultrasonic timeout is reported,
 * the PIR pin is not driven high, one vibration callback per port, light range 0..1023.
 */
#include "SuperBit.h"
#include "SuperBitDht11.h"

namespace {
const uint32_t kEchoTimeoutUs = 29000;  // 500 cm * 58 us/cm, as the original
const int kRockerLow = 100;             // thresholds of the original on the 0..1023 scale
const int kRockerHigh = 700;
const uint32_t kAdcReferenceMv = 3300;  // millivolts that map to 1023
}  // namespace

SuperBitError SuperBit::resolvePort(SuperBitPort port, SuperBitPinNeed first, SuperBitPinNeed second,
                                    int& gpioFirst, int& gpioSecond) {
  return note(_pins.resolvePort(port, first, second, gpioFirst, gpioSecond));
}

// ---- digital -------------------------------------------------------------------

bool SuperBit::readDigital(SuperBitPort port, uint8_t pullMode, uint8_t activeLevel) {
  int gpio = -1, unused = -1;
  if (resolvePort(port, SuperBitPinNeed::Input, SuperBitPinNeed::None, gpio, unused) != SuperBitError::Ok)
    return false;
  superbit_compat::pinInput(gpio, pullMode);
  return digitalRead((uint8_t)gpio) == activeLevel;
}

bool SuperBit::irObstacle(SuperBitPort port) { return readDigital(port, INPUT_PULLUP, LOW); }
bool SuperBit::pirMotion(SuperBitPort port) { return readDigital(port, INPUT_PULLDOWN, HIGH); }
bool SuperBit::collisionHit(SuperBitPort port) { return readDigital(port, INPUT_PULLUP, HIGH); }
bool SuperBit::buttonPressed(SuperBitPort port) { return readDigital(port, INPUT_PULLUP, LOW); }

int32_t SuperBit::ultrasonicCm(SuperBitPort port) {
  int trig = -1, echo = -1;
  if (resolvePort(port, SuperBitPinNeed::Output, SuperBitPinNeed::Input, trig, echo) != SuperBitError::Ok)
    return -1;
  pinMode((uint8_t)echo, INPUT);
  pinMode((uint8_t)trig, OUTPUT);
  digitalWrite((uint8_t)trig, LOW);  // 2 us low, 10 us high, low: the trigger pulse
  delayMicroseconds(2);
  digitalWrite((uint8_t)trig, HIGH);
  delayMicroseconds(10);
  digitalWrite((uint8_t)trig, LOW);
  const unsigned long us = pulseIn((uint8_t)echo, HIGH, kEchoTimeoutUs);
  if (us == 0) {  // pulseIn reports a timeout as 0; the original returned a misleading 0 cm
    note(SuperBitError::Timeout);
    return -1;
  }
  return (int32_t)(us / 58);  // integer division like Math.idiv
}

SuperBitError SuperBit::onVibration(SuperBitPort port, void (*callback)()) {
  int gpio = -1, unused = -1;
  if (callback == nullptr) return note(SuperBitError::InvalidArgument);
  SuperBitError e = resolvePort(port, SuperBitPinNeed::Input, SuperBitPinNeed::None, gpio, unused);
  if (e != SuperBitError::Ok) return e;
  offVibration(port);  // one callback per port (the original stacked duplicates)
  superbit_compat::pinInput(gpio, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt((uint8_t)gpio), callback, FALLING);
  _vibrationGpio[port - 1] = (int8_t)gpio;
  return SuperBitError::Ok;
}

SuperBitError SuperBit::offVibration(SuperBitPort port) {
  if (port < PORT_P4P6 || port > PORT_P5P11) return note(SuperBitError::InvalidPort);
  int8_t& gpio = _vibrationGpio[port - 1];
  if (gpio >= 0) detachInterrupt(digitalPinToInterrupt((uint8_t)gpio));
  gpio = -1;
  return SuperBitError::Ok;
}

// ---- analog --------------------------------------------------------------------

int16_t SuperBit::analog10(int gpio) {
  // The micro:bit reads 10 bit (0..1023 for 0..3.3 V); keep that scale so the thresholds stay valid.
  uint32_t v = superbit_compat::analogMillivolts(gpio) * 1023UL / kAdcReferenceMv;
  return (int16_t)(v > 1023 ? 1023 : v);
}

int16_t SuperBit::readAnalog10(SuperBitPort port) {
  if (port < PORT_P4P6 || port > PORT_P10P9) {  // the original analog numbering has only ports 1..4
    note(SuperBitError::InvalidPort);
    return -1;
  }
  int gpio = -1, unused = -1;
  if (resolvePort(port, SuperBitPinNeed::Analog, SuperBitPinNeed::None, gpio, unused) != SuperBitError::Ok)
    return -1;
  return analog10(gpio);
}

int16_t SuperBit::lightLevel(SuperBitPort port) {
  int16_t v = readAnalog10(port);
  return v < 0 ? (int16_t)-1 : (int16_t)(1023 - v);  // the original 1024 - v shifted the range to 1..1024
}

int16_t SuperBit::soundLevel(SuperBitPort port) { return readAnalog10(port); }
int16_t SuperBit::potentiometer(SuperBitPort port) { return readAnalog10(port); }

SuperBitRocker SuperBit::rocker(SuperBitPort port) {
  if (port != PORT_P1P2 && port != PORT_P0P3) {
    note(SuperBitError::InvalidPort);
    return ROCKER_NONE;
  }
  int gx = -1, gy = -1;
  if (resolvePort(port, SuperBitPinNeed::Analog, SuperBitPinNeed::Analog, gx, gy) != SuperBitError::Ok)
    return ROCKER_NONE;
  const int x = analog10(gx);
  const int y = analog10(gy);
  // Same decision tree as the original: left/right win over up/down.
  if (x < kRockerLow) return ROCKER_LEFT;
  if (x > kRockerHigh) return ROCKER_RIGHT;
  if (y < kRockerLow) return ROCKER_DOWN;
  if (y > kRockerHigh) return ROCKER_UP;
  return ROCKER_NONE;
}

// ---- DHT11 -----------------------------------------------------------------------

SuperBitError SuperBit::readDht11(SuperBitPort port, Dht11Reading& out) {
  out = Dht11Reading();
  int gpio = -1, unused = -1;
  // The data line is driven low for the start pulse and read afterwards: needs an output pin.
  SuperBitError e = resolvePort(port, SuperBitPinNeed::Output, SuperBitPinNeed::None, gpio, unused);
  if (e != SuperBitError::Ok) return e;
  uint16_t highUs[kDht11Bits];
  e = dht11Capture(gpio, highUs);
  if (e != SuperBitError::Ok) return note(e);
  uint8_t raw[5];
  dht11BitsFromHighTimes(highUs, raw);
  return note(dht11Decode(raw, out));
}
