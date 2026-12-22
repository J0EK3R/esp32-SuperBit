#ifndef _SuperBit_h_
#define _SuperBit_h_

#include "Pca9685.h"
#include <Wire.h>

#define M1 1
#define M2 2
#define M3 3
#define M4 4

class SuperBit;

class SuperBit_DCMotor {
public:
  SuperBit_DCMotor(void);

  friend class SuperBit;
  
  void setSpeed(float);

private:
  uint8_t motornum;
  uint8_t IN1pin;
  uint8_t IN2pin;
  SuperBit *pSuperBit;
};

class SuperBit {
public:
  SuperBit(uint8_t addr = 0x40);

  SuperBitError begin(uint16_t freq = 50, TwoWire *theWire = NULL);

  SuperBit_DCMotor *getMotor(uint8_t n);

  friend class SuperBit_DCMotor;

private:
  TwoWire *_i2c;
  Pca9685 _pwm;
  uint8_t _addr;
  uint16_t _freq;

  SuperBit_DCMotor dcmotors[4];

  void setPin(uint8_t pin, boolean val);
  void setPWM(uint8_t pin, uint16_t val);
  void setPWM(uint8_t num, uint16_t on, uint16_t off);
};

#endif
