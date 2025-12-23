#ifndef _SuperBit_h_
#define _SuperBit_h_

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
  
  void run(uint8_t);
  void setSpeed(uint8_t);

private:
  uint8_t IN1pin, IN2pin;
  SuperBit *pSuperBit;
  int DcSpeed;
  uint8_t motornum;
};

class SuperBit {
public:
  SuperBit(uint8_t addr = 0x40);

  void begin(uint16_t freq = 1600, TwoWire *theWire = NULL);

  SuperBit_DCMotor *getMotor(uint8_t n);

  friend class Emakefun_DCMotor;
  
  void setPWM(uint8_t pin, uint16_t val);
  void setPin(uint8_t pin, boolean val);

private:
  TwoWire *_i2c;
  uint8_t _addr;
  uint16_t _freq;

  SuperBit_DCMotor dcmotors[4];
};

#endif
