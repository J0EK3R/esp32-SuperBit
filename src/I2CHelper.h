#ifndef _I2CHelper_H
#define _I2CHelper_H

#if ARDUINO >= 100
#include "Arduino.h"
#else
#include "WProgram.h"
#endif

#define PCA9685_ADDR 0x40
#define PCA9685_SUBADR1 0x2
#define PCA9685_SUBADR2 0x3
#define PCA9685_SUBADR3 0x4

#define PCA9685_MODE1 0x0
#define PCA9685_MODE2 0x1

#define PRESCALE 0xFE

#define LED0_ON_L 0x6
#define LED0_ON_H 0x7
#define LED0_OFF_L 0x8
#define LED0_OFF_H 0x9

#define ALL_LED_ON_L 0xFA
#define ALL_LED_ON_H 0xFB
#define ALL_LED_OFF_L 0xFC
#define ALL_LED_OFF_H 0xFD

#define STP_CHA_L 2047
#define STP_CHA_H 4095

#define STP_CHB_L 1
#define STP_CHB_H 2047

#define STP_CHC_L 1023
#define STP_CHC_H 3071

#define STP_CHD_L 3071
#define STP_CHD_H 1023

class I2CHelper {
public:
  I2CHelper(uint8_t addr = PCA9685_ADDR);
  void begin(void);
  void reset(void);
  void setPWMFreq(float freq);
  void setPWM(uint8_t num, uint16_t on, uint16_t off);

private:
  uint8_t _i2caddr;

  uint8_t read8(uint8_t addr);
  void write8(uint8_t addr, uint8_t d);
  void resetI2C(void);
};

#endif
