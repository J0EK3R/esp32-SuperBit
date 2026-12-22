/*
 * test_servos.cpp - servo pulse maths (golden counts), clamps, channel mapping, errors.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

/** OFF counter of channel `ch`; ON counter must be 0 for servo pulses. */
static int offOf(int ch) {
  int reg = 0x06 + 4 * ch;
  CHECK_EQ(Wire.regs[reg] | (Wire.regs[reg + 1] << 8), 0);  // ON = 0
  return Wire.regs[reg + 2] | ((Wire.regs[reg + 3] & 0x0F) << 8);
}

static void startBoard(SuperBit& sb, uint16_t freq = 50) { CHECK(sb.begin(freq) == SuperBitError::Ok); }

TEST(servo_angle180_golden_counts) {
  SuperBit sb;
  startBoard(sb);
  SuperBit_Servo* s = sb.getServo(S1);
  s->angle180(0);
  CHECK_EQ(offOf(0), 122);
  s->angle180(90);
  CHECK_EQ(offOf(0), 307);
  s->angle180(180);
  CHECK_EQ(offOf(0), 491);
  s->angle180(500);  // clamped
  CHECK_EQ(offOf(0), 491);
  s->angle180(-20);
  CHECK_EQ(offOf(0), 122);
}

TEST(servo_angle270_golden_counts) {
  SuperBit sb;
  startBoard(sb);
  SuperBit_Servo* s = sb.getServo(S2);
  s->angle270(0);
  CHECK_EQ(offOf(1), 122);
  s->angle270(135);
  CHECK_EQ(offOf(1), 307);
  s->angle270(270);
  CHECK_EQ(offOf(1), 491);
  s->angle270(1000);
  CHECK_EQ(offOf(1), 491);
}

TEST(servo_spin360_golden_counts) {
  SuperBit sb;
  startBoard(sb);
  SuperBit_Servo* s = sb.getServo(S3);
  s->spin360(SERVO_STOP, 55);  // speed is ignored when stopping
  CHECK_EQ(offOf(2), 299);
  s->spin360(SERVO_FORWARD, 0);
  CHECK_EQ(offOf(2), 307);
  s->spin360(SERVO_FORWARD, 90);
  CHECK_EQ(offOf(2), 122);
  s->spin360(SERVO_REVERSE, 0);
  CHECK_EQ(offOf(2), 307);
  s->spin360(SERVO_REVERSE, 90);
  CHECK_EQ(offOf(2), 491);
  s->spin360(SERVO_REVERSE, 500);  // clamped to 90
  CHECK_EQ(offOf(2), 491);
  s->spin360(SERVO_FORWARD, -5);   // clamped to 0
  CHECK_EQ(offOf(2), 307);
}

TEST(servo_spin360_rotatable_golden_counts) {
  SuperBit sb;
  startBoard(sb);
  SuperBit_Servo* s = sb.getServo(S4);
  s->spin360Rotatable(SERVO_STOP, 0);
  CHECK_EQ(offOf(3), 348);
  s->spin360Rotatable(SERVO_FORWARD, 0);
  CHECK_EQ(offOf(3), 348);
  s->spin360Rotatable(SERVO_FORWARD, 90);
  CHECK_EQ(offOf(3), 163);
  s->spin360Rotatable(SERVO_REVERSE, 70);
  CHECK_EQ(offOf(3), 491);
  s->spin360Rotatable(SERVO_REVERSE, 90);  // original 2600 us, limited to 2400 us
  CHECK_EQ(offOf(3), 491);
}

TEST(servo_channel_mapping_s1_to_s8) {
  for (int n = 1; n <= 8; n++) {
    SuperBit sb;
    startBoard(sb);
    CHECK(sb.getServo(n)->angle180(90) == SuperBitError::Ok);
    CHECK_EQ(offOf(n - 1), 307);
    CHECK_EQ(Wire.log.back().bytes[0], 0x06 + 4 * (n - 1));
  }
}

TEST(servo_numbers_outside_s1_s8_are_rejected) {
  SuperBit sb;
  CHECK(sb.getServo(0) == nullptr);
  CHECK(sb.getServo(9) == nullptr);
  CHECK(sb.getServo(S8) != nullptr);
}

TEST(servo_wrong_frequency_writes_nothing) {
  SuperBit sb;
  startBoard(sb, 1000);
  Wire.log.clear();
  CHECK(sb.getServo(S1)->angle180(90) == SuperBitError::WrongFrequency);
  CHECK(sb.lastError() == SuperBitError::WrongFrequency);
  CHECK_EQ(Wire.log.size(), 0);
}

TEST(servo_other_valid_frequency_scales_counts) {
  SuperBit sb;
  startBoard(sb, 100);  // period 10 ms: 1500 us -> 614.4 counts
  sb.getServo(S1)->angle180(90);
  CHECK_EQ(offOf(0), 614);
}

TEST(servo_off_and_errors) {
  SuperBit sb;
  SuperBit_Servo* s = sb.getServo(S1);
  CHECK(s->angle180(10) == SuperBitError::NotInitialized);  // before begin()
  startBoard(sb);
  s->angle180(90);
  CHECK(s->off() == SuperBitError::Ok);
  CHECK(Wire.regs[0x06 + 3] & 0x10);  // full-off bit
  CHECK(s->angle180(0.0f / 0.0f) == SuperBitError::InvalidArgument);
  CHECK(s->spin360((SuperBitServoDir)9, 1) == SuperBitError::InvalidArgument);
  SuperBit_Servo loose;
  CHECK(loose.off() == SuperBitError::NotInitialized);
}

TEST(servo_does_not_touch_motor_channels) {
  SuperBit sb;
  startBoard(sb);
  sb.getMotor(M1)->run(100);
  sb.getServo(S1)->angle180(90);
  CHECK_EQ(Wire.regs[0x06 + 4 * 9 + 2] | (Wire.regs[0x06 + 4 * 9 + 3] << 8), 1600);
}
