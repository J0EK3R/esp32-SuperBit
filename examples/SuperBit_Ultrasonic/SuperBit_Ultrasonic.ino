/*
 * SuperBit_Ultrasonic - distance in cm from an ultrasonic module on sensor port P1P2.
 *
 * Trigger = first pin of the port (output), echo = second pin (input).
 * WARNING: many HC-SR04 style modules answer with a 5 V echo signal. ESP32 GPIO are NOT 5 V
 * tolerant: check the module and the sensor supply of your board, use a level shifter or
 * a voltage divider. See docs/hardware.md.
 * Board: mPython preset (ports 1 and 4 cannot drive the trigger there, see the feature matrix).
 * Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();
  cfg.beginWire = true;
  sb.begin(cfg);
}

void loop() {
  int32_t cm = sb.ultrasonicCm(PORT_P1P2);
  if (cm < 0) {
    Serial.printf("no distance: %s\n", superBitErrorName(sb.lastError()));
    sb.clearError();
  } else {
    Serial.printf("distance: %ld cm\n", (long)cm);
  }
  delay(500);
}
