/*
 * test_pins.cpp - pin presets, the pin table API, port mapping and capability checks.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "SuperBitPins.h"
#include "Wire.h"
#include "test_main.h"

TEST(pins_mpython_preset_matches_the_variant) {
  SuperBitPins p = SuperBitPins::mPython();
  const int expected[21] = {33, 32, 35, 34, 39, 0, 16, 17, 26, 25, 36, 2, -1, 18, 19, 21, 5, -1, -1, 22, 23};
  for (int i = 0; i <= 20; i++) CHECK_EQ(p.gpio(i), expected[i]);
  CHECK_EQ(p.sda(), 23);
  CHECK_EQ(p.scl(), 22);
}

TEST(pins_bpibit_preset_matches_the_variant) {
  SuperBitPins p = SuperBitPins::bpiBit();
  const int expected[21] = {25, 32, 33, 13, 15, 35, 12, 14, 16, 17, 26, 27, 2, 18, 19, 23, 5, -1, -1, 22, 21};
  for (int i = 0; i <= 20; i++) CHECK_EQ(p.gpio(i), expected[i]);
  CHECK_EQ(p.sda(), 21);
  CHECK_EQ(p.scl(), 22);
}

TEST(pins_set_is_chainable_and_bounds_checked) {
  SuperBitPins p;
  CHECK_EQ(p.gpio(0), -1);
  p.set(0, 4).set(12, 5);
  CHECK_EQ(p.gpio(0), 4);
  CHECK_EQ(p.gpio(12), 5);
  p.set(21, 7);  // outside the table: ignored
  CHECK_EQ(p.gpio(21), -1);
  CHECK_EQ(p.gpio(200), -1);
  p.set(0, -1);  // removes the mapping
  CHECK_EQ(p.gpio(0), -1);
}

TEST(pins_port_table) {
  const int expected[6][2] = {{4, 6}, {1, 2}, {0, 3}, {10, 9}, {7, 8}, {5, 11}};
  for (int port = 1; port <= 6; port++) {
    uint8_t a = 99, b = 99;
    CHECK(SuperBitPins::portPins((SuperBitPort)port, a, b));
    CHECK_EQ(a, expected[port - 1][0]);
    CHECK_EQ(b, expected[port - 1][1]);
  }
  uint8_t a, b;
  CHECK(!SuperBitPins::portPins((SuperBitPort)0, a, b));
  CHECK(!SuperBitPins::portPins((SuperBitPort)7, a, b));
}

TEST(pins_capability_errors) {
  int g1, g2;
  using Need = SuperBitPinNeed;
  SuperBitPins mp = SuperBitPins::mPython();
  // Ultrasonic needs trigger = output, echo = input: port 1 (P4 = GPIO39, input only) cannot.
  CHECK(mp.resolvePort(PORT_P4P6, Need::Output, Need::Input, g1, g2) == SuperBitError::PinNotOutput);
  CHECK_EQ(g1, -1);
  CHECK(mp.resolvePort(PORT_P1P2, Need::Output, Need::Input, g1, g2) == SuperBitError::Ok);
  CHECK_EQ(g1, 32);
  CHECK_EQ(g2, 35);
  // Input only needs a mapped pin: GPIO39 is fine for a digital sensor.
  CHECK(mp.resolvePort(PORT_P4P6, Need::Input, Need::None, g1, g2) == SuperBitError::Ok);
  CHECK_EQ(g1, 39);
  CHECK_EQ(g2, -1);
  // Invalid ports.
  CHECK(mp.resolvePort((SuperBitPort)0, Need::Input, Need::None, g1, g2) == SuperBitError::InvalidPort);
  CHECK(mp.resolvePort((SuperBitPort)7, Need::Input, Need::None, g1, g2) == SuperBitError::InvalidPort);
  // mPython has no P12.
  CHECK(mp.resolvePin(12, Need::Output, g1) == SuperBitError::PinUnavailable);
  // BPI-BIT: port 6 trigger = P5 = GPIO35 (input only).
  SuperBitPins bpi = SuperBitPins::bpiBit();
  CHECK(bpi.resolvePort(PORT_P5P11, Need::Output, Need::Input, g1, g2) == SuperBitError::PinNotOutput);
  CHECK(bpi.resolvePin(12, Need::Output, g1) == SuperBitError::Ok);
  CHECK_EQ(g1, 2);
  // Analog: GPIO16 (mPython P6) has no ADC, GPIO36 has.
  CHECK(mp.resolvePin(6, Need::Analog, g1) == SuperBitError::PinNotAnalog);
  CHECK(mp.resolvePin(10, Need::Analog, g1) == SuperBitError::Ok);
  CHECK_EQ(g1, 36);
  // A GPIO number that does not exist on the chip.
  SuperBitPins odd;
  odd.set(0, 100);
  CHECK(odd.resolvePin(0, Need::Input, g1) == SuperBitError::PinUnavailable);
}

TEST(pins_begin_with_wire_from_pin_table) {
  SuperBit sb;
  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();
  cfg.beginWire = true;
  CHECK(sb.begin(cfg) == SuperBitError::Ok);
  CHECK_EQ(Wire.beginCalls, 1);
  CHECK_EQ(Wire.lastSda, 23);
  CHECK_EQ(Wire.lastScl, 22);
  CHECK(sb.pins().gpio(0) == 33);
}

TEST(pins_begin_wire_needs_i2c_pins) {
  SuperBit sb;
  SuperBitConfig cfg;  // empty table
  cfg.beginWire = true;
  CHECK(sb.begin(cfg) == SuperBitError::PinUnavailable);
  CHECK_EQ(Wire.beginCalls, 0);
  CHECK_EQ(Wire.log.size(), 0);
}

TEST(pins_set_pins_survives_legacy_begin) {
  SuperBit sb;
  sb.setPins(SuperBitPins::bpiBit());
  CHECK(sb.begin(50) == SuperBitError::Ok);
  CHECK_EQ(sb.pins().gpio(12), 2);
}
