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
  DCMotor_1->setSpeed(200);
  DCMotor_1->run(FORWARD);
  DCMotor_2->setSpeed(200);
  DCMotor_2->run(FORWARD);
  DCMotor_3->setSpeed(200);
  DCMotor_3->run(FORWARD);
  DCMotor_4->setSpeed(200);
  DCMotor_4->run(FORWARD);
  delay(4000);

  Serial.println("Backward");
  DCMotor_1->setSpeed(100);
  DCMotor_1->run(BACKWARD);
  DCMotor_2->setSpeed(100);
  DCMotor_2->run(BACKWARD);
  DCMotor_3->setSpeed(100);
  DCMotor_3->run(BACKWARD);
  DCMotor_4->setSpeed(100);
  DCMotor_4->run(BACKWARD);
  delay(4000);

  Serial.println("Stop");
  DCMotor_1->run(BRAKE);
  DCMotor_2->run(BRAKE);
  DCMotor_3->run(BRAKE);
  DCMotor_4->run(BRAKE);
  delay(4000);
}
