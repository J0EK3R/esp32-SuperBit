# Hardware, pins and limits

**Not validated on hardware.** The tables below come from the arduino-esp32 variants and the Yahboom
documentation; nobody has connected a board to this library yet.

## Super:bit facts

- PCA9685 PWM chip at I2C address 0x40: channels 0-7 = servos S1-S8, channels 8-15 = two DRV8833
  bridges. M1 = 8/9, M2 = 10/11, M3 = 12/13, M4 = 14/15. Steppers: B1 = channels 8-11, B2 = 12-15
  (so a stepper and the DC motors on the same pair cannot be used together).
- micro:bit pins: passive buzzer P0 (jumper), four WS2812 RGB LEDs P12, UART P15/P16, I2C P19 (SCL) /
  P20 (SDA).
- Sensor ports: P4P6, P1P2, P0P3, P10P9, P7P8, P5P11 (first pin / second pin in that order).

## Pin presets

`SuperBitPins::mPython()` and `SuperBitPins::bpiBit()` map micro:bit pins to GPIOs. The numbers are
those of the arduino-esp32 variants `mpython` and `bpi-bit`.

| micro:bit pin | mPython | BPI-BIT |
|---|---|---|
| P0 / P1 / P2 / P3 | 33 / 32 / 35 / 34 | 25 / 32 / 33 / 13 |
| P4 / P5 / P6 / P7 | 39 / 0 / 16 / 17 | 15 / 35 / 12 / 14 |
| P8 / P9 / P10 / P11 | 26 / 25 / 36 / 2 | 16 / 17 / 26 / 27 |
| P12 | **none** | 2 |
| P13 / P14 / P15 / P16 | 18 / 19 / 21 / 5 | 18 / 19 / 23 / 5 |
| P19 (SCL) / P20 (SDA) | 22 / 23 | 22 / 21 |

Which board you own is not known to the library; every pin can be changed with
`SuperBitPins::mPython().set(12, gpio)` or built from scratch with `SuperBitPins().set(...)`.

Notes: the mPython board has its own buzzer on GPIO16 (= P6) which is not the Super:bit buzzer (P0).
On WROVER modules GPIO16/17 can be used by PSRAM (the mPython variant has a PSRAM menu entry).

## What each preset can do

"ADC2" pins do not work while WiFi is active.

| Feature | mPython | BPI-BIT |
|---|---|---|
| I2C | yes (SDA 23, SCL 22) | yes (SDA 21, SCL 22) |
| DC motors, servos, steppers | yes | yes |
| Buzzer on P0 | yes (GPIO33) | yes (GPIO25) |
| RGB LEDs (P12) | **no**: `PinUnavailable` | yes (GPIO2, strapping pin, fine for a WS2812 input) |
| RGB module (P12/13/14) | **no** (P12 missing) | yes |
| IR, PIR, collision, button, vibration | all 6 ports; ports 1 and 4 start on GPIO39 / GPIO36 (input only): **no internal pull-up**, needs an external one | all 6 ports; port 6 first pin GPIO35 is input only (no pull-up) |
| Ultrasonic | ports 2, 3, 5, 6 (ports 1 and 4: trigger on an input-only GPIO) | ports 1-5 (port 6: trigger GPIO35) |
| DHT11 (first pin must be bidirectional) | ports 2, 3, 5, 6 | ports 1-5 |
| Vibration motor, `setBuzzerPort` | ports 2, 3, 5, 6 | ports 1-5 |
| Light / sound / potentiometer (ports 1-4) | all ADC1, WiFi safe | port 2 ADC1 ok; ports 1, 3, 4 = GPIO15 / 25 / 26 = ADC2, **not with WiFi** |
| Rocker | ports 2 and 3, ADC1, WiFi safe | port 2 (GPIO32/33) ADC1 ok; port 3 (GPIO25/13) ADC2, not with WiFi |
| Strapping pins (a module pulling the pin at boot can stop the boot) | GPIO0 (P5, port 6), GPIO2 (P11, port 6) | GPIO12 (P6, port 1 echo), GPIO15 (P4, port 1), GPIO2 (P12) |

## Hazards

- **3.3 V logic**: ESP32 GPIO are not 5 V tolerant. An HC-SR04 style ultrasonic module answers with a
  5 V echo, some other modules also have 5 V outputs. The sensor supply voltage of the board is not
  documented in the reference material: check your module and board before connecting, use a level
  shifter or a divider where needed.
- **PWM 50 Hz**: DC motors hum at the default frequency. Use `begin(1000)` for a motors-only project.
- **WS2812 current**: four LEDs at full white take about 240 mA; use `rgb().setBrightness()` on weak
  supplies.
- **P12 is shared** by the RGB LEDs and the RGB module; the library refuses the second user with
  `PinInUse` until the first one calls `release()` / `releaseRgbModule()`.
- **Stepper and servo calibration** (coil order, pulse centres 86 / 110) are ported verbatim from the
  original and have not been tried on a real motor or servo.
- **ADC range**: the ESP32 ADC saturates near 3.1 V; analog values are scaled so that 3.3 V is 1023.
