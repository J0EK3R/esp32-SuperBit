/*
 * SuperBit_Stepper - two 28BYJ-48 stepper motors on the outputs B1 and B2.
 *
 * Shows the blocking calls (rotate, rotateTurns, stepperDual) and the non-blocking call
 * start() + update(): while a stepper turns, loop() keeps running, but update() has to be
 * called often so the stepper is stopped on time.
 * One revolution takes about 10.24 s. The steppers share their PCA9685 channels with the DC
 * motors (B1 = M1 + M2, B2 = M3 + M4): do not use both at once.
 * Board: mPython preset. Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();
  cfg.beginWire = true;
  SuperBitError e = sb.begin(cfg);  // 50 Hz is required by the steppers
  Serial.printf("begin: %s\n", superBitErrorName(e));

  // Blocking: returns when the move is done.
  sb.getStepper(STEPPER_B1)->rotate(TURN_1_4);       // a quarter turn forward
  sb.getStepper(STEPPER_B1)->rotateTurns(-0.5f);     // half a turn back
  sb.stepperDual(360, -360);                         // both steppers, one turn in opposite directions

  // Non-blocking: start the move and do something else meanwhile.
  sb.getStepper(STEPPER_B2)->start(720);             // two turns
}

void loop() {
  sb.update();  // stops finished moves; call it as often as you can

  static uint32_t lastPrint = 0;
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    Serial.printf("B2 %s\n", sb.getStepper(STEPPER_B2)->busy() ? "turning" : "idle");
  }
}
