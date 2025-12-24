
#include "Arduino.h"
#include "SuperBit.h"
#include "I2CHelper.h"
#include <Wire.h>

SuperBit::SuperBit(uint8_t addr) {
  _addr = addr;
  _pwm = I2CHelper(_addr);
}

void SuperBit::begin(uint16_t freq, TwoWire *wire) {
  if (!wire) {
#if defined(ARDUINO_SAM_DUE)
    _i2c = &Wire1;
#else
    _i2c = &Wire;
#endif
  } else {
    _i2c = wire;
  }

  _freq = freq;

  _i2c->begin();

  _pwm.begin();
  _pwm.setPWMFreq(_freq);

  for (uint8_t i = 0; i < 16; i++) {
    _pwm.setPWM(i, 0, 0);
  }
}

void SuperBit::setPWM(uint8_t pin, uint16_t value) {
  if (value > 4095) {
    _pwm.setPWM(pin, 4096, 0);
  } else
    _pwm.setPWM(pin, 0, value);
}
void SuperBit::setPWM(uint8_t num, uint16_t on, uint16_t off) {
    _pwm.setPWM(num, on, off);
}

void SuperBit::setPin(uint8_t pin, boolean value) {
  if (value == LOW) {
    _pwm.setPWM(pin, 0, 0);
  }
  else {
    _pwm.setPWM(pin, 4096, 0);
  }
}

SuperBit_DCMotor *SuperBit::getMotor(uint8_t num) {
  if (num < 1) {
    return NULL;
  }

  if (num > 4) {
    return NULL;
  }

  num--;
  if (dcmotors[num].motornum == 0) {
    uint8_t in1;
    uint8_t in2;

    // map motornum to pins
    if (num == 0) {         // M1 - 8, 9
      in2 = 9; 
      in1 = 8;    
    } else if (num == 1) {  // M2 - 10, 11
      in2 = 11; 
      in1 = 10;    
    } else if (num == 2) {  // M3 - 12, 13
      in2 = 13; 
      in1 = 12;     
    } else if (num == 3) {  // M4 - 14, 15
      in2 = 15; 
      in1 = 14;
    } 

    dcmotors[num].motornum = num;
    dcmotors[num].pSuperBit = this;
    dcmotors[num].IN1pin = in1;
    dcmotors[num].IN2pin = in2;
  }
  return &dcmotors[num];
}

SuperBit_DCMotor::SuperBit_DCMotor(void) {
  pSuperBit = NULL;
  motornum = 0;
  IN1pin = IN2pin = 0;
}

void SuperBit_DCMotor::setSpeed(float speed) {
  speed = speed * 4096; // map normalized value 1.0 to 4096

  if (speed >= 4096) {
    speed = 4095;
  }
  if (speed <= -4096) {
    speed = -4095;
  }

  if (IN1pin > 10)
  {
    if (speed >= 0) {
      pSuperBit->setPWM(IN1pin, 0, (int)speed);
      pSuperBit->setPWM(IN2pin, 0, 0);
    } else {
      pSuperBit->setPWM(IN1pin, 0, 0);
      pSuperBit->setPWM(IN2pin, 0, (int)-speed);
    }
  }
  else { 
    if (speed >= 0) {
      pSuperBit->setPWM(IN2pin, 0, (int)speed);
      pSuperBit->setPWM(IN1pin, 0, 0);
    } else {
      pSuperBit->setPWM(IN2pin, 0, 0);
      pSuperBit->setPWM(IN1pin, 0, (int)-speed);
    }
  }
}
