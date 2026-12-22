# Testing

## No hardware validation

**No test was done on real hardware.** The team that wrote this library had no ESP32, no Super:bit and no
sensors. What is covered:

- the maths and the byte sequences (PCA9685 registers, servo and motor values, stepper phase tables,
  DHT11 decoding, WS2812 byte order, melody timing) by **host unit tests** against fakes,
- that every example **compiles** for five boards with two core versions.

What is *not* covered and still has to be tried on a board: I2C timing on a real bus, the motor direction
of M1..M4, the stepper coil order and speed, servo calibration (including the 86 / 110 centres), DHT11
timing, WS2812 timing through RMT, buzzer sound, ADC accuracy and every sensor module. The library
reports problems as errors, but a wrong wiring or a wrong coil order cannot be detected in software.

## Host unit tests

```
make -C test
```

Needs only `g++`. `test/stubs` replaces the Arduino core with fakes: a clock that `delay()` advances, a
pin model, an LEDC / interrupt recorder and a `TwoWire` with a PCA9685 register file (auto-increment,
transaction log, NACK injection). `test/test_*.cpp` use a small assert runner (`test_main.h`).

| File | Covers |
|---|---|
| `test_pca9685.cpp` | register sequence for 50 / 1600 / 24 Hz, rejected frequencies, SWRST to the general call address, custom address, given bus, NACK / bus error, duty and full-on/off bits, one transaction per channel group |
| `test_motors.cpp` | direction table of M1..M4, `run`/`setSpeed` maths, coast, handles, `NotInitialized`, stop-all only touches channels 8..15, config / default frequency / legacy `begin` |
| `test_servos.cpp` | golden counts of all four servo types, clamps, S1..S8 mapping, `WrongFrequency` |
| `test_stepper.cpp` | phase tables against the transcribed original calls, durations, millis wrap-around, isolation from other channels, `ChannelBusy`, dual move |
| `test_pins.cpp` | both presets, `set()`, port table, capability errors, `begin(cfg)` with `beginWire` |
| `test_sensors.cpp` | polarities, pull modes, ultrasonic trigger timing and distance, ADC scaling, rocker, vibration callback, errors |
| `test_dht11.cpp` | decode, checksum, Fahrenheit rounding, bit classification, scripted waveform, timeout |
| `test_pwm_modules.cpp` | vibration motor and RGB module duty / LEDC set-up, colour truth table, release |
| `test_rgb.cpp` | red sent as `00 FF 00` (GRB), RGB order, brightness at show time, shift / rotate / hsl / rainbow, P12 rules |
| `test_buzzer.cpp` | tones, melody phases at fake time, rests, stop, catch-up, blocking play, millis wrap, table sanity |

The DHT11, RMT and LEDC hardware timing cannot be tested on a PC.

## Compile matrix

```
scripts/compile-all.sh            # every example x every board, with the installed core
scripts/compile-all.sh esp32:esp32:esp32   # one board
```

Boards: `esp32:esp32:esp32`, `esp32:esp32:esp32s3`, `esp32:esp32:esp32c3`, `esp32:esp32:mPython`,
`esp32:esp32:bpi-bit` (note the capital P of `mPython`). The script compiles with `--warnings all`
and fails on any warning in the library sources. CI (`.github/workflows/ci.yml`) runs the same list for
arduino-esp32 **3.3.13** and **4.0.0**, plus the host tests and `arduino-lint`.

Local setup: `arduino-cli core install esp32:esp32@3.3.13` (additional URL
`https://espressif.github.io/arduino-esp32/package_esp32_index.json`).

## Core API facts checked against the core sources (3.3.13 and 4.0.0)

- **Wire**: a second `Wire.begin()` on a running bus only logs a warning and keeps the pins; it does not
  reset them. The legacy `begin()` still does not start the bus, so a user's `Wire.begin(sda, scl)` is
  never overridden. `I2C_BUFFER_LENGTH` is 128 (the largest transaction here is 33 bytes).
- **LEDC**: `ledcAttach`, `ledcWrite`, `ledcWriteTone`, `ledcDetach` have the same signature in both
  versions. Channels with equal frequency **and** resolution share a timer, and `ledcWriteTone()`
  retunes the timer to 10 bit: the buzzer therefore owns 10 bit, the PWM modules use 8 / 12 bit.
- **RMT**: `rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, 10 MHz)`, `rmtWrite`, `rmtDeinit` and the
  fields of `rmt_data_t` are identical in both versions.
- **ADC**: `analogReadMilliVolts()` returns `uint32_t` in 3.3.13 and `int32_t` in 4.0.0 (handled in
  `SuperBitCompat.h`); default attenuation is 11 dB; non-ADC pins log an error and read 0.
- **GPIO**: `GPIO_IS_VALID_GPIO`, `GPIO_IS_VALID_OUTPUT_GPIO` and `digitalPinToAnalogChannel()` (-1 for
  non-ADC pins) exist in both. `pinMode(INPUT_PULLUP)` on an input-only GPIO is a configuration error
  in the IDF; the library requests a plain `INPUT` there (docs/hardware.md lists the consequences).
- **pulseIn**: uses the cycle counter, waits for the opposite level first, and does not disable
  interrupts; the 29 ms timeout covers the whole call.
- **Names**: `B0`/`B1` ... are deprecated enumerators in the core's `binary.h` (not macros, but they
  still clash as identifiers), hence `STEPPER_B1`. `M1..M4` and `S1..S8` compile on every board of the
  matrix. The board names are `mPython` and `bpi-bit`; the pin numbers of both variants match the presets.
- **ESP_ARDUINO_VERSION_MAJOR** exists in 3.x and 4.x; older cores are rejected with an `#error`.
