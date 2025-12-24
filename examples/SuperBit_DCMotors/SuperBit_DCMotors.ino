#include <Wire.h>
#include "SuperBit.h"

#define SDA_PIN 23
#define SCL_PIN 22

SuperBit SuperBit;
SuperBit_DCMotor *DCMotor_1 = SuperBit.getMotor(M1);
SuperBit_DCMotor *DCMotor_2 = SuperBit.getMotor(M2);
SuperBit_DCMotor *DCMotor_3 = SuperBit.getMotor(M3);
SuperBit_DCMotor *DCMotor_4 = SuperBit.getMotor(M4);

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  SuperBit.begin(50);
}

void loop() {
  Serial.println("Forward");
  DCMotor_1->setSpeed(1);
  DCMotor_2->setSpeed(1);
  DCMotor_3->setSpeed(1);
  DCMotor_4->setSpeed(1);
  delay(4000);

  Serial.println("Backward");
  DCMotor_1->setSpeed(-1);
  DCMotor_2->setSpeed(-1);
  DCMotor_3->setSpeed(-1);
  DCMotor_4->setSpeed(-1);
  delay(4000);

  Serial.println("Stop");
  DCMotor_1->setSpeed(0);
  DCMotor_2->setSpeed(0);
  DCMotor_3->setSpeed(0);
  DCMotor_4->setSpeed(0);
  delay(4000);
}
