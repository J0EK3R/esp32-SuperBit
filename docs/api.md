# API reference

Everything is declared in `SuperBit.h` (include that one header). All methods that can fail return
`SuperBitError`; the names are in `superBitErrorName()`. Methods that return a value use `-1` / `false`
and set `lastError()`.

## Board

| Call | Description |
|---|---|
| `SuperBit sb(addr = 0x40)` | board object (not copyable) |
| `begin(freq = 50, wire = nullptr)` | start with the original API; does not start the I2C bus |
| `begin(const SuperBitConfig&)` | `i2cAddress`, `pwmFrequencyHz` (50), `wire`, `generalCallReset` (true), `beginWire`, `pins` |
| `setPins(pins)` / `pins()` | pin table (micro:bit pin -> GPIO) |
| `update()` | call in `loop()`: stops steppers on time, plays melodies |
| `lastError()`, `clearError()`, `lastI2cStatus()` | error bookkeeping |
| `setPWM(ch, 0..4095)`, `setPin(ch, bool)`, `setPWMRaw(ch, on, off)`, `channelOff(ch)` | raw PCA9685 channels 0..15 (values above 4095 = fully on) |

## Motors, servos, steppers

| Call | Description |
|---|---|
| `getMotor(M1..M4)->setSpeed(-1.0..1.0)` | normalised speed, 0 coasts |
| `->run(-255..255)` | MakeCode scale (255 = duty 4080) |
| `->stop()`, `stopAllMotors()` | stop one / all motor channels (8..15, also ends stepper moves) |
| `runMotors(m1, s1, m2, s2)` | two motors |
| `getServo(S1..S8)->angle180(0..180)` | positional servo |
| `->angle270(0..270)` | 270 degree servo |
| `->spin360(SERVO_FORWARD/REVERSE/STOP, 0..90)` | continuous servo (stop pulse 1460 us) |
| `->spin360Rotatable(dir, 0..90)` | continuous servo, centre 1700 us |
| `->off()` | no pulses |
| `getStepper(STEPPER_B1/B2)->rotate(deg)` | blocking, negative = reverse, about 10.24 s per turn |
| `->rotateTurns(turns)`, `TURN_1_4 ... TURN_5` | turns / degree constants |
| `->start(deg)`, `->run(forward)`, `->stop()`, `->busy()` | non-blocking; needs `update()` |
| `stepperDual(deg1, deg2)` | both steppers at once (blocking) |

## RGB LEDs and buzzer

| Call | Description |
|---|---|
| `rgb().setPixel(i, r, g, b)` / `setPixel(i, 0xRRGGBB)` | LEDs 0..3 |
| `rgb().fill(c)`, `clear()`, `shift(n)`, `rotate(n)`, `rainbow(start, end)`, `SuperBit_Rgb::hsl(h, s, l)` | colours and effects |
| `rgb().setBrightness(0..255)`, `setColorOrder(COLOR_ORDER_GRB/RGB)` | applied in `show()` (default GRB, as the WS2812) |
| `rgb().show()`, `release()` | send / free P12 |
| `buzzerOn(hz)`, `buzzerOff()`, `setBuzzerPort(port)` | tones on P0 by default |
| `playMelody(m)`, `playMelodyBlocking(m)`, `stopMelody()`, `isPlayingMelody()` | `MELODY_*`, see [melodies.md](melodies.md) |

## Sensor modules

`SuperBitPort` is `PORT_P4P6`, `PORT_P1P2`, `PORT_P0P3`, `PORT_P10P9`, `PORT_P7P8`, `PORT_P5P11`.

| Call | Result |
|---|---|
| `readDht11(port, Dht11Reading&)` | `humidity`, `temperatureC`, `temperatureF()`; `Timeout`, `Checksum` |
| `ultrasonicCm(port)` | cm, `-1` on error (`Timeout` = no echo) |
| `irObstacle`, `pirMotion`, `collisionHit`, `buttonPressed` (port) | bool |
| `onVibration(port, void (*cb)())`, `offVibration(port)` | falling-edge callback (interrupt context, one per port) |
| `lightLevel`, `soundLevel`, `potentiometer` (ports 1..4) | 0..1023 |
| `rocker(PORT_P1P2 / PORT_P0P3)` | `ROCKER_NONE/UP/DOWN/LEFT/RIGHT` |
| `vibrationMotor(port, 0..1023)` | PWM 1 kHz |
| `rgbModule(r, g, b)`, `rgbModuleColor(COLOR_*)`, `releaseRgbModule()` | P13 red, P14 green, P12 blue |

## Errors

`Ok`, `NotInitialized`, `I2cNack`, `I2cBusError`, `InvalidArgument`, `InvalidPort`, `PinUnavailable`,
`PinNotOutput`, `PinNotAnalog`, `PinInUse`, `WrongFrequency`, `ChannelBusy`, `Timeout`, `Checksum`.
A DC motor or raw channel call on channels that a running stepper owns returns `ChannelBusy`.
