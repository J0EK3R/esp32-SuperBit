/*
 * SuperBit_DCMotors - drives the four DC motor outputs M1..M4 of the Super:bit.
 *
 * Wiring: ESP32 board with the Super:bit (I2C SDA 23, SCL 22 = mPython board).
 * Adapt SDA_PIN / SCL_PIN to your board. The PCA9685 runs at 50 Hz by default.
 * Not validated on hardware yet, see docs/testing.md.
 */
#include <Wire.h>

#include "SuperBit.h"

#define SDA_PIN 23
#define SCL_PIN 22

SuperBit sb;  // the board object; the class is called SuperBit, the variable sb

void setup() {
  Serial.begin(115200);

  // The I2C bus is started by the sketch; SuperBit::begin() only uses it.
  Wire.begin(SDA_PIN, SCL_PIN);

  SuperBitError e = sb.begin(50);
  if (e != SuperBitError::Ok) {
    Serial.printf("Super:bit not found: %s\n", superBitErrorName(e));
  }
}

/** Sets the same speed (-1.0 .. 1.0) on all four motors. */
void allMotors(float speed) {
  for (uint8_t m = M1; m <= M4; m++) {
    sb.getMotor(m)->setSpeed(speed);
  }
}

void loop() {
  Serial.println("Forward");
  allMotors(1);
  delay(4000);

  Serial.println("Backward");
  allMotors(-1);
  delay(4000);

  Serial.println("Stop");
  allMotors(0);
  delay(4000);
}
