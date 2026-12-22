# Getting started

## What you need

- an ESP32 board wired to the Super:bit (a micro:bit shaped board such as mPython or BPI-BIT, or any
  ESP32 board connected by hand, see [hardware.md](hardware.md))
- Arduino IDE or `arduino-cli` with the **arduino-esp32 core 3.x or 4.x**
- the Super:bit powered as described by Yahboom (the motors need their own supply)

## First sketch (mPython board)

```cpp
#include "SuperBit.h"

SuperBit sb;

void setup() {
  Serial.begin(115200);
  SuperBitConfig cfg;
  cfg.pins = SuperBitPins::mPython();  // or SuperBitPins::bpiBit()
  cfg.beginWire = true;                // start I2C from the SDA/SCL of the preset
  SuperBitError e = sb.begin(cfg);
  Serial.println(superBitErrorName(e)); // Ok, or I2cNack when the board does not answer
}

void loop() {
  sb.getMotor(M1)->setSpeed(0.5f);  // -1.0 .. 1.0
  delay(2000);
  sb.getMotor(M1)->stop();
  delay(2000);
}
```

## Basics

- **Error handling**: methods that can fail return `SuperBitError` (`Ok` means success). Methods that
  return a value (distance, sensor level, button state) give `-1` / `false` and set `sb.lastError()`;
  `sb.clearError()` resets it. `superBitErrorName(e)` gives a readable name.
- **I2C bus**: `begin(cfg)` with `cfg.beginWire = true` starts the bus from the pin table. Otherwise the
  sketch calls `Wire.begin(sda, scl)` first; `begin()` never starts the bus on its own. A second bus is
  passed with `cfg.wire = &Wire1`.
- **PWM frequency**: all 16 PCA9685 channels share one frequency, 50 Hz by default. Servos and steppers
  need it. Use `begin(1000)` only for a DC-motor-only project (less humming); servo and stepper calls then
  return `WrongFrequency`.
- **update()**: call `sb.update()` in `loop()` when you use the non-blocking stepper or melodies.
- **Pins**: sensors, buzzer and RGB LEDs use micro:bit pin names (P0..P16). The pin table maps them to
  GPIOs; a feature whose pin is missing returns `PinUnavailable`.

## Examples

| Example | Shows |
|---|---|
| `SuperBit_DCMotors` | motors with the original `begin(freq)` API |
| `SuperBit_Servos` | the four servo types |
| `SuperBit_Stepper` | blocking and non-blocking steppers |
| `SuperBit_RgbLeds` | the four RGB LEDs, effects |
| `SuperBit_BuzzerMelodies` | tones and melodies |
| `SuperBit_Dht11`, `SuperBit_Ultrasonic` | DHT11, ultrasonic |
| `SuperBit_DigitalSensors`, `SuperBit_AnalogSensors` | IR/PIR/collision/button/vibration, light/sound/potentiometer/rocker |
| `SuperBit_PwmOutputs` | vibration motor, RGB module |
| `SuperBit_CustomPins` | your own pin table for a hand-wired board |

## Migrating from version 1.x

- `begin()` returns a `SuperBitError` and defaults to **50 Hz** (was 1600 Hz).
- `begin()` no longer calls `Wire.begin()`: start the bus yourself (as the old example did) or use
  `cfg.beginWire`.
- `SuperBit_DCMotor::setSpeed(float)` keeps its meaning (-1.0 .. 1.0) and returns an error code.
- `I2CHelper` was internal and is gone. The example variable is `sb`, not `SuperBit`.
