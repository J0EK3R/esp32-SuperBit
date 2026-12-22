/*
 * SuperBit_BuzzerMelodies - the passive buzzer of the Super:bit (jumper on micro:bit pin P0).
 *
 * Melodies are non-blocking: playMelody() returns at once and update() (called in loop())
 * plays the notes, so the sketch can do other work meanwhile. playMelodyBlocking() waits.
 * The tunes are the library's own transcriptions / jingles, see docs/melodies.md.
 * Board: mPython preset (buzzer on P0 = GPIO33). Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();
  cfg.beginWire = true;  // the buzzer itself does not need I2C, the motors would
  sb.begin(cfg);

  sb.buzzerOn(440);  // a plain 440 Hz tone for one second
  delay(1000);
  sb.buzzerOff();

  sb.playMelodyBlocking(MELODY_POWER_UP);  // waits until finished
  sb.playMelody(MELODY_ODE);               // returns immediately
}

void loop() {
  sb.update();  // advances the melody

  static bool announced = false;
  if (!announced && !sb.isPlayingMelody()) {
    announced = true;
    Serial.println("melody finished");
  }
}
