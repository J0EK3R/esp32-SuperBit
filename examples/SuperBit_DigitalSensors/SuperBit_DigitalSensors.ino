/*
 * SuperBit_DigitalSensors - IR obstacle, PIR, collision, button and vibration modules.
 *
 * Each module sits on one sensor port (here P1P2, P0P3, P10P9, P7P8, P5P11) and uses the first
 * pin of the port. The vibration sensor reports through an interrupt callback.
 * Board: mPython preset. GPIO34..39 have no pull resistor: modules on ports 1 and 4 need an
 * external one (see docs/hardware.md). Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;
volatile uint32_t vibrationCount = 0;

/** Interrupt handler: runs in interrupt context, so keep it tiny and mark it IRAM_ATTR. */
void IRAM_ATTR onVibration() { vibrationCount = vibrationCount + 1; }

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();
  cfg.beginWire = true;
  sb.begin(cfg);

  sb.onVibration(PORT_P5P11, onVibration);
}

void loop() {
  Serial.printf("IR obstacle: %d  PIR motion: %d  collision: %d  button: %d  vibrations: %lu\n",
                sb.irObstacle(PORT_P1P2), sb.pirMotion(PORT_P0P3), sb.collisionHit(PORT_P10P9),
                sb.buttonPressed(PORT_P7P8), (unsigned long)vibrationCount);
  delay(500);
}
