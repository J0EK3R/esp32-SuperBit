/*
 * test_pca9685.cpp - register level behaviour of the PCA9685 driver.
 */
#include "Arduino.h"
#include "Pca9685.h"
#include "Wire.h"
#include "test_main.h"

/** Returns the bytes of transaction `i` as a vector for easy comparison. */
static std::vector<uint8_t> bytesOf(const TwoWire& bus, size_t i) { return bus.log[i].bytes; }

TEST(pca_prescale_values) {
  CHECK_EQ(Pca9685::prescaleFor(50), 121);
  CHECK_EQ(Pca9685::prescaleFor(1600), 3);
  CHECK_EQ(Pca9685::prescaleFor(24), 253);
  CHECK_EQ(Pca9685::prescaleFor(23), 0);    // would need 264: rejected
  CHECK_EQ(Pca9685::prescaleFor(2000), 0);  // would need 2: rejected
  CHECK_EQ(Pca9685::prescaleFor(0), 0);
}

TEST(pca_begin_50hz_register_sequence) {
  Pca9685 pca;
  pca.attach(&Wire);
  CHECK(pca.begin(50) == SuperBitError::Ok);
  // Transaction list: SWRST, sleep, prescale, wake, restart, all-off.
  CHECK_EQ(Wire.log.size(), 6);
  CHECK_EQ(Wire.log[0].address, 0x00);  // SWRST goes to the general call address ...
  CHECK(bytesOf(Wire, 0) == std::vector<uint8_t>({0x06}));  // ... with data 0x06
  CHECK(bytesOf(Wire, 1) == std::vector<uint8_t>({0x00, 0x10}));  // MODE1 = sleep
  CHECK(bytesOf(Wire, 2) == std::vector<uint8_t>({0xFE, 121}));   // PRESCALE
  CHECK(bytesOf(Wire, 3) == std::vector<uint8_t>({0x00, 0x00}));  // MODE1 = awake
  CHECK(bytesOf(Wire, 4) == std::vector<uint8_t>({0x00, 0xA1}));  // RESTART|AI|ALLCALL
  CHECK(bytesOf(Wire, 5) == std::vector<uint8_t>({0xFA, 0, 0, 0, 0x10}));  // ALL_LED full off
  CHECK_EQ(Wire.log[1].address, 0x40);
  CHECK_EQ(pca.frequency(), 50);
  CHECK_EQ(Wire.regs[0xFE], 121);
}

TEST(pca_begin_without_general_call_reset) {
  Pca9685 pca;
  pca.attach(&Wire);
  CHECK(pca.begin(1600, false) == SuperBitError::Ok);
  CHECK_EQ(Wire.log.size(), 5);  // no SWRST
  CHECK_EQ(Wire.regs[0xFE], 3);
}

TEST(pca_begin_24hz_ok_23hz_rejected) {
  Pca9685 pca;
  pca.attach(&Wire);
  CHECK(pca.begin(24) == SuperBitError::Ok);
  CHECK_EQ(Wire.regs[0xFE], 253);
  Wire.log.clear();
  CHECK(pca.setFrequency(23) == SuperBitError::InvalidArgument);
  CHECK(pca.setFrequency(2000) == SuperBitError::InvalidArgument);
  CHECK_EQ(Wire.log.size(), 0);  // nothing written for a rejected frequency
}

TEST(pca_custom_address) {
  Pca9685 pca(0x41);
  Wire.deviceAddress = 0x41;
  pca.attach(&Wire);
  CHECK(pca.begin(50) == SuperBitError::Ok);
  CHECK_EQ(Wire.log[1].address, 0x41);
  CHECK_EQ(Wire.regs[0xFE], 121);
}

TEST(pca_uses_the_bus_it_was_given) {
  Pca9685 pca;
  pca.attach(&Wire1);
  CHECK(pca.begin(50) == SuperBitError::Ok);
  CHECK_EQ(Wire.log.size(), 0);     // the global bus stays untouched
  CHECK_EQ(Wire1.log.size(), 6);
  CHECK_EQ(Wire1.regs[0xFE], 121);
}

TEST(pca_nack_is_reported) {
  Pca9685 pca;
  pca.attach(&Wire);
  Wire.deviceAddress = 0x55;  // the chip is not where the library looks
  CHECK(pca.begin(50) == SuperBitError::I2cNack);
  CHECK_EQ(pca.lastStatus(), 2);
  Wire.clear();
  Wire.failWith(3);  // data NACK
  CHECK(pca.writeChannel(0, SuperBitPwm::fullOff()) == SuperBitError::I2cNack);
  CHECK_EQ(pca.lastStatus(), 3);
  Wire.failWith(4);  // "other error"
  CHECK(pca.writeChannel(0, SuperBitPwm::fullOff()) == SuperBitError::I2cBusError);
  CHECK_EQ(pca.lastStatus(), 4);
}

TEST(pca_unattached_driver_reports_not_initialized) {
  Pca9685 pca;
  CHECK(pca.begin(50) == SuperBitError::NotInitialized);
  CHECK(pca.writeChannel(0, SuperBitPwm::fullOn()) == SuperBitError::NotInitialized);
}

TEST(pca_duty_encoding) {
  Pca9685 pca;
  pca.attach(&Wire);
  CHECK(pca.writeChannel(3, SuperBitPwm::duty(0)) == SuperBitError::Ok);  // 0 -> full off bit
  CHECK(bytesOf(Wire, 0) == std::vector<uint8_t>({0x06 + 12, 0, 0, 0, 0x10}));
  CHECK(pca.writeChannel(3, SuperBitPwm::duty(4095)) == SuperBitError::Ok);
  CHECK(bytesOf(Wire, 1) == std::vector<uint8_t>({0x06 + 12, 0, 0, 0xFF, 0x0F}));
  CHECK(pca.writeChannel(3, SuperBitPwm::duty(9999)) == SuperBitError::Ok);  // clamped
  CHECK(bytesOf(Wire, 2) == std::vector<uint8_t>({0x06 + 12, 0, 0, 0xFF, 0x0F}));
  CHECK(pca.writeChannel(15, SuperBitPwm::fullOn()) == SuperBitError::Ok);  // full-on bit
  CHECK(bytesOf(Wire, 3) == std::vector<uint8_t>({0x06 + 60, 0, 0x10, 0, 0}));
}

TEST(pca_channel_group_is_one_transaction) {
  Pca9685 pca;
  pca.attach(&Wire);
  SuperBitPwm values[8];
  for (int i = 0; i < 8; i++) values[i] = SuperBitPwm::fullOff();
  CHECK(pca.writeChannels(8, values, 8) == SuperBitError::Ok);
  CHECK_EQ(Wire.log.size(), 1);
  CHECK_EQ(Wire.log[0].bytes.size(), 33);  // register + 8 channels * 4 bytes
  CHECK_EQ(Wire.log[0].bytes[0], 0x06 + 32);
  CHECK(pca.writeChannels(14, values, 3) == SuperBitError::InvalidArgument);  // past channel 15
  CHECK(pca.writeChannels(16, values, 1) == SuperBitError::InvalidArgument);
  CHECK(pca.writeChannels(0, values, 0) == SuperBitError::InvalidArgument);
}

TEST(error_names) {
  CHECK(std::strcmp(superBitErrorName(SuperBitError::Ok), "Ok") == 0);
  CHECK(std::strcmp(superBitErrorName(SuperBitError::Checksum), "Checksum") == 0);
  CHECK(std::strcmp(superBitErrorName((SuperBitError)200), "Unknown") == 0);
}
