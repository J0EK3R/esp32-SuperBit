/*
 * SuperBitCompat.h - the ONE place that touches arduino-esp32 APIs that differ between
 * core versions (3.x and 4.x) or that behave differently from what the library needs.
 *
 * Everything here is a tiny inline wrapper. If a future core changes a signature, only
 * this file needs an edit. Verified against arduino-esp32 3.3.13 and 4.0.0:
 *   - ledcAttach / ledcWrite / ledcWriteTone / ledcDetach are identical,
 *   - analogReadMilliVolts returns uint32_t (3.x) or int32_t (4.x),
 *   - GPIO_IS_VALID_GPIO / GPIO_IS_VALID_OUTPUT_GPIO / digitalPinToAnalogChannel exist in both.
 */
#ifndef SUPERBIT_COMPAT_H
#define SUPERBIT_COMPAT_H

#include <Arduino.h>

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || ESP_ARDUINO_VERSION_MAJOR < 3
#error "esp32-SuperBit needs arduino-esp32 3.x or newer (LEDC/RMT API of core 3)"
#endif

namespace superbit_compat {

/** True when `gpio` is a usable GPIO number on this chip. */
inline bool gpioValid(int gpio) { return gpio >= 0 && GPIO_IS_VALID_GPIO(gpio); }

/** True when `gpio` can drive an output (false for the input-only GPIO34..39 of the classic ESP32). */
inline bool gpioCanOutput(int gpio) { return gpio >= 0 && GPIO_IS_VALID_OUTPUT_GPIO(gpio); }

/** True when `gpio` is connected to an ADC channel. */
inline bool gpioHasAdc(int gpio) { return gpioValid(gpio) && digitalPinToAnalogChannel((uint8_t)gpio) >= 0; }

/**
 * Sets a pin as input. A pull resistor is only requested for pins that have one:
 * the input-only GPIOs have none and the IDF rejects the pull configuration for them.
 */
inline void pinInput(int gpio, uint8_t pullMode) {
  pinMode((uint8_t)gpio, gpioCanOutput(gpio) ? pullMode : INPUT);
}

/** Calibrated ADC reading in millivolts (0 if the core reports an error). */
inline uint32_t analogMillivolts(int gpio) {
  int64_t mv = analogReadMilliVolts((uint8_t)gpio);  // uint32_t on 3.x, int32_t on 4.x
  return mv < 0 ? 0 : (uint32_t)mv;
}

// ---- LEDC (PWM and tones) ----------------------------------------------------------
// Pitfall found in the core source (esp32-hal-ledc.c): ledcAttach() shares a timer between
// channels with equal frequency AND resolution, and ledcWriteTone() retunes that timer to
// 10 bit at the tone frequency. The library therefore uses 10 bit ONLY for the buzzer and
// other resolutions (8 / 12 bit) for the PWM modules, so a tone can never retune a PWM output.

/** Attaches `gpio` to a free LEDC channel at `freqHz` / `resolutionBits`. */
inline bool pwmAttach(int gpio, uint32_t freqHz, uint8_t resolutionBits) {
  return ledcAttach((uint8_t)gpio, freqHz, resolutionBits);
}
/** Sets the duty (in counts of the attached resolution). */
inline void pwmWrite(int gpio, uint32_t duty) { ledcWrite((uint8_t)gpio, duty); }
/** Starts a 50 % duty tone of `hz`; 0 silences the pin. */
inline void pwmTone(int gpio, uint32_t hz) { ledcWriteTone((uint8_t)gpio, hz); }
/** Releases the pin and its LEDC channel. */
inline void pwmDetach(int gpio) { ledcDetach((uint8_t)gpio); }

}  // namespace superbit_compat

#endif
