/*
 * Arduino.h - host-side stand-in for the arduino-esp32 core (test only).
 *
 * The real core is not available when the library logic is unit-tested with a
 * plain g++ on a PC. This header offers just the subset of the Arduino API that
 * the library uses, backed by a recording fake (namespace `fake`):
 *   - a controllable clock: delay()/delayMicroseconds() advance it, nothing sleeps,
 *   - a pin model with a log of every pinMode/digitalWrite call and hooks for reads,
 *   - recorders for the LEDC (PWM/tone) calls and for attachInterrupt,
 *   - a table of millivolt values for analogReadMilliVolts().
 * Tests call fake::reset() before every test case.
 */
#ifndef SUPERBIT_TEST_STUB_ARDUINO_H
#define SUPERBIT_TEST_STUB_ARDUINO_H

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

// ---- version of the (pretend) core -----------------------------------------
#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 3
#endif

// ---- basic Arduino constants and types ---------------------------------------
typedef bool boolean;
typedef uint8_t byte;
#define HIGH 0x1
#define LOW 0x0
#define INPUT 0x01
#define OUTPUT 0x03
#define PULLUP 0x04
#define INPUT_PULLUP 0x05
#define PULLDOWN 0x08
#define INPUT_PULLDOWN 0x09
#define FALLING 0x02
#define RISING 0x01
#define IRAM_ATTR
#define ARDUINO_ISR_ATTR

// ---- classic ESP32 GPIO capabilities (as in the real core headers) -----------
// Output capable: 0..33 (not 34..39). Valid GPIO numbers: 0..39 except 20, 24, 28..31.
#define GPIO_IS_VALID_GPIO(g) ((g) >= 0 && (g) <= 39 && (g) != 20 && ((g) < 24 || (g) > 31 || (g) == 25 || (g) == 26 || (g) == 27))
#define GPIO_IS_VALID_OUTPUT_GPIO(g) (GPIO_IS_VALID_GPIO(g) && (g) < 34)

// ---- the fake world ------------------------------------------------------------
namespace fake {

/** One recorded pin operation. */
struct PinEvent {
  enum Kind { Mode, Write } kind;
  int pin;
  int value;  // mode bits for Mode, level for Write
  uint32_t us;  // fake clock when it happened
};

/** One recorded LEDC call. */
struct LedcEvent {
  enum Kind { Attach, Write, Tone, Detach } kind;
  int pin;
  uint32_t a;  // Attach: freq, Write: duty, Tone: hz
  uint32_t b;  // Attach: resolution
};

extern uint32_t nowUs;                         // fake clock in microseconds
extern uint32_t millisOffset;                  // added to millis() to test the 32 bit wrap-around
extern uint32_t readCostUs;                    // time one digitalRead() takes
extern int pinModes[64];                       // last mode per pin (-1 = never set)
extern int pinLevels[64];                      // level per pin
extern std::vector<PinEvent> pinLog;           // all pinMode/digitalWrite calls
extern std::function<int(uint8_t)> readHook;   // optional: overrides digitalRead
extern std::function<unsigned long(uint8_t, uint8_t, unsigned long)> pulseHook;  // pulseIn
extern uint32_t millivolts[64];                // value of analogReadMilliVolts per pin
extern std::vector<LedcEvent> ledcLog;         // LEDC calls
extern bool ledcAttachOk;                      // result of ledcAttach
extern void (*isr[64])();                      // attached interrupt handlers
extern int isrMode[64];                        // their mode (-1 = none)

/** Puts the whole fake world back into its start state. */
void reset();
/** Number of pin writes of `level` to `pin` recorded so far. */
int countWrites(int pin, int level);
}  // namespace fake

// ---- Arduino API --------------------------------------------------------------
unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
void pinMode(uint8_t pin, uint8_t mode);
int digitalRead(uint8_t pin);
void digitalWrite(uint8_t pin, uint8_t val);
unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout);
uint32_t analogReadMilliVolts(uint8_t pin);
int8_t digitalPinToAnalogChannel(uint8_t pin);
#define digitalPinToInterrupt(p) (p)
void attachInterrupt(uint8_t pin, void (*fn)(void), int mode);
void detachInterrupt(uint8_t pin);

// ---- LEDC (names and types of arduino-esp32 3.x) ---------------------------------
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t resolution);
bool ledcWrite(uint8_t pin, uint32_t duty);
uint32_t ledcWriteTone(uint8_t pin, uint32_t freq);
bool ledcDetach(uint8_t pin);

// ---- critical sections (no-ops on the host) ----------------------------------------
#define portMUX_TYPE int
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m) ((void)(m))

#endif
