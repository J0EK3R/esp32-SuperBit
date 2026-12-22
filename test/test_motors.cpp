/*
 * test_motors.cpp - DC motor behaviour: channel pairs, directions, duty maths, errors.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

/** OFF counter (12 bit value, ignoring the full-off flag) of channel `ch` in the register file. */
static int offOf(const TwoWire& bus, int ch) {
  int reg = 0x06 + 4 * ch;
  return bus.regs[reg + 2] | ((bus.regs[reg + 3] & 0x0F) << 8);
}
/** True when the full-OFF bit of channel `ch` is set. */
static bool fullOff(const TwoWire& bus, int ch) { return bus.regs[0x06 + 4 * ch + 3] & 0x10; }

/** Returns a board that is started and whose bus log is empty. */
static void startBoard(SuperBit& sb) {
  CHECK(sb.begin(50) == SuperBitError::Ok);
  Wire.log.clear();
}

TEST(motors_direction_table) {
  // {motor, forward channel, reverse channel}: M1/M2 forward on the second channel, M3/M4 on the first.
  const int table[4][3] = {{M1, 9, 8}, {M2, 11, 10}, {M3, 12, 13}, {M4, 14, 15}};
  for (int i = 0; i < 4; i++) {
    SuperBit sb;
    startBoard(sb);
    SuperBit_DCMotor* m = sb.getMotor(table[i][0]);
    CHECK(m->run(100) == SuperBitError::Ok);
    CHECK_EQ(offOf(Wire, table[i][1]), 1600);
    CHECK(fullOff(Wire, table[i][2]));
    CHECK(m->run(-100) == SuperBitError::Ok);
    CHECK_EQ(offOf(Wire, table[i][2]), 1600);
    CHECK(fullOff(Wire, table[i][1]));
  }
}

TEST(motors_run_and_set_speed_maths) {
  SuperBit sb;
  startBoard(sb);
  SuperBit_DCMotor* m = sb.getMotor(M1);
  m->run(255);
  CHECK_EQ(offOf(Wire, 9), 4080);  // 255 * 16
  m->run(-255);
  CHECK_EQ(offOf(Wire, 8), 4080);
  m->run(300);
  CHECK_EQ(offOf(Wire, 9), 4095);  // clamped
  m->setSpeed(1.0f);
  CHECK_EQ(offOf(Wire, 9), 4095);
  m->setSpeed(0.5f);
  CHECK_EQ(offOf(Wire, 9), 2048);
  m->setSpeed(-0.5f);
  CHECK_EQ(offOf(Wire, 8), 2048);
  m->setSpeed(5.0f);
  CHECK_EQ(offOf(Wire, 9), 4095);
  m->setSpeed(-5.0f);
  CHECK_EQ(offOf(Wire, 8), 4095);
  m->setSpeed(0.0f / 0.0f);  // NaN counts as stop
  CHECK(fullOff(Wire, 8) && fullOff(Wire, 9));
}

TEST(motors_zero_coasts_both_channels) {
  SuperBit sb;
  startBoard(sb);
  sb.getMotor(M2)->run(80);
  sb.getMotor(M2)->run(0);
  CHECK(fullOff(Wire, 10) && fullOff(Wire, 11));
  sb.getMotor(M2)->run(80);
  sb.getMotor(M2)->stop();
  CHECK(fullOff(Wire, 10) && fullOff(Wire, 11));
}

TEST(motors_one_transaction_for_two_channels) {
  SuperBit sb;
  startBoard(sb);
  sb.getMotor(M3)->run(50);
  CHECK_EQ(Wire.log.size(), 1);
  CHECK_EQ(Wire.log[0].bytes.size(), 9);  // register + 2 channels * 4 bytes
  CHECK_EQ(Wire.log[0].bytes[0], 0x06 + 4 * 12);
}

TEST(motors_handles_and_range) {
  SuperBit sb;
  CHECK(sb.getMotor(0) == nullptr);
  CHECK(sb.getMotor(5) == nullptr);
  CHECK(sb.getMotor(M1) != nullptr);
  CHECK(sb.getMotor(M1) == sb.getMotor(M1));  // same handle every time
  CHECK(sb.getMotor(M1) != sb.getMotor(M2));
}

TEST(motors_before_begin_report_not_initialized) {
  SuperBit sb;
  SuperBit_DCMotor* m = sb.getMotor(M1);  // global-scope style use before begin() is fine
  CHECK(m->run(10) == SuperBitError::NotInitialized);
  CHECK(sb.lastError() == SuperBitError::NotInitialized);
  CHECK_EQ(Wire.log.size(), 0);  // nothing was written
  SuperBit_DCMotor loose;        // a handle that never came from a board
  CHECK(loose.run(10) == SuperBitError::NotInitialized);
}

TEST(motors_failed_begin_keeps_board_unusable) {
  SuperBit sb;
  Wire.deviceAddress = 0x55;
  CHECK(sb.begin(50) == SuperBitError::I2cNack);
  CHECK(sb.lastError() == SuperBitError::I2cNack);
  CHECK_EQ(sb.lastI2cStatus(), 2);
  CHECK(sb.getMotor(M1)->run(10) == SuperBitError::NotInitialized);
}

TEST(motors_stop_all_writes_only_motor_channels) {
  SuperBit sb;
  startBoard(sb);
  sb.getMotor(M1)->run(100);
  sb.getMotor(M4)->run(-100);
  sb.setPWMRaw(0, 0, 300);  // a servo channel
  Wire.log.clear();
  CHECK(sb.stopAllMotors() == SuperBitError::Ok);
  CHECK_EQ(Wire.log.size(), 1);
  CHECK_EQ(Wire.log[0].bytes[0], 0x06 + 32);  // starts at channel 8
  CHECK_EQ(Wire.log[0].bytes.size(), 33);     // ends with channel 15
  for (int ch = 8; ch < 16; ch++) CHECK(fullOff(Wire, ch));
  CHECK_EQ(offOf(Wire, 0), 300);  // the servo channel is untouched
}

TEST(motors_run_dual) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.runMotors(M1, 255, M4, -255) == SuperBitError::Ok);
  CHECK_EQ(offOf(Wire, 9), 4080);
  CHECK_EQ(offOf(Wire, 15), 4080);
  CHECK(sb.runMotors(M1, 1, 9, 1) == SuperBitError::InvalidArgument);
}

TEST(board_raw_channel_helpers) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.setPWM(2, 1000) == SuperBitError::Ok);
  CHECK_EQ(offOf(Wire, 2), 1000);
  CHECK(sb.setPWM(2, 5000) == SuperBitError::Ok);  // above 4095 = full on
  CHECK(Wire.regs[0x06 + 8 + 1] & 0x10);
  CHECK(sb.setPin(2, false) == SuperBitError::Ok);
  CHECK(fullOff(Wire, 2));
  CHECK(sb.channelOff(2) == SuperBitError::Ok);
  CHECK(sb.channelOff(16) == SuperBitError::InvalidArgument);
  CHECK(sb.lastError() == SuperBitError::InvalidArgument);
  sb.clearError();
  CHECK(sb.lastError() == SuperBitError::Ok);
}

TEST(board_uses_given_wire_and_config) {
  SuperBit sb;
  SuperBitConfig cfg;
  cfg.wire = &Wire1;
  cfg.pwmFrequencyHz = 1000;
  cfg.generalCallReset = false;
  CHECK(sb.begin(cfg) == SuperBitError::Ok);
  CHECK_EQ(Wire.log.size(), 0);
  CHECK_EQ(Wire1.regs[0xFE], Pca9685::prescaleFor(1000));
  CHECK_EQ(Wire1.log.size(), 5);  // no SWRST
  sb.getMotor(M1)->run(10);
  CHECK_EQ(Wire.log.size(), 0);   // the legacy default bus is not used
}

TEST(board_legacy_begin_does_not_start_the_bus) {
  SuperBit sb;
  CHECK(sb.begin(50) == SuperBitError::Ok);
  CHECK_EQ(Wire.beginCalls, 0);  // the sketch starts the bus, not the library
}

TEST(board_default_frequency_is_50hz) {
  SuperBit sb;
  CHECK(sb.begin() == SuperBitError::Ok);
  CHECK_EQ(Wire.regs[0xFE], 121);
}
