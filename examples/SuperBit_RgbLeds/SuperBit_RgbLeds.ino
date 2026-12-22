/*
 * SuperBit_RgbLeds - the four WS2812 RGB LEDs of the Super:bit (micro:bit pin P12).
 *
 * The LEDs are driven by the ESP32 RMT peripheral. P12 must be wired to an output capable GPIO:
 * the BPI-BIT preset has it (GPIO2), the mPython board does NOT (show() would answer
 * PinUnavailable; wire a GPIO yourself with SuperBitPins::mPython().set(12, <gpio>)).
 * Four LEDs at full white draw about 240 mA: lower setBrightness() for a weak supply.
 * Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::bpiBit();
  cfg.beginWire = true;
  sb.begin(cfg);

  sb.rgb().setBrightness(64);  // brightness 0..255, applied when show() sends the colours
}

void loop() {
  // Set single LEDs (index 0..3) and send them.
  sb.rgb().setPixel(0, 255, 0, 0);
  sb.rgb().setPixel(1, 0x00FF00);
  sb.rgb().setPixel(2, 0, 0, 255);
  sb.rgb().setPixel(3, 255, 255, 255);
  sb.rgb().show();
  delay(1000);

  // Move the colours around.
  for (int i = 0; i < 8; i++) {
    sb.rgb().rotate(1);
    sb.rgb().show();
    delay(250);
  }

  // Rainbow over the four LEDs, then off.
  sb.rgb().rainbow();
  sb.rgb().show();
  delay(1500);
  sb.rgb().clear();
  sb.rgb().show();
  delay(1000);
}
