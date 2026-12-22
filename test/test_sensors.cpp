/*
 * test_sensors.cpp - digital and analog sensor modules: polarity, pull modes, ultrasonic timing,
 * ADC scaling, rocker decision tree, vibration callbacks, error handling.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

/** A board with the mPython pin table (started, bus log not interesting). */
static void startBoard(SuperBit& sb) {
  sb.setPins(SuperBitPins::mPython());
  CHECK(sb.begin(50) == SuperBitError::Ok);
}

TEST(sensors_ir_polarity_and_pull) {
  SuperBit sb;
  startBoard(sb);
  fake::pinLevels[32] = LOW;  // port 2 first pin = GPIO32
  CHECK(sb.irObstacle(PORT_P1P2));
  CHECK_EQ(fake::pinModes[32], INPUT_PULLUP);
  fake::pinLevels[32] = HIGH;
  CHECK(!sb.irObstacle(PORT_P1P2));
}

TEST(sensors_button_pir_collision_polarity) {
  SuperBit sb;
  startBoard(sb);
  fake::pinLevels[32] = LOW;
  CHECK(sb.buttonPressed(PORT_P1P2));
  CHECK(!sb.collisionHit(PORT_P1P2));
  CHECK(!sb.pirMotion(PORT_P1P2));
  CHECK_EQ(fake::pinModes[32], INPUT_PULLDOWN);  // the last call was the PIR
  fake::pinLevels[32] = HIGH;
  CHECK(!sb.buttonPressed(PORT_P1P2));
  CHECK(sb.collisionHit(PORT_P1P2));
  CHECK_EQ(fake::pinModes[32], INPUT_PULLUP);
  CHECK(sb.pirMotion(PORT_P1P2));
  CHECK_EQ(fake::pinModes[32], INPUT_PULLDOWN);
}

TEST(sensors_pir_does_not_drive_the_pin) {
  SuperBit sb;
  startBoard(sb);
  sb.pirMotion(PORT_P1P2);
  CHECK_EQ(fake::countWrites(32, HIGH) + fake::countWrites(32, LOW), 0);  // original wrote 1 here
}

TEST(sensors_input_only_pin_gets_plain_input_mode) {
  SuperBit sb;
  startBoard(sb);
  fake::pinLevels[39] = LOW;  // port 1 first pin = GPIO39 (input only, no pull resistor)
  CHECK(sb.irObstacle(PORT_P4P6));
  CHECK_EQ(fake::pinModes[39], INPUT);
}

TEST(sensors_errors_for_digital_ports) {
  SuperBit sb;
  startBoard(sb);
  CHECK(!sb.irObstacle((SuperBitPort)0));
  CHECK(sb.lastError() == SuperBitError::InvalidPort);
  sb.clearError();
  CHECK(!sb.buttonPressed((SuperBitPort)7));
  CHECK(sb.lastError() == SuperBitError::InvalidPort);
  SuperBit bare;  // no pin table at all
  CHECK(bare.begin(50) == SuperBitError::Ok);
  CHECK(!bare.irObstacle(PORT_P1P2));
  CHECK(bare.lastError() == SuperBitError::PinUnavailable);
  CHECK_EQ(fake::pinLog.size(), 0);  // no pin was touched
}

TEST(sensors_ultrasonic_pulse_and_distance) {
  SuperBit sb;
  startBoard(sb);
  fake::pulseHook = [](uint8_t pin, uint8_t state, unsigned long timeout) -> unsigned long {
    CHECK_EQ(pin, 35);  // echo = second pin of port 2 = GPIO35
    CHECK_EQ(state, HIGH);
    CHECK_EQ(timeout, 29000);
    return 2900;
  };
  CHECK_EQ(sb.ultrasonicCm(PORT_P1P2), 50);  // 2900 us / 58
  // Trigger = GPIO32: output, LOW, then 2 us later HIGH, 10 us later LOW.
  CHECK_EQ(fake::pinModes[32], OUTPUT);
  CHECK_EQ(fake::pinModes[35], INPUT);
  std::vector<fake::PinEvent> writes;
  for (const auto& e : fake::pinLog)
    if (e.kind == fake::PinEvent::Write && e.pin == 32) writes.push_back(e);
  CHECK_EQ(writes.size(), 3);
  CHECK_EQ(writes[0].value, LOW);
  CHECK_EQ(writes[1].value, HIGH);
  CHECK_EQ(writes[2].value, LOW);
  CHECK_EQ(writes[1].us - writes[0].us, 2);
  CHECK_EQ(writes[2].us - writes[1].us, 10);
}

TEST(sensors_ultrasonic_timeout_and_errors) {
  SuperBit sb;
  startBoard(sb);
  fake::pulseHook = [](uint8_t, uint8_t, unsigned long) -> unsigned long { return 0; };
  CHECK_EQ(sb.ultrasonicCm(PORT_P1P2), -1);
  CHECK(sb.lastError() == SuperBitError::Timeout);
  sb.clearError();
  // Port 1 trigger is GPIO39 (input only): refused before any pin access.
  fake::pinLog.clear();
  CHECK_EQ(sb.ultrasonicCm(PORT_P4P6), -1);
  CHECK(sb.lastError() == SuperBitError::PinNotOutput);
  CHECK_EQ(fake::pinLog.size(), 0);
  CHECK_EQ(sb.ultrasonicCm((SuperBitPort)9), -1);
  CHECK(sb.lastError() == SuperBitError::InvalidPort);
}

TEST(sensors_analog_scaling) {
  SuperBit sb;
  startBoard(sb);
  // Port 4 first pin = GPIO36. 3300 mV = 1023, 1650 mV = 511.
  fake::millivolts[36] = 3300;
  CHECK_EQ(sb.soundLevel(PORT_P10P9), 1023);
  CHECK_EQ(sb.potentiometer(PORT_P10P9), 1023);
  fake::millivolts[36] = 1650;
  CHECK_EQ(sb.soundLevel(PORT_P10P9), 511);
  fake::millivolts[36] = 0;
  CHECK_EQ(sb.soundLevel(PORT_P10P9), 0);
  fake::millivolts[36] = 3500;  // above the scale: clamped
  CHECK_EQ(sb.soundLevel(PORT_P10P9), 1023);
}

TEST(sensors_light_is_inverted_zero_to_1023) {
  SuperBit sb;
  startBoard(sb);
  fake::millivolts[36] = 0;
  CHECK_EQ(sb.lightLevel(PORT_P10P9), 1023);  // original: 1024 - 0
  fake::millivolts[36] = 3300;
  CHECK_EQ(sb.lightLevel(PORT_P10P9), 0);     // original: 1024 - 1023 = 1
  fake::millivolts[36] = 1650;
  CHECK_EQ(sb.lightLevel(PORT_P10P9), 512);
}

TEST(sensors_analog_errors) {
  SuperBit sb;
  startBoard(sb);
  CHECK_EQ(sb.soundLevel(PORT_P7P8), -1);  // only ports 1..4 exist for analog modules
  CHECK(sb.lastError() == SuperBitError::InvalidPort);
  CHECK_EQ(sb.soundLevel((SuperBitPort)0), -1);
  sb.setPins(SuperBitPins().set(1, 16));  // GPIO16 has no ADC channel
  CHECK_EQ(sb.soundLevel(PORT_P1P2), -1);
  CHECK(sb.lastError() == SuperBitError::PinNotAnalog);
}

/** Sets the rocker voltages: x on GPIO32 (port 2, first pin), y on GPIO35 (second pin). */
static void stick(int xRaw, int yRaw) {
  fake::millivolts[32] = xRaw * 3300 / 1023;
  fake::millivolts[35] = yRaw * 3300 / 1023;
}

TEST(sensors_rocker_decision_tree) {
  SuperBit sb;
  startBoard(sb);
  stick(500, 500);
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_NONE);
  stick(50, 500);
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_LEFT);
  stick(900, 500);
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_RIGHT);
  stick(500, 50);
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_DOWN);
  stick(500, 900);
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_UP);
  stick(50, 900);  // diagonal: left/right wins
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_LEFT);
  stick(900, 50);
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_RIGHT);
  stick(101, 101);  // just inside the dead zone
  CHECK(sb.rocker(PORT_P1P2) == ROCKER_NONE);
}

TEST(sensors_rocker_ports_and_errors) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.rocker(PORT_P10P9) == ROCKER_NONE);
  CHECK(sb.lastError() == SuperBitError::InvalidPort);
  // Port 3 (P0 = GPIO33, P3 = GPIO34) works on the mPython board.
  fake::millivolts[33] = 100;
  fake::millivolts[34] = 1650;
  CHECK(sb.rocker(PORT_P0P3) == ROCKER_LEFT);
}

static int g_vibrationCalls = 0;
static void vibrationHandler() { g_vibrationCalls++; }
static void otherHandler() {}

TEST(sensors_vibration_callback_registered_once) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.onVibration(PORT_P1P2, vibrationHandler) == SuperBitError::Ok);
  CHECK(fake::isr[32] == vibrationHandler);
  CHECK_EQ(fake::isrMode[32], FALLING);
  CHECK_EQ(fake::pinModes[32], INPUT_PULLUP);
  g_vibrationCalls = 0;
  fake::isr[32]();
  CHECK_EQ(g_vibrationCalls, 1);
  CHECK(sb.onVibration(PORT_P1P2, otherHandler) == SuperBitError::Ok);  // replaces
  CHECK(fake::isr[32] == otherHandler);
  CHECK(sb.offVibration(PORT_P1P2) == SuperBitError::Ok);
  CHECK(fake::isr[32] == nullptr);
  CHECK(sb.onVibration(PORT_P1P2, nullptr) == SuperBitError::InvalidArgument);
  CHECK(sb.onVibration((SuperBitPort)0, vibrationHandler) == SuperBitError::InvalidPort);
  CHECK(sb.offVibration((SuperBitPort)0) == SuperBitError::InvalidPort);
}
