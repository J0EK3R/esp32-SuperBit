/*
 * SuperBit_PwmOutputs - vibration motor module and RGB module (both PWM outputs).
 *
 * The RGB module uses the micro:bit pins P13 (red), P14 (green) and P12 (blue). The mPython board
 * has NO P12, so this example uses the BPI-BIT preset. On an mPython board wire a free GPIO to
 * P12 yourself: SuperBitPins::mPython().set(12, <gpio>).
 * P12 is shared with the RGB LEDs of the board (sb.rgb()); only one of them can own it.
 * Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::bpiBit();  // has P12; mPython() would answer PinUnavailable below
  cfg.beginWire = true;
  sb.begin(cfg);
}

void loop() {
  // Vibration motor on sensor port P1P2, speed 0..1023.
  sb.vibrationMotor(PORT_P1P2, 600);

  // RGB module: free mixing 0..255 per channel ...
  sb.rgbModule(255, 80, 0);
  delay(1000);

  // ... or one of the eight basic colours.
  const SuperBitColor colors[] = {COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_WHITE,
                                  COLOR_CYAN, COLOR_PINKISH, COLOR_YELLOW, COLOR_OFF};
  for (SuperBitColor color : colors) {
    SuperBitError e = sb.rgbModuleColor(color);
    if (e != SuperBitError::Ok) Serial.printf("RGB module: %s\n", superBitErrorName(e));
    delay(500);
  }

  sb.vibrationMotor(PORT_P1P2, 0);
  delay(1000);
}
