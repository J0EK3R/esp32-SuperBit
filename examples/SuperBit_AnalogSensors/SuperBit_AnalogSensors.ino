/*
 * SuperBit_AnalogSensors - light, sound, potentiometer and the joystick (rocker) module.
 *
 * Analog modules work on ports 1..4 (P4P6, P1P2, P0P3, P10P9), the rocker needs P1P2 or P0P3
 * (x = first pin, y = second pin). Values are 0..1023 like on the micro:bit.
 * Board: mPython preset (all ADC1 pins there, safe while WiFi is on). On the BPI-BIT some of
 * these ports are on ADC2, which does not work while WiFi is active (docs/hardware.md).
 * Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

/** Readable name of a rocker position. */
const char* rockerName(SuperBitRocker r) {
  switch (r) {
    case ROCKER_UP: return "up";
    case ROCKER_DOWN: return "down";
    case ROCKER_LEFT: return "left";
    case ROCKER_RIGHT: return "right";
    default: return "centre";
  }
}

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();
  cfg.beginWire = true;
  sb.begin(cfg);
}

void loop() {
  Serial.printf("light %d  sound %d  potentiometer %d  rocker %s\n", sb.lightLevel(PORT_P4P6),
                sb.soundLevel(PORT_P10P9), sb.potentiometer(PORT_P1P2), rockerName(sb.rocker(PORT_P0P3)));
  delay(500);
}
