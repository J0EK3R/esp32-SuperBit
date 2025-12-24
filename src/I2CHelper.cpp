#include "I2CHelper.h"
#include <Wire.h>
#if defined(ARDUINO_SAM_DUE)
#define WIRE Wire1
#else
#define WIRE Wire
#endif

I2CHelper::I2CHelper(uint8_t addr) {
  _i2caddr = addr;
}

void I2CHelper::begin(void) {
  WIRE.begin();
  resetI2C();
  reset();
}

void I2CHelper::reset(void) {
  write8(PCA9685_MODE1, 0x0); 
}

void I2CHelper::resetI2C(void) { 
  WIRE.beginTransmission(_i2caddr);
#if ARDUINO >= 100
  Wire.write(0x06);  // SWRST
#else
  Wire.send(0x06);  // SWRST
#endif
  WIRE.endTransmission();
}

void I2CHelper::setPWMFreq(float freq) {
  float prescaleval = 25000000;
  prescaleval /= 4096;
  prescaleval /= freq;
  prescaleval -= 1;

  uint8_t prescale = floor(prescaleval + 0.5);

  uint8_t oldmode = read8(PCA9685_MODE1);
  uint8_t newmode = (oldmode & 0x7F) | 0x10; // sleep
  write8(PCA9685_MODE1, newmode);            // go to sleep
  write8(PRESCALE, prescale);        // set the prescaler
  write8(PCA9685_MODE1, oldmode);
  delay(5);
  write8(PCA9685_MODE1, oldmode | 0xa1);
}

void I2CHelper::setPWM(uint8_t num, uint16_t on, uint16_t off) {

  WIRE.beginTransmission(_i2caddr);
#if ARDUINO >= 100
  WIRE.write(LED0_ON_L + 4 * num);
  WIRE.write(on);
  WIRE.write(on >> 8);
  WIRE.write(off);
  WIRE.write(off >> 8);
#else
  WIRE.send(LED0_ON_L + 4 * num);
  WIRE.send((uint8_t)on);
  WIRE.send((uint8_t)(on >> 8));
  WIRE.send((uint8_t)off);
  WIRE.send((uint8_t)(off >> 8));
#endif
  WIRE.endTransmission();
}

uint8_t I2CHelper::read8(uint8_t addr) {
  WIRE.beginTransmission(_i2caddr);
#if ARDUINO >= 100
  WIRE.write(addr);
#else
  WIRE.send(addr);
#endif
  WIRE.endTransmission();

  WIRE.requestFrom((uint8_t)_i2caddr, (uint8_t)1);
#if ARDUINO >= 100
  return WIRE.read();
#else
  return WIRE.receive();
#endif
}

void I2CHelper::write8(uint8_t addr, uint8_t d) {
  WIRE.beginTransmission(_i2caddr);
#if ARDUINO >= 100
  WIRE.write(addr);
  WIRE.write(d);
#else
  WIRE.send(addr);
  WIRE.send(d);
#endif
  WIRE.endTransmission();
}
