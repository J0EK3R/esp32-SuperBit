/*
 * stubs.cpp - definitions of the host-side fakes declared in Arduino.h / Wire.h.
 */
#include "Arduino.h"
#include "Wire.h"
#include "ws2812_fake.h"

TwoWire Wire;
TwoWire Wire1;

namespace fake {
uint32_t nowUs = 0;
uint32_t millisOffset = 0;
uint32_t readCostUs = 1;
int pinModes[64];
int pinLevels[64];
std::vector<PinEvent> pinLog;
std::function<int(uint8_t)> readHook;
std::function<unsigned long(uint8_t, uint8_t, unsigned long)> pulseHook;
uint32_t millivolts[64];
std::vector<LedcEvent> ledcLog;
bool ledcAttachOk = true;
void (*isr[64])();
int isrMode[64];

void reset() {
  nowUs = 0;
  millisOffset = 0;
  readCostUs = 1;
  for (int i = 0; i < 64; i++) {
    pinModes[i] = -1;
    pinLevels[i] = 0;
    millivolts[i] = 0;
    isr[i] = nullptr;
    isrMode[i] = -1;
  }
  pinLog.clear();
  readHook = nullptr;
  pulseHook = nullptr;
  ledcLog.clear();
  ledcAttachOk = true;
  Wire.clear();
  Wire1.clear();
  ws2812Reset();
}

int countWrites(int pin, int level) {
  int n = 0;
  for (const PinEvent& e : pinLog)
    if (e.kind == PinEvent::Write && e.pin == pin && e.value == level) n++;
  return n;
}
}  // namespace fake

// 32 bit like on the real chip, so wrap-around code can be tested.
unsigned long millis() { return (uint32_t)(fake::nowUs / 1000UL + fake::millisOffset); }
unsigned long micros() { return fake::nowUs; }
void delay(unsigned long ms) { fake::nowUs += (uint32_t)(ms * 1000UL); }
void delayMicroseconds(unsigned int us) { fake::nowUs += us; }

void pinMode(uint8_t pin, uint8_t mode) {
  fake::pinModes[pin] = mode;
  fake::pinLog.push_back({fake::PinEvent::Mode, pin, mode, fake::nowUs});
}

int digitalRead(uint8_t pin) {
  fake::nowUs += fake::readCostUs;  // a read takes (a little) time
  return fake::readHook ? fake::readHook(pin) : fake::pinLevels[pin];
}

void digitalWrite(uint8_t pin, uint8_t val) {
  fake::pinLevels[pin] = val;
  fake::pinLog.push_back({fake::PinEvent::Write, pin, val, fake::nowUs});
}

unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout) {
  return fake::pulseHook ? fake::pulseHook(pin, state, timeout) : 0;
}

uint32_t analogReadMilliVolts(uint8_t pin) { return fake::millivolts[pin]; }

// Classic ESP32 ADC pins: ADC1 = 32..39, ADC2 = 0, 2, 4, 12..15, 25..27.
int8_t digitalPinToAnalogChannel(uint8_t pin) {
  static const uint8_t adcPins[] = {36, 37, 38, 39, 32, 33, 34, 35, 4, 0, 2, 15, 13, 12, 14, 27, 25, 26};
  for (size_t i = 0; i < sizeof(adcPins); i++)
    if (adcPins[i] == pin) return (int8_t)i;
  return -1;
}

void attachInterrupt(uint8_t pin, void (*fn)(void), int mode) {
  fake::isr[pin] = fn;
  fake::isrMode[pin] = mode;
}
void detachInterrupt(uint8_t pin) {
  fake::isr[pin] = nullptr;
  fake::isrMode[pin] = -1;
}

bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t resolution) {
  fake::ledcLog.push_back({fake::LedcEvent::Attach, pin, freq, resolution});
  return fake::ledcAttachOk;
}
bool ledcWrite(uint8_t pin, uint32_t duty) {
  fake::ledcLog.push_back({fake::LedcEvent::Write, pin, duty, 0});
  return true;
}
uint32_t ledcWriteTone(uint8_t pin, uint32_t freq) {
  fake::ledcLog.push_back({fake::LedcEvent::Tone, pin, freq, 0});
  return freq;
}
bool ledcDetach(uint8_t pin) {
  fake::ledcLog.push_back({fake::LedcEvent::Detach, pin, 0, 0});
  return true;
}
