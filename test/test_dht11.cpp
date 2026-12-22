/*
 * test_dht11.cpp - DHT11 frame decoding, bit classification and a scripted waveform.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "SuperBitDht11.h"
#include "Wire.h"
#include "test_main.h"

TEST(dht11_decode_good_frame) {
  const uint8_t raw[5] = {45, 0, 23, 0, 68};  // 45 % humidity, 23 C, checksum 45 + 23
  Dht11Reading r;
  CHECK(dht11Decode(raw, r) == SuperBitError::Ok);
  CHECK_EQ(r.humidity, 45);
  CHECK_EQ(r.temperatureC, 23);
  CHECK_EQ(r.temperatureF(), 73);  // round(23 * 1.8 + 32) = round(73.4)
}

TEST(dht11_decode_checksum_error) {
  const uint8_t raw[5] = {45, 0, 23, 0, 69};
  Dht11Reading r;
  CHECK(dht11Decode(raw, r) == SuperBitError::Checksum);
}

TEST(dht11_fahrenheit_rounding) {
  Dht11Reading r;
  r.temperatureC = 0;
  CHECK_EQ(r.temperatureF(), 32);
  r.temperatureC = 25;  // 77.0
  CHECK_EQ(r.temperatureF(), 77);
  r.temperatureC = 28;  // 82.4 -> 82
  CHECK_EQ(r.temperatureF(), 82);
  r.temperatureC = 29;  // 84.2 -> 84
  CHECK_EQ(r.temperatureF(), 84);
  r.temperatureC = 31;  // 87.8 -> 88
  CHECK_EQ(r.temperatureF(), 88);
  r.temperatureC = 50;  // 122
  CHECK_EQ(r.temperatureF(), 122);
}

TEST(dht11_bits_from_high_times) {
  uint16_t high[40];
  uint8_t raw[5];
  for (int i = 0; i < 40; i++) high[i] = 27;  // all zero bits
  dht11BitsFromHighTimes(high, raw);
  for (int i = 0; i < 5; i++) CHECK_EQ(raw[i], 0);
  for (int i = 0; i < 40; i++) high[i] = 70;  // all one bits
  dht11BitsFromHighTimes(high, raw);
  for (int i = 0; i < 5; i++) CHECK_EQ(raw[i], 255);
  for (int i = 0; i < 40; i++) high[i] = 27;
  high[0] = 70;   // MSB of byte 0
  high[15] = 70;  // LSB of byte 1
  high[16] = 41;  // just above the threshold: a one
  high[17] = 40;  // exactly the threshold: a zero
  dht11BitsFromHighTimes(high, raw);
  CHECK_EQ(raw[0], 0x80);
  CHECK_EQ(raw[1], 0x01);
  CHECK_EQ(raw[2], 0x80);
}

/**
 * Scripted sensor: after the host releases the line it answers like a real DHT11
 * (30 us delay, 80 us low, 80 us high, then per bit 50 us low + 27/70 us high, 50 us low, release).
 */
struct FakeSensor {
  /** Sensor that will answer with the five frame bytes. */
  FakeSensor(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4) : frame{b0, b1, b2, b3, b4} {}

  uint8_t frame[5];
  uint32_t releaseUs = 0;
  bool released = false;
  bool dead = false;  // true: nobody answers, the line stays high

  int level(uint32_t nowUs) {
    if (dead) return HIGH;
    if (!released) {  // the first read after the release defines t0
      released = true;
      releaseUs = nowUs;
    }
    uint32_t t = nowUs - releaseUs;
    if (t < 30) return HIGH;
    t -= 30;
    if (t < 80) return LOW;
    t -= 80;
    if (t < 80) return HIGH;
    t -= 80;
    for (int bit = 0; bit < 40; bit++) {
      bool one = frame[bit / 8] & (0x80 >> (bit % 8));
      if (t < 50) return LOW;
      t -= 50;
      uint32_t high = one ? 70 : 27;
      if (t < high) return HIGH;
      t -= high;
    }
    return t < 50 ? LOW : HIGH;  // end of frame: 50 us low, then the line is released
  }
};

TEST(dht11_scripted_waveform_reads_23c_45pct) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());
  sb.begin(50);
  FakeSensor sensor(45, 0, 23, 0, 68);
  fake::readHook = [&sensor](uint8_t) { return sensor.level(fake::nowUs); };
  Dht11Reading r;
  CHECK(sb.readDht11(PORT_P1P2, r) == SuperBitError::Ok);  // GPIO32
  CHECK_EQ(r.humidity, 45);
  CHECK_EQ(r.temperatureC, 23);
  CHECK_EQ(r.temperatureF(), 73);
  // Start signal: output, low for 20 ms, then released with the pull-up.
  CHECK_EQ(fake::pinModes[32], INPUT_PULLUP);
  CHECK_EQ(fake::countWrites(32, LOW), 1);
}

TEST(dht11_checksum_error_through_the_facade) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());
  sb.begin(50);
  FakeSensor sensor(45, 0, 23, 0, 99);
  fake::readHook = [&sensor](uint8_t) { return sensor.level(fake::nowUs); };
  Dht11Reading r;
  CHECK(sb.readDht11(PORT_P1P2, r) == SuperBitError::Checksum);
  CHECK(sb.lastError() == SuperBitError::Checksum);
}

TEST(dht11_no_sensor_times_out_and_does_not_hang) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());
  sb.begin(50);
  FakeSensor sensor(0, 0, 0, 0, 0);
  sensor.dead = true;
  fake::readHook = [&sensor](uint8_t) { return sensor.level(fake::nowUs); };
  Dht11Reading r;
  CHECK(sb.readDht11(PORT_P1P2, r) == SuperBitError::Timeout);
  CHECK(sb.lastError() == SuperBitError::Timeout);
  CHECK_EQ(r.humidity, 0);
}

TEST(dht11_pin_errors) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());
  sb.begin(50);
  Dht11Reading r;
  CHECK(sb.readDht11(PORT_P4P6, r) == SuperBitError::PinNotOutput);  // GPIO39 cannot drive the start pulse
  CHECK(sb.readDht11((SuperBitPort)0, r) == SuperBitError::InvalidPort);
  CHECK_EQ(fake::pinLog.size(), 0);
}
