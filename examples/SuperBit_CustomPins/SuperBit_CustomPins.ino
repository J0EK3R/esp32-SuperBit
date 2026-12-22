/*
 * SuperBit_CustomPins - wires the micro:bit pin names of the Super:bit to ANY ESP32 board.
 *
 * A micro:bit shaped ESP32 board (mPython, BPI-BIT) has a ready made table:
 *   SuperBitPins::mPython()  /  SuperBitPins::bpiBit()
 * With a normal ESP32 dev board you connect the Super:bit by hand and tell the library which
 * GPIO is behind which micro:bit pin. Only the pins a feature really needs have to be set;
 * a feature with a missing pin returns SuperBitError::PinUnavailable.
 *
 * Here: I2C on GPIO21 (SDA) / GPIO22 (SCL) and the buzzer pin P0 on GPIO25.
 * Not validated on hardware yet, see docs/testing.md.
 */
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);

  SuperBitConfig cfg;
  cfg.pins = SuperBitPins()   // start with an empty table ...
                 .set(20, 21)  // ... micro:bit P20 (SDA) -> GPIO21
                 .set(19, 22)  //     micro:bit P19 (SCL) -> GPIO22
                 .set(0, 25);  //     micro:bit P0 (buzzer, sensor port P0P3) -> GPIO25
  cfg.beginWire = true;        // let the library start the I2C bus from the table

  SuperBitError e = sb.begin(cfg);
  Serial.printf("begin: %s\n", superBitErrorName(e));
}

void loop() {
  sb.getMotor(M1)->setSpeed(0.5f);  // half speed forward
  delay(2000);
  sb.getMotor(M1)->stop();
  delay(2000);
}
