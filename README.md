# esp32-SuperBit

Arduino library for the Yahboom **Super:bit** expansion board on an ESP32. It is a port of the
MakeCode drivers `SuperBitLib` / `SuperBitLibV2` (micro:bit) and needs arduino-esp32 3.x or 4.x.

**Status: not validated on hardware.** The logic is covered by host unit tests and every example
compiles for five ESP32 boards, but nothing has been tried on a real board yet
(see [docs/testing.md](docs/testing.md)).

## Features

- DC motors M1..M4, servos S1..S8 (180, 270, 360 and 360 rotatable), 28BYJ-48 steppers B1/B2
  (blocking and non-blocking)
- 4 RGB LEDs (WS2812 via RMT), buzzer with 19 melodies
- Sensor modules: DHT11, ultrasonic, IR, PIR, collision, button, vibration, light, sound,
  potentiometer, rocker, vibration motor, RGB module
- Pin table with presets for the mPython and BPI-BIT boards; any ESP32 board works with your own pins
- Errors are returned as `SuperBitError`, nothing crashes on a missing pin

## Install

Copy this folder to your Arduino `libraries/` directory (or `arduino-cli lib install --git-url ...`)
and include `SuperBit.h`. Examples are under `File > Examples > esp32-SuperBit`.

## Documentation

- [Getting started](docs/getting-started.md)
- [Hardware, pins and board limits](docs/hardware.md)
- [API reference](docs/api.md)
- [Porting notes and deviations from the original](docs/porting-notes.md)
- [Melodies: origin and licence](docs/melodies.md)
- [Testing and compile matrix](docs/testing.md)

## Licence

MIT, see [LICENSE](LICENSE). Parts are ported from the Yahboom MakeCode drivers
(MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech).
