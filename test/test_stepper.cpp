/*
 * test_stepper.cpp - stepper phases (against the transcribed original), timing,
 * non-blocking operation and isolation from other channels.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

/** One channel write of the original V1 `setStepper`: setPwm(channel, on, off). */
struct OrigWrite {
  int channel;
  int on;
  int off;
};

// Constants STP_CHA..STP_CHD of V1 main.ts: A = 2047/4095, B = 1/2047, C = 1023/3071, D = 3071/1023.
// Transcribed call by call from V1 setStepper(index, dir):
static const OrigWrite kB1Forward[4] = {{11, 2047, 4095}, {9, 1, 2047}, {10, 1023, 3071}, {8, 3071, 1023}};
static const OrigWrite kB1Reverse[4] = {{8, 2047, 4095}, {10, 1, 2047}, {9, 1023, 3071}, {11, 3071, 1023}};
static const OrigWrite kB2Forward[4] = {{12, 2047, 4095}, {14, 1, 2047}, {13, 1023, 3071}, {15, 3071, 1023}};
static const OrigWrite kB2Reverse[4] = {{15, 2047, 4095}, {13, 1, 2047}, {14, 1023, 3071}, {12, 3071, 1023}};

/** Checks the register file against the four writes of the original. */
static void expectOriginal(const OrigWrite (&w)[4]) {
  for (int i = 0; i < 4; i++) {
    int reg = 0x06 + 4 * w[i].channel;
    CHECK_EQ(Wire.regs[reg] | (Wire.regs[reg + 1] << 8), w[i].on);
    CHECK_EQ(Wire.regs[reg + 2] | (Wire.regs[reg + 3] << 8), w[i].off);
  }
}

static void startBoard(SuperBit& sb, uint16_t freq = 50) {
  CHECK(sb.begin(freq) == SuperBitError::Ok);
  Wire.log.clear();
}

static int off(int ch) { return Wire.regs[0x06 + 4 * ch + 2] | (Wire.regs[0x06 + 4 * ch + 3] << 8); }
static bool isFullOff(int ch) { return Wire.regs[0x06 + 4 * ch + 3] & 0x10; }

TEST(stepper_phase_tables_match_the_original) {
  SuperBit sb;
  startBoard(sb);
  sb.getStepper(STEPPER_B1)->start(90);
  expectOriginal(kB1Forward);
  sb.getStepper(STEPPER_B1)->start(-90);
  expectOriginal(kB1Reverse);
  sb.getStepper(STEPPER_B2)->start(90);
  expectOriginal(kB2Forward);
  sb.getStepper(STEPPER_B2)->start(-90);
  expectOriginal(kB2Reverse);
}

TEST(stepper_start_is_one_four_channel_transaction) {
  SuperBit sb;
  startBoard(sb);
  sb.getStepper(STEPPER_B2)->start(90);
  CHECK_EQ(Wire.log.size(), 1);
  CHECK_EQ(Wire.log[0].bytes.size(), 17);  // register + 4 channels * 4 bytes
  CHECK_EQ(Wire.log[0].bytes[0], 0x06 + 4 * 12);
}

TEST(stepper_durations) {
  const struct {
    float degrees;
    uint32_t ms;
  } cases[] = {{360, 10240}, {90, 2560}, {-180, 5120}, {TURN_5, 51200}, {720, 20480}};
  for (const auto& c : cases) {
    SuperBit sb;
    startBoard(sb);
    SuperBit_Stepper* st = sb.getStepper(STEPPER_B1);
    CHECK(st->start(c.degrees) == SuperBitError::Ok);
    fake::nowUs += (c.ms - 1) * 1000UL;
    sb.update();
    CHECK(st->busy());  // one millisecond early: still running
    fake::nowUs += 1000;
    sb.update();
    CHECK(!st->busy());
    CHECK(isFullOff(8) && isFullOff(9) && isFullOff(10) && isFullOff(11));
  }
}

TEST(stepper_zero_degrees_is_a_noop) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.getStepper(STEPPER_B1)->start(0) == SuperBitError::Ok);
  CHECK(!sb.getStepper(STEPPER_B1)->busy());
  CHECK_EQ(Wire.log.size(), 0);
  CHECK(sb.getStepper(STEPPER_B1)->rotate(0) == SuperBitError::Ok);
  CHECK_EQ(Wire.log.size(), 0);
}

TEST(stepper_deadline_survives_millis_wraparound) {
  SuperBit sb;
  startBoard(sb);
  fake::millisOffset = 0xFFFFFFFFu - 1000;  // 1 s before the 32 bit counter wraps
  SuperBit_Stepper* st = sb.getStepper(STEPPER_B1);
  st->start(90);  // 2560 ms: the deadline lies behind the wrap
  fake::nowUs += 2000 * 1000UL;
  sb.update();
  CHECK(st->busy());
  fake::nowUs += 561 * 1000UL;
  sb.update();
  CHECK(!st->busy());
}

TEST(stepper_stop_only_touches_its_own_channels) {
  SuperBit sb;
  startBoard(sb);
  sb.getStepper(STEPPER_B1)->start(720);
  sb.getStepper(STEPPER_B2)->start(720);
  sb.getServo(S1)->angle180(90);
  Wire.log.clear();
  sb.getStepper(STEPPER_B1)->stop();
  CHECK_EQ(Wire.log.size(), 1);
  CHECK_EQ(Wire.log[0].bytes[0], 0x06 + 4 * 8);  // starts at channel 8 ...
  CHECK_EQ(Wire.log[0].bytes.size(), 17);          // ... and covers exactly 8..11
  CHECK(sb.getStepper(STEPPER_B2)->busy());
  expectOriginal(kB2Forward);  // B2 registers are still the running pattern
  CHECK_EQ(off(0), 307);       // servo untouched
}

TEST(stepper_finishing_does_not_stop_other_motors) {
  SuperBit sb;
  startBoard(sb);
  sb.getStepper(STEPPER_B1)->start(90);
  sb.getMotor(M3)->run(100);  // M3 shares channels with B2, which is idle
  Wire.log.clear();
  fake::nowUs += 3000 * 1000UL;
  sb.update();
  CHECK_EQ(Wire.log.size(), 1);  // only the four channels of B1 were written
  CHECK_EQ(off(12), 1600);       // M3 keeps running (original: MotorStopAll killed it)
}

TEST(stepper_blocks_dc_motors_on_its_channels) {
  SuperBit sb;
  startBoard(sb);
  sb.getStepper(STEPPER_B1)->start(360);
  Wire.log.clear();
  CHECK(sb.getMotor(M1)->run(100) == SuperBitError::ChannelBusy);
  CHECK(sb.getMotor(M2)->setSpeed(1) == SuperBitError::ChannelBusy);
  CHECK(sb.setPWM(9, 100) == SuperBitError::ChannelBusy);
  CHECK_EQ(Wire.log.size(), 0);  // nothing written
  CHECK(sb.getMotor(M3)->run(100) == SuperBitError::Ok);  // the other pair is free
  CHECK(sb.getMotor(M1)->stop() == SuperBitError::ChannelBusy);
  sb.getStepper(STEPPER_B1)->stop();
  CHECK(sb.getMotor(M1)->run(100) == SuperBitError::Ok);
}

TEST(stepper_stop_all_motors_ends_stepper_moves) {
  SuperBit sb;
  startBoard(sb);
  sb.getStepper(STEPPER_B1)->start(360);
  sb.getStepper(STEPPER_B2)->run(true);
  CHECK(sb.stopAllMotors() == SuperBitError::Ok);
  CHECK(!sb.getStepper(STEPPER_B1)->busy());
  CHECK(!sb.getStepper(STEPPER_B2)->busy());
  for (int ch = 8; ch < 16; ch++) CHECK(isFullOff(ch));
}

TEST(stepper_endless_run_until_stop) {
  SuperBit sb;
  startBoard(sb);
  SuperBit_Stepper* st = sb.getStepper(STEPPER_B1);
  CHECK(st->run(false) == SuperBitError::Ok);
  expectOriginal(kB1Reverse);
  fake::nowUs += 4000000000UL;  // about an hour later
  sb.update();
  CHECK(st->busy());
  CHECK(st->stop() == SuperBitError::Ok);
  CHECK(!st->busy());
}

TEST(stepper_blocking_rotate_takes_the_time) {
  SuperBit sb;
  startBoard(sb);
  uint32_t before = fake::nowUs;
  CHECK(sb.getStepper(STEPPER_B1)->rotate(TURN_1_4) == SuperBitError::Ok);
  uint32_t ms = (fake::nowUs - before) / 1000;
  CHECK(ms >= 2560 && ms <= 2565);
  CHECK(!sb.getStepper(STEPPER_B1)->busy());
  CHECK(isFullOff(8) && isFullOff(11));
  before = fake::nowUs;
  CHECK(sb.getStepper(STEPPER_B2)->rotateTurns(0.5f) == SuperBitError::Ok);
  ms = (fake::nowUs - before) / 1000;
  CHECK(ms >= 5120 && ms <= 5125);
}

TEST(stepper_dual_each_stops_at_its_own_deadline) {
  SuperBit sb;
  startBoard(sb);
  uint32_t before = fake::nowUs;
  // B1 turns 2 revolutions (20480 ms), B2 one (10240 ms). B2 must stop first, B1 keeps going.
  CHECK(sb.stepperDual(720, 360) == SuperBitError::Ok);
  uint32_t total = (fake::nowUs - before) / 1000;
  CHECK(total >= 20480 && total <= 20490);
  // Find the moment B2 was switched off in the transaction log: its off-write must come
  // before B1's off-write, and nothing else was written after the start pair.
  int b1Off = -1, b2Off = -1;
  for (size_t i = 0; i < Wire.log.size(); i++) {
    const auto& t = Wire.log[i];
    if (t.bytes.size() == 17 && t.bytes[3 + 0] == 0 && (t.bytes[4] & 0x10)) {
      if (t.bytes[0] == 0x06 + 4 * 8) b1Off = (int)i;
      if (t.bytes[0] == 0x06 + 4 * 12) b2Off = (int)i;
    }
  }
  CHECK(b2Off >= 0 && b1Off > b2Off);
  CHECK(!sb.getStepper(STEPPER_B1)->busy() && !sb.getStepper(STEPPER_B2)->busy());
}

TEST(stepper_dual_with_one_idle_stepper) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.stepperDual(0, 90) == SuperBitError::Ok);
  CHECK(isFullOff(12));  // B2 finished
  for (size_t i = 0; i < Wire.log.size(); i++) CHECK(Wire.log[i].bytes[0] >= 0x06 + 4 * 12);  // B1 never written
}

TEST(stepper_errors) {
  SuperBit sb;
  SuperBit_Stepper* st = sb.getStepper(STEPPER_B1);
  CHECK(st->start(90) == SuperBitError::NotInitialized);
  startBoard(sb, 1000);
  CHECK(st->start(90) == SuperBitError::WrongFrequency);
  CHECK(!st->busy());
  SuperBit sb2;
  startBoard(sb2);
  st = sb2.getStepper(STEPPER_B1);
  CHECK(st->start(0.0f / 0.0f) == SuperBitError::InvalidArgument);
  CHECK(st->start(1e9f) == SuperBitError::InvalidArgument);
  CHECK(sb2.getStepper(0) == nullptr);
  CHECK(sb2.getStepper(3) == nullptr);
  CHECK(sb2.stepperDual(90, 0.0f / 0.0f) == SuperBitError::InvalidArgument);
  CHECK(!sb2.getStepper(STEPPER_B1)->busy());  // the valid half was stopped again
}
