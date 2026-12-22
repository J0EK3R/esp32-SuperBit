/*
 * SuperBit_Servos - the four servo types of the Super:bit on outputs S1..S8.
 *
 * S1: positional 180 degree servo      S2: positional 270 degree servo
 * S3: continuous rotation servo        S4: continuous rotation servo with centre 110
 * Servos need the PWM frequency 50 Hz, which is the default of begin().
 * Board: mPython preset (use SuperBitPins::bpiBit() for the BPI-BIT).
 * Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();  // micro:bit pin names -> GPIO of the board
  cfg.beginWire = true;                // start I2C on the SDA/SCL of the preset
  SuperBitError e = sb.begin(cfg);
  Serial.printf("begin: %s\n", superBitErrorName(e));
}

void loop() {
  sb.getServo(S1)->angle180(0);
  sb.getServo(S2)->angle270(0);
  sb.getServo(S3)->spin360(SERVO_FORWARD, 30);          // speed 0..90
  sb.getServo(S4)->spin360Rotatable(SERVO_FORWARD, 30);
  delay(2000);

  sb.getServo(S1)->angle180(180);
  sb.getServo(S2)->angle270(270);
  sb.getServo(S3)->spin360(SERVO_REVERSE, 30);
  sb.getServo(S4)->spin360Rotatable(SERVO_REVERSE, 30);
  delay(2000);

  sb.getServo(S3)->spin360(SERVO_STOP, 0);
  sb.getServo(S4)->spin360Rotatable(SERVO_STOP, 0);
  sb.getServo(S1)->off();  // no pulses: the servo is free
  sb.getServo(S2)->off();
  delay(2000);
}
