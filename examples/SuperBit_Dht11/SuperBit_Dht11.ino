/*
 * SuperBit_Dht11 - temperature and humidity from a DHT11 module on sensor port P1P2.
 *
 * The data line is the first pin of the port and must be an output capable GPIO (the start
 * pulse is driven by the ESP32). The DHT11 needs at least one second between two reads.
 * Interrupts are off for about 4 ms during a read. Board: mPython preset.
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
  Dht11Reading reading;
  SuperBitError e = sb.readDht11(PORT_P1P2, reading);
  if (e == SuperBitError::Ok) {
    Serial.printf("%d C (%d F), humidity %d %%\n", reading.temperatureC, reading.temperatureF(),
                  reading.humidity);
  } else {
    Serial.printf("DHT11 error: %s\n", superBitErrorName(e));  // Timeout, Checksum, pin errors
  }
  delay(2000);
}
