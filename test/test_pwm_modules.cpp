/*
 * test_pwm_modules.cpp - vibration motor and RGB module: LEDC setup, duty maths, truth table,
 * P12 claim and pin errors.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

using fake::LedcEvent;

/** Last duty written to `pin` through ledcWrite, -1 if none. */
static long lastDuty(int pin) {
  for (size_t i = fake::ledcLog.size(); i-- > 0;)
    if (fake::ledcLog[i].kind == LedcEvent::Write && fake::ledcLog[i].pin == pin) return fake::ledcLog[i].a;
  return -1;
}

/** Number of ledcAttach calls for `pin`. */
static int attaches(int pin) {
  int n = 0;
  for (const auto& e : fake::ledcLog)
    if (e.kind == LedcEvent::Attach && e.pin == pin) n++;
  return n;
}

static void startBpi(SuperBit& sb) {
  sb.setPins(SuperBitPins::bpiBit());  // has P12, P13, P14
  CHECK(sb.begin(50) == SuperBitError::Ok);
}

TEST(pwm_vibration_motor_duty_and_setup) {
  SuperBit sb;
  startBpi(sb);
  CHECK(sb.vibrationMotor(PORT_P1P2, 1023) == SuperBitError::Ok);  // GPIO32
  CHECK_EQ(attaches(32), 1);
  CHECK_EQ(fake::ledcLog[0].a, 1000);  // 1 kHz
  CHECK_EQ(fake::ledcLog[0].b, 12);    // 12 bit, never the buzzer's 10 bit
  CHECK_EQ(lastDuty(32), 4095);
  sb.vibrationMotor(PORT_P1P2, 0);
  CHECK_EQ(lastDuty(32), 0);
  sb.vibrationMotor(PORT_P1P2, 512);
  CHECK_EQ(lastDuty(32), 512 * 4095 / 1023);
  sb.vibrationMotor(PORT_P1P2, 5000);  // clamped to 1023
  CHECK_EQ(lastDuty(32), 4095);
  CHECK_EQ(attaches(32), 1);  // attached only once
}

TEST(pwm_vibration_motor_errors) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());
  sb.begin(50);
  CHECK(sb.vibrationMotor(PORT_P4P6, 10) == SuperBitError::PinNotOutput);  // GPIO39 input only
  CHECK(sb.vibrationMotor((SuperBitPort)0, 10) == SuperBitError::InvalidPort);
  CHECK_EQ(fake::ledcLog.size(), 0);
  fake::ledcAttachOk = false;
  CHECK(sb.vibrationMotor(PORT_P1P2, 10) == SuperBitError::PinInUse);  // LEDC refused the pin
  CHECK_EQ(lastDuty(32), -1);
}

TEST(pwm_rgb_module_values_and_pins) {
  SuperBit sb;
  startBpi(sb);
  CHECK(sb.rgbModule(10, 20, 30) == SuperBitError::Ok);
  // BPI-BIT: P13 = GPIO18 (red), P14 = GPIO19 (green), P12 = GPIO2 (blue).
  CHECK_EQ(lastDuty(18), 10);
  CHECK_EQ(lastDuty(19), 20);
  CHECK_EQ(lastDuty(2), 30);
  CHECK_EQ(fake::ledcLog[0].b, 8);  // 8 bit
  CHECK_EQ(fake::ledcLog[0].a, 1000);
}

TEST(pwm_rgb_module_color_truth_table) {
  const struct {
    SuperBitColor color;
    int r, g, b;
  } table[] = {{COLOR_OFF, 0, 0, 0},     {COLOR_RED, 1, 0, 0},  {COLOR_GREEN, 0, 1, 0},
               {COLOR_BLUE, 0, 0, 1},    {COLOR_WHITE, 1, 1, 1}, {COLOR_CYAN, 0, 1, 1},
               {COLOR_PINKISH, 1, 0, 1}, {COLOR_YELLOW, 1, 1, 0}};
  SuperBit sb;
  startBpi(sb);
  for (const auto& row : table) {
    CHECK(sb.rgbModuleColor(row.color) == SuperBitError::Ok);
    CHECK_EQ(lastDuty(18), row.r * 255);
    CHECK_EQ(lastDuty(19), row.g * 255);
    CHECK_EQ(lastDuty(2), row.b * 255);
  }
  CHECK(sb.rgbModuleColor((SuperBitColor)8) == SuperBitError::InvalidArgument);
}

TEST(pwm_rgb_module_needs_p12) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());  // no P12
  sb.begin(50);
  CHECK(sb.rgbModule(1, 2, 3) == SuperBitError::PinUnavailable);
  CHECK_EQ(fake::ledcLog.size(), 0);  // nothing was attached, not even red and green
}

TEST(pwm_rgb_module_release_frees_pins) {
  SuperBit sb;
  startBpi(sb);
  sb.rgbModule(1, 2, 3);
  CHECK(sb.releaseRgbModule() == SuperBitError::Ok);
  int detaches = 0;
  for (const auto& e : fake::ledcLog)
    if (e.kind == LedcEvent::Detach) detaches++;
  CHECK_EQ(detaches, 3);
  CHECK(sb.rgbModule(4, 5, 6) == SuperBitError::Ok);  // attaches again
  CHECK_EQ(attaches(18), 2);
}
