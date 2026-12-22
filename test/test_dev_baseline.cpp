/*
 * test_dev_baseline.cpp - pins the behaviour of the original `dev` DC motor code
 * so the following refactoring steps can show that the golden values did not change.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

// Channel n lives at register 0x06 + 4 * n; value bytes are ON_L, ON_H, OFF_L, OFF_H.
static uint16_t offCount(const TwoWire& bus, int channel) {
  int reg = 0x06 + 4 * channel;
  return (uint16_t)(bus.regs[reg + 2] | (bus.regs[reg + 3] << 8));
}

TEST(baseline_begin_sets_prescale_for_50hz) {
  SuperBit sb;
  sb.begin(50);
  CHECK_EQ(Wire.regs[0xFE], 121);  // 25 MHz / 4096 / 50 Hz - 1, rounded
}

TEST(baseline_motor_one_forward_full) {
  SuperBit sb;
  sb.begin(50);
  sb.getMotor(M1)->setSpeed(1.0f);
  CHECK_EQ(offCount(Wire, 9), 4095);  // M1 forward drives channel 9 ...
  CHECK_EQ(offCount(Wire, 8), 0);     // ... and keeps channel 8 low
}

TEST(baseline_motor_three_reverse_half) {
  SuperBit sb;
  sb.begin(50);
  sb.getMotor(M3)->setSpeed(-0.5f);
  CHECK_EQ(offCount(Wire, 13), 2048);  // M3 reverse drives channel 13
  CHECK_EQ(offCount(Wire, 12), 0);
}
