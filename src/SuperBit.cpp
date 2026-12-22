
#include "Arduino.h"
#include "SuperBit.h"
#include <Wire.h>

SuperBit::SuperBit(uint8_t addr) {
  _addr = addr;
  _pwm.setAddress(_addr);
}

SuperBitError SuperBit::begin(uint16_t freq, TwoWire *wire) {
  _i2c = wire ? wire : &Wire;
  _freq = freq;
  _pwm.attach(_i2c);
  return _pwm.begin(_freq);
}

void SuperBit::setPWM(uint8_t pin, uint16_t value) {
  if (value > 4095) {
    _pwm.writeChannel(pin, SuperBitPwm::fullOn());
  } else
    _pwm.writeChannel(pin, SuperBitPwm{0, value});
}
void SuperBit::setPWM(uint8_t num, uint16_t on, uint16_t off) {
    _pwm.writeChannel(num, SuperBitPwm{on, off});
}

void SuperBit::setPin(uint8_t pin, boolean value) {
  if (value == LOW) {
    _pwm.writeChannel(pin, SuperBitPwm::fullOff());
  }
  else {
    _pwm.writeChannel(pin, SuperBitPwm::fullOn());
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
