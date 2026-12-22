# Porting notes

esp32-SuperBit ports the two MakeCode drivers of the Yahboom Super:bit, both MIT licensed,
Copyright (C) 2010-2019 Shenzhen Yahboom Tech:

- `SuperBitLib` (V1): motors, servos, **steppers**, RGB strip, music, `PWMOFF`
- `SuperBitLibV2` (V2): the same without steppers and `PWMOFF`, plus `Servo4` (360 rotatable) and the
  sensor modules (`SuperBitV2_Digital`, `_Analog`, `_PWM`)

The port is the union of both. The PCA9685 code is identical in both drivers. The original library
dev API (`SuperBit`, `getMotor(M1)`, `setSpeed(float)`, `begin(freq, wire)`) keeps working.

## Coverage

| Original | Port | Deviation |
|---|---|---|
| `enMusic` (20) | `SuperBitMelody` (19) | Nyan Cat is not shipped; tunes are own work ([melodies.md](melodies.md)) |
| `enSteppers B1/B2` | `STEPPER_B1/B2` | `B1` is an identifier of the Arduino core (`binary.h`) |
| `enPos` | `SERVO_FORWARD/REVERSE/STOP` | |
| `enTurns` | `TURN_1_4 ... TURN_5` constants (degrees) | any degrees are accepted |
| `enServo S1..S8` | `S1..S8` = 1..8 | only S1..S8 (original accepted 0..15 and could drive motor channels) |
| `enMotors M1..M4` (8/10/12/14) | `M1..M4` = 1..4 | |
| `RGB_Program()` | `rgb()` | 4 LEDs, GRB wire order by default |
| `Music(i)` | `playMelody` (non-blocking), `playMelodyBlocking` | |
| `BuzzerPin(port)` | `setBuzzerPort(port)` | |
| `Servo` / `Servo2` / `Servo3` / `Servo4` | `angle180` / `angle270` / `spin360` / `spin360Rotatable` | values are clamped; `Servo4` reverse is limited to 2400 us |
| `MotorRun`, `MotorRunDual`, `MotorStopAll` | `run`, `runMotors`, `stopAllMotors` | `setSpeed(float)` kept from the first version |
| `StepperDegree`, `StepperTurn`, `StepperDual` | `rotate`, `rotateTurns`, `stepperDual` | non-blocking `start()` added; a stepper only stops its own channels |
| `PWMOFF` | `channelOff`, `servo->off()` | |
| `dht11value` | `readDht11` | one read yields all values; timeouts and checksum |
| `Ultrasonic` | `ultrasonicCm` | timeout returns `-1` / `Timeout` instead of 0 |
| `IR`, `PIR`, `Collision`, `Button`, `Vibration` | `irObstacle`, `pirMotion`, `collisionHit`, `buttonPressed`, `onVibration` | predicates instead of value enums; one vibration callback per port |
| `Light`, `Sound`, `Potentiometer`, `Rocker` | `lightLevel`, `soundLevel`, `potentiometer`, `rocker` | light is 0..1023 (original 1..1024); ESP32 millivolts scaled to 0..1023 |
| `VibrationMot`, `RGB`, `RGB2` | `vibrationMotor`, `rgbModule`, `rgbModuleColor` | 1 kHz PWM instead of 50 Hz; P12 shared-use guard |

## Not ported

- the pxt-neopixel features beyond what the four LEDs need (`range`, matrix, bar graph, easing, white LED)
- UART header and edge connector (the pin table keeps P15/P16 for reference only)
- playing melodies through the micro:bit V2 speaker

## Defects of the original that were not carried over

- `StepperDegree` ended with `MotorStopAll()`, which stopped the other stepper and all DC motors.
- 0 degrees energised the reverse phases for 0 ms.
- Servo calls did no range checks (pulses outside 0.6..2.4 ms, negative values) and accepted any channel.
- `PIR` drove the sensor pin high after enabling the pull-down.
- `dht11value` used unbounded loops (hangs without a sensor), no checksum, CPU speed dependent timing.
- The ultrasonic timeout looked like "0 cm"; `Light` returned 1..1024.
- Each `Vibration` call stacked another handler; the RGB module PWM flickered at 50 Hz.
- Lazy initialisation with fixed I2C pins.

## Defects of the first (dev) version of this library, fixed

- `getMotor()` used `motornum == 0` as "not initialised" although M1 is stored as 0.
- `I2CHelper` ignored the `TwoWire` passed to `begin()` (everything went to the global `Wire`).
- The example hid the class name with a variable called `SuperBit`.
- I2C errors were dropped; a failed read gave 0xFF as MODE1.
- The default 1600 Hz did not suit servos; frequencies below 24 Hz silently wrapped the prescaler.
- SWRST was sent to the chip address instead of the general call address (0x00).

## Kept on purpose

Direction rule of M1..M4, `speed * 16`, the stepper phase tables and the 10.24 s per turn, the rocker
thresholds 100 / 700 (on the 0..1023 scale), DHT11 integer values and the servo centres 86 / 110.
Servos and steppers only work at 50 Hz (the step rate follows the PCA9685 frequency).

## Attribution

Behaviour and constants of the ported parts come from the Yahboom drivers above. The files that contain
ported logic name them in their header. No vendor images or PDFs are included.
