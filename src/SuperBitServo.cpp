/*
 * SuperBitServo.cpp - servo outputs S1..S8 (PCA9685 channels 0..7).
 *
 * Pulse formulas ported from the Yahboom MakeCode drivers SuperBitLib / SuperBitLibV2
 * (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech): pulse = 600 us + 10 us per
 * "degree" of the 0..180 range, counts = pulse * 4096 / period (truncated).
 * New: ranges are clamped, only S1..S8 are accepted, the PWM frequency is checked.
 */
#include "SuperBit.h"

namespace {
const float kMinPulseUs = 600.0f;     // pulse at 0 degrees
const float kUsPerDegree = 10.0f;     // 1800 us over 180 degrees
const float kMaxPulseUs = 2400.0f;    // pulse at 180 degrees
const float kStopDegrees360 = 86.0f;  // stop point of the "360" servo (1460 us)
const float kMoveCentre360 = 90.0f;   // forward/reverse of the "360" servo count from here
const float kStopDegreesRotatable = 110.0f;  // stop point of the "360 rotatable" servo (1700 us)
const uint16_t kMinServoHz = 24;      // below: prescaler out of range
const uint16_t kMaxServoHz = 400;     // above: a 2.4 ms pulse no longer fits in the period

/** Limits `v` to [lo, hi]; NaN is the caller's job. */
float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

/** Pulse in microseconds for a position in "servo degrees" (0..180 scale). */
float pulseForDegrees(float degrees) { return kMinPulseUs + kUsPerDegree * degrees; }
}  // namespace

SuperBit_Servo* SuperBit::getServo(uint8_t n) {
  if (n < 1 || n > 8) return nullptr;  // the original accepted 0..15 and could drive motor channels
  SuperBit_Servo* servo = &_servos[n - 1];
  servo->_owner = this;
  servo->_index = n - 1;
  return servo;
}

SuperBitError SuperBit::servoPulse(uint8_t index, float us) {
  if (!_begun) return note(SuperBitError::NotInitialized);
  const uint16_t freq = _pca.frequency();
  if (freq < kMinServoHz || freq > kMaxServoHz) return note(SuperBitError::WrongFrequency);
  const double periodUs = 1000000.0 / freq;
  const uint16_t counts = (uint16_t)(us * 4096.0 / periodUs);  // truncated like the original
  const SuperBitPwm pwm = SuperBitPwm::duty(counts);
  return writeGroup(index, &pwm, 1);
}

SuperBitError SuperBit_Servo::angle180(float degrees) {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  if (degrees != degrees) return SuperBitError::InvalidArgument;  // NaN
  return _owner->servoPulse(_index, pulseForDegrees(clampf(degrees, 0, 180)));
}

SuperBitError SuperBit_Servo::angle270(float degrees) {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  if (degrees != degrees) return SuperBitError::InvalidArgument;
  // Math.map(value, 0, 270, 0, 180) of the original, with an explicit clamp.
  const float mapped = clampf(degrees, 0, 270) * 180.0f / 270.0f;
  return _owner->servoPulse(_index, pulseForDegrees(mapped));
}

/** Shared maths of both continuous servos: stop point and direction. */
static float continuousPulse(float stopDegrees, SuperBitServoDir dir, float speed) {
  const float v = clampf(speed, 0, 90);
  float degrees = stopDegrees;  // SERVO_STOP
  if (dir == SERVO_FORWARD) degrees = stopDegrees - v;
  if (dir == SERVO_REVERSE) degrees = stopDegrees + v;
  return pulseForDegrees(degrees);
}

SuperBitError SuperBit_Servo::spin360(SuperBitServoDir dir, float speed) {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  if (speed != speed || dir < SERVO_FORWARD || dir > SERVO_STOP) return SuperBitError::InvalidArgument;
  // The original stops at 86 but moves relative to 90 (90 -/+ speed).
  const float centre = dir == SERVO_STOP ? kStopDegrees360 : kMoveCentre360;
  return _owner->servoPulse(_index, continuousPulse(centre, dir, speed));
}

SuperBitError SuperBit_Servo::spin360Rotatable(SuperBitServoDir dir, float speed) {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  if (speed != speed || dir < SERVO_FORWARD || dir > SERVO_STOP) return SuperBitError::InvalidArgument;
  const float pulse = continuousPulse(kStopDegreesRotatable, dir, speed);
  return _owner->servoPulse(_index, clampf(pulse, kMinPulseUs, kMaxPulseUs));  // 2600 us would exceed the window
}

SuperBitError SuperBit_Servo::off() {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  return _owner->channelOff(_index);
}
