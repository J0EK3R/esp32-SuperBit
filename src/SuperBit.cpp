/*
 * SuperBit.cpp - board facade: start-up, error bookkeeping, raw channels, DC motors.
 *
 * Motor maths ported from the Yahboom MakeCode drivers SuperBitLib / SuperBitLibV2
 * (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech) and from the first version
 * of this library (setSpeed with a normalised -1..1 speed).
 */
#include "SuperBit.h"

SuperBit::SuperBit(uint8_t addr) : _pca(addr) {}

SuperBitError SuperBit::begin(uint16_t freq, TwoWire* wire) {
  SuperBitConfig cfg;
  cfg.i2cAddress = _pca.address();
  cfg.pwmFrequencyHz = freq;
  cfg.wire = wire;
  cfg.pins = _pins;  // keep a table set earlier with setPins()
  return begin(cfg);
}

SuperBitError SuperBit::begin(const SuperBitConfig& cfg) {
  _begun = false;
  _pins = cfg.pins;
  TwoWire* wire = cfg.wire ? cfg.wire : &Wire;
  if (cfg.beginWire) {
    // Start the bus on the GPIOs of micro:bit P20 (SDA) / P19 (SCL).
    if (!superbit_compat::gpioValid(_pins.sda()) || !superbit_compat::gpioValid(_pins.scl()))
      return note(SuperBitError::PinUnavailable);
    if (!wire->begin(_pins.sda(), _pins.scl())) return note(SuperBitError::I2cBusError);
  }
  _pca.setAddress(cfg.i2cAddress);
  _pca.attach(wire);
  SuperBitError e = _pca.begin(cfg.pwmFrequencyHz, cfg.generalCallReset);
  if (e == SuperBitError::Ok) _begun = true;
  return note(e);
}

SuperBitError SuperBit::note(SuperBitError e) {
  if (e != SuperBitError::Ok) _lastError = e;
  return e;
}

bool SuperBit::channelsBusy(uint8_t first, uint8_t count) const {
  // B1 owns channels 8..11, B2 owns 12..15.
  for (uint8_t s = 0; s < 2; s++) {
    const uint8_t lo = 8 + 4 * s;
    if (_steppers[s].busy() && first < lo + 4 && first + count > lo) return true;
  }
  return false;
}

SuperBitError SuperBit::writeGroup(uint8_t first, const SuperBitPwm* values, uint8_t count) {
  if (!_begun) return note(SuperBitError::NotInitialized);
  if (channelsBusy(first, count)) return note(SuperBitError::ChannelBusy);
  return note(_pca.writeChannels(first, values, count));
}

// ---- raw channels --------------------------------------------------------------

SuperBitError SuperBit::channelOff(uint8_t ch) {
  const SuperBitPwm off = SuperBitPwm::fullOff();
  return writeGroup(ch, &off, 1);
}

SuperBitError SuperBit::setPWM(uint8_t ch, uint16_t value) {
  const SuperBitPwm pwm = value > 4095 ? SuperBitPwm::fullOn() : SuperBitPwm::duty(value);
  return writeGroup(ch, &pwm, 1);
}

SuperBitError SuperBit::setPin(uint8_t ch, bool on) {
  const SuperBitPwm pwm = on ? SuperBitPwm::fullOn() : SuperBitPwm::fullOff();
  return writeGroup(ch, &pwm, 1);
}

SuperBitError SuperBit::setPWMRaw(uint8_t ch, uint16_t on, uint16_t off) {
  const SuperBitPwm pwm = {on, off};
  return writeGroup(ch, &pwm, 1);
}

void SuperBit::update() {
  _steppers[0].update();
  _steppers[1].update();
  updateMelody();
}

SuperBit_Rgb& SuperBit::rgb() {
  _rgb._owner = this;  // the strip needs the board for pins and the P12 claim
  return _rgb;
}

// ---- DC motors -----------------------------------------------------------------

SuperBit_DCMotor* SuperBit::getMotor(uint8_t n) {
  if (n < 1 || n > 4) return nullptr;
  SuperBit_DCMotor* motor = &_motors[n - 1];
  motor->_owner = this;  // the connected state is the owner pointer, not the motor number
  motor->_index = n - 1;
  return motor;
}

SuperBitError SuperBit::motorDrive(uint8_t index, int16_t duty) {
  // Channel pair of motor `index`: M1 = (8, 9), M2 = (10, 11), M3 = (12, 13), M4 = (14, 15).
  const uint8_t a = 8 + 2 * index;
  // The original rule `a > 10`: M3/M4 drive their first channel forward, M1/M2 their second.
  const bool firstIsForward = a > 10;
  const uint16_t counts = duty < 0 ? -duty : duty;
  const bool forward = duty >= 0;
  const bool driveFirst = (forward == firstIsForward);
  SuperBitPwm pair[2] = {SuperBitPwm::fullOff(), SuperBitPwm::fullOff()};
  pair[driveFirst ? 0 : 1] = SuperBitPwm::duty(counts);  // duty(0) = full off: coast
  return writeGroup(a, pair, 2);
}

SuperBitError SuperBit::runMotors(uint8_t m1, int16_t s1, uint8_t m2, int16_t s2) {
  SuperBit_DCMotor* a = getMotor(m1);
  SuperBit_DCMotor* b = getMotor(m2);
  if (!a || !b) return note(SuperBitError::InvalidArgument);
  SuperBitError e = a->run(s1);
  SuperBitError e2 = b->run(s2);  // the second motor is driven even when the first failed
  return e != SuperBitError::Ok ? e : e2;
}

SuperBitError SuperBit::stopAllMotors() {
  // The steppers share the motor channels: stopping everything ends their moves too.
  _steppers[0]._busy = false;
  _steppers[1]._busy = false;
  SuperBitPwm off[8];
  for (uint8_t i = 0; i < 8; i++) off[i] = SuperBitPwm::fullOff();
  return writeGroup(8, off, 8);
}

SuperBitError SuperBit_DCMotor::setSpeed(float speed) {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  if (speed != speed) speed = 0;  // NaN would be undefined behaviour in the int cast
  float counts = speed * 4096;    // normalised 1.0 maps to 4096 counts ...
  if (counts > 4095) counts = 4095;  // ... capped at the largest duty
  if (counts < -4095) counts = -4095;
  return _owner->motorDrive(_index, (int16_t)counts);
}

SuperBitError SuperBit_DCMotor::run(int16_t speed) {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  int32_t counts = (int32_t)speed * 16;  // MakeCode: 255 maps to 4080
  if (counts > 4095) counts = 4095;
  if (counts < -4095) counts = -4095;
  return _owner->motorDrive(_index, (int16_t)counts);
}

SuperBitError SuperBit_DCMotor::stop() {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  return _owner->motorDrive(_index, 0);
}
