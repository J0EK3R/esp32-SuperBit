/*
 * SuperBit.h - Arduino library for the Yahboom Super:bit expansion board on an ESP32.
 *
 * Umbrella header: include this one file in a sketch. The class `SuperBit` is the
 * facade for the whole board (PCA9685 motor/servo/stepper driver, sensors, buzzer).
 *
 * Ported from the Yahboom MakeCode drivers SuperBitLib / SuperBitLibV2
 * (MIT, Copyright (C) 2010-2019 Shenzhen Yahboom Tech); see LICENSE and
 * docs/porting-notes.md. Not validated on real hardware, see docs/testing.md.
 */
#ifndef SUPERBIT_H
#define SUPERBIT_H

#include <Arduino.h>
#include <Wire.h>

#include "Pca9685.h"
#include "SuperBitCompat.h"  // also rejects arduino-esp32 older than 3.x
#include "SuperBitMelodies.h"
#include "SuperBitPins.h"
#include "SuperBitRgb.h"
#include "SuperBitTypes.h"

// DC motor numbers as used by the original board (M1..M4). Plain numbers 1..4.
#ifndef M1
#define M1 1
#define M2 2
#define M3 3
#define M4 4
#endif

// Servo outputs S1..S8 (PCA9685 channels 0..7); 1-based like M1..M4.
#ifndef S1
#define S1 1
#define S2 2
#define S3 3
#define S4 4
#define S5 5
#define S6 6
#define S7 7
#define S8 8
#endif

class SuperBit;

/** Everything that can be configured when the board is started. */
struct SuperBitConfig {
  uint8_t i2cAddress = Pca9685::kDefaultAddress;  ///< PCA9685 address
  uint16_t pwmFrequencyHz = 50;  ///< one frequency for all 16 channels; servos/steppers need 50
  TwoWire* wire = nullptr;       ///< I2C bus to use; nullptr = Wire
  bool generalCallReset = true;  ///< send SWRST (resets every PCA9685 on the bus) before setup
  bool beginWire = false;        ///< true: start the bus with wire->begin(P20 GPIO, P19 GPIO) from `pins`
  SuperBitPins pins;             ///< micro:bit pin -> GPIO table (default: nothing mapped)
};

/** One DC motor output (M1..M4): a pair of PCA9685 channels driving a DRV8833 bridge. */
class SuperBit_DCMotor {
 public:
  /** Creates an unconnected handle; SuperBit::getMotor() hands out connected ones. */
  SuperBit_DCMotor() {}

  /** Speed as a fraction -1.0 (full reverse) .. 1.0 (full forward); 0 coasts; NaN counts as 0. */
  SuperBitError setSpeed(float speed);

  /** Speed -255..255 like the MakeCode block (255 -> duty 4080 of 4095); 0 coasts. */
  SuperBitError run(int16_t speed);

  /** Both bridge inputs low (coast). */
  SuperBitError stop();

 private:
  friend class SuperBit;
  SuperBit* _owner = nullptr;  ///< board that owns this handle; nullptr = not connected
  uint8_t _index = 0;          ///< 0..3 for M1..M4
};

/**
 * One servo output (S1..S8). Pulses are 0.6 .. 2.4 ms; the board must run at 50 Hz
 * (24..400 Hz are accepted, anything else returns WrongFrequency).
 */
class SuperBit_Servo {
 public:
  /** Creates an unconnected handle; SuperBit::getServo() hands out connected ones. */
  SuperBit_Servo() {}

  /** Positional servo, 0..180 degrees (clamped). Pulse 600 + 10 * angle microseconds. */
  SuperBitError angle180(float degrees);

  /** Positional servo with 270 degree range, 0..270 degrees (clamped), scaled to the 180 degree pulse range. */
  SuperBitError angle270(float degrees);

  /**
   * Continuous rotation servo ("360 degree"). `speed` 0..90 (clamped) is the distance from the
   * stop pulse (centre 86 degrees, 1460 us); SERVO_STOP ignores it.
   */
  SuperBitError spin360(SuperBitServoDir dir, float speed);

  /**
   * Continuous rotation servo with the centre moved to 110 degrees (1700 us), for servos that
   * do not stop at 86. The reverse pulse is limited to 2400 us.
   */
  SuperBitError spin360Rotatable(SuperBitServoDir dir, float speed);

  /** Switches the output off (no pulses, the servo is free). */
  SuperBitError off();

 private:
  friend class SuperBit;
  SuperBit* _owner = nullptr;
  uint8_t _index = 0;  ///< 0..7 = PCA9685 channel
};

/**
 * One 28BYJ-48 stepper output. The PCA9685 itself generates the four phase shifted square
 * waves that turn the motor (about 10.24 s per revolution at 50 Hz); the CPU only decides when
 * to stop. start() therefore does not block, and SuperBit::update() must be called regularly
 * (e.g. in loop()) to stop at the right time; the stop time is accurate to the update interval.
 * The coils are switched off after the move (no holding torque). Only the stepper's own
 * four channels are ever written, other motors keep running.
 */
class SuperBit_Stepper {
 public:
  /** Creates an unconnected handle; SuperBit::getStepper() hands out connected ones. */
  SuperBit_Stepper() {}

  /** Starts a move of `degrees` (positive = forward, negative = reverse) and returns at once. */
  SuperBitError start(float degrees);

  /** Starts an endless move until stop(). */
  SuperBitError run(bool forward);

  /** Switches the four coil channels off. */
  SuperBitError stop();

  /** True while a move is running. */
  bool busy() const { return _busy; }

  /** Blocking move: start() and wait until it is done. 0 degrees does nothing. */
  SuperBitError rotate(float degrees);

  /** Blocking move of `turns` revolutions (negative = reverse). */
  SuperBitError rotateTurns(float turns) { return rotate(turns * 360.0f); }

 private:
  friend class SuperBit;
  /** Programs the phases and arms the stop time (`ms` = 0 means endless). */
  SuperBitError begin(bool forward, uint32_t ms);
  /** Stops the move when its time is over (called from SuperBit::update()). */
  void update();

  SuperBit* _owner = nullptr;
  uint8_t _index = 0;      ///< 0 = B1, 1 = B2
  bool _busy = false;
  bool _endless = false;   ///< true: run until stop()
  uint32_t _deadline = 0;  ///< millis() value at which the move ends
};

/** The Super:bit board. Not copyable: motor handles point back to their board. */
class SuperBit {
 public:
  /** Creates the object; `addr` is the PCA9685 I2C address (default 0x40). */
  explicit SuperBit(uint8_t addr = Pca9685::kDefaultAddress);
  SuperBit(const SuperBit&) = delete;
  SuperBit& operator=(const SuperBit&) = delete;

  /**
   * Starts the board (original API). The I2C bus must already be running
   * (`Wire.begin(sda, scl)`); this call does not start it. `freq` is the PWM
   * frequency of all channels, 50 Hz by default (needed by servos and steppers).
   */
  SuperBitError begin(uint16_t freq = 50, TwoWire* wire = nullptr);

  /** Starts the board with a full configuration. */
  SuperBitError begin(const SuperBitConfig& cfg);

  /** Replaces the pin table (used by sensors, buzzer and RGB LEDs). */
  void setPins(const SuperBitPins& pins) { _pins = pins; }
  /** The current pin table. */
  const SuperBitPins& pins() const { return _pins; }

  /** Most recent error that was not Ok, until clearError(). */
  SuperBitError lastError() const { return _lastError; }
  /** Forgets the stored error. */
  void clearError() { _lastError = SuperBitError::Ok; }
  /** Raw TwoWire::endTransmission() status of the last I2C transaction. */
  uint8_t lastI2cStatus() const { return _pca.lastStatus(); }

  /** Motor handle for M1..M4; nullptr for other numbers. Valid before begin(). */
  SuperBit_DCMotor* getMotor(uint8_t n);

  /** Stepper handle for STEPPER_B1 / STEPPER_B2 (1 or 2); nullptr otherwise. */
  SuperBit_Stepper* getStepper(uint8_t n);

  /**
   * Moves both steppers at the same time (blocking). Each one stops after its own distance,
   * negative degrees = reverse. Returns the first error.
   */
  SuperBitError stepperDual(float degrees1, float degrees2);

  /** Cooperative scheduler: call often (e.g. in loop()); stops finished stepper moves. */
  void update();

  // ---- digital sensor modules (port numbering of the board, see SuperBitPort) -------------
  // Value-returning calls give false / -1 on an error and store it in lastError().

  /**
   * HC-SR04 style ultrasonic module: trigger = first pin (output), echo = second pin (input).
   * Returns the distance in cm (up to about 500) or -1 on error (Timeout = no echo).
   * Check the echo level: 5 V modules can damage the 3.3 V ESP32 input (docs/hardware.md).
   */
  int32_t ultrasonicCm(SuperBitPort port);
  /**
   * DHT11 temperature and humidity sensor on the first pin of the port (needs an output capable
   * GPIO). One call reads humidity and temperature together; the sensor needs about 1 s
   * between reads. Errors: Timeout (no or truncated answer), Checksum.
   */
  SuperBitError readDht11(SuperBitPort port, Dht11Reading& out);
  /** Infrared obstacle sensor on the first pin of the port: true = obstacle (pin LOW). */
  bool irObstacle(SuperBitPort port);
  /** PIR motion sensor: true = motion (pin HIGH). */
  bool pirMotion(SuperBitPort port);
  /** Collision sensor: true = hit (pin HIGH). */
  bool collisionHit(SuperBitPort port);
  /** Push button: true = pressed (pin LOW). */
  bool buttonPressed(SuperBitPort port);
  /**
   * Vibration sensor: calls `callback` on every falling edge of the first pin. The callback
   * runs in interrupt context: keep it short and mark it IRAM_ATTR. One callback per port;
   * registering again replaces the old one.
   */
  SuperBitError onVibration(SuperBitPort port, void (*callback)());
  /** Removes the vibration callback of a port. */
  SuperBitError offVibration(SuperBitPort port);

  // ---- PWM modules -------------------------------------------------------------------------

  /**
   * Vibration motor module on the first pin of the port (output capable GPIO), speed 0..1023.
   * PWM at 1 kHz (the micro:bit used 50 Hz, which made motors hum).
   */
  SuperBitError vibrationMotor(SuperBitPort port, uint16_t speed);
  /**
   * RGB module on micro:bit pins P13 (red), P14 (green) and P12 (blue), 0..255 each, PWM at
   * 1 kHz. P12 is shared with the RGB LEDs on the board: returns PinInUse while they own it.
   */
  SuperBitError rgbModule(uint8_t red, uint8_t green, uint8_t blue);
  /** RGB module with one of the eight basic colours (each channel fully on or off). */
  SuperBitError rgbModuleColor(SuperBitColor color);
  /** Stops the RGB module, releases its pins and P12. */
  SuperBitError releaseRgbModule();

  // ---- analog sensor modules (ports 1..4 only; the rocker needs P1P2 or P0P3) ---------------

  /** Light level 0..1023, larger = brighter (the module output falls with light, see porting notes). */
  int16_t lightLevel(SuperBitPort port);
  /** Sound level 0..1023. */
  int16_t soundLevel(SuperBitPort port);
  /** Potentiometer position 0..1023. */
  int16_t potentiometer(SuperBitPort port);
  /** Joystick direction on PORT_P1P2 or PORT_P0P3 (x = first pin, y = second pin). */
  SuperBitRocker rocker(SuperBitPort port);

  // ---- buzzer and melodies --------------------------------------------------------------
  // The passive buzzer sits on micro:bit pin P0 (jumper on the board). Melodies are
  // non-blocking: update() advances them, so call it often (e.g. in loop()).

  /** Moves the buzzer to the first pin of a sensor port (original BuzzerPin()). */
  SuperBitError setBuzzerPort(SuperBitPort port);
  /** Plays a constant tone of `hz` (1..20000) until buzzerOff(); 0 switches off. */
  SuperBitError buzzerOn(uint16_t hz);
  /** Silences the buzzer and stops a running melody. */
  SuperBitError buzzerOff();
  /** Starts a melody and returns at once; update() plays it. A running melody is replaced. */
  SuperBitError playMelody(SuperBitMelody melody);
  /** Plays a melody and waits until it is finished. */
  SuperBitError playMelodyBlocking(SuperBitMelody melody);
  /** Stops a running melody and silences the buzzer. */
  void stopMelody();
  /** True while a melody is playing. */
  bool isPlayingMelody() const { return _melody.playing; }

  /** The four RGB LEDs (micro:bit pin P12). Set colours, then call show(). */
  SuperBit_Rgb& rgb();

  /** Servo handle for S1..S8; nullptr for other numbers. Valid before begin(). */
  SuperBit_Servo* getServo(uint8_t n);

  /** Runs two motors one after the other (speed -255..255 each); returns the first error. */
  SuperBitError runMotors(uint8_t m1, int16_t s1, uint8_t m2, int16_t s2);

  /** Switches all DC motor channels (PCA9685 8..15) off; servo channels stay untouched. */
  SuperBitError stopAllMotors();

  /** Switches one PCA9685 channel (0..15) off. */
  SuperBitError channelOff(uint8_t ch);

  /** Raw PWM: duty 0..4095 counts; values above 4095 mean "fully on". */
  SuperBitError setPWM(uint8_t ch, uint16_t value);
  /** Channel permanently high or low. */
  SuperBitError setPin(uint8_t ch, bool on);
  /** Raw ON/OFF counter pair of a channel. */
  SuperBitError setPWMRaw(uint8_t ch, uint16_t on, uint16_t off);

 private:
  friend class SuperBit_DCMotor;
  friend class SuperBit_Servo;
  friend class SuperBit_Stepper;
  friend class SuperBit_Rgb;

  /** Remembers `e` as last error when it is not Ok and passes it through. */
  SuperBitError note(SuperBitError e);
  /** Reads a sensor pin pair; records the error and returns it. */
  SuperBitError resolvePort(SuperBitPort port, SuperBitPinNeed first, SuperBitPinNeed second,
                            int& gpioFirst, int& gpioSecond);
  /** Reads an analog port (1..4) as 10 bit value, -1 on error. */
  int16_t readAnalog10(SuperBitPort port);
  /** Reads a 10 bit analog value from `gpio` (ESP32 millivolts scaled to 0..1023). */
  static int16_t analog10(int gpio);
  /** Shared body of the digital predicates: input mode, level read, errors -> false. */
  bool readDigital(SuperBitPort port, uint8_t pullMode, uint8_t activeLevel);

  /** Starts the next phase (note sound or gap) of the running melody; ends it when done. */
  void melodyEnterPhase();
  /** Advances the melody according to the clock. */
  void updateMelody();

  /** Who currently owns micro:bit pin P12 (shared by the RGB LEDs and the RGB module). */
  enum P12Owner : uint8_t { P12_FREE, P12_RGB_MODULE, P12_STRIP };
  /** Claims P12 for `who`; PinInUse when the other user holds it. */
  SuperBitError claimP12(P12Owner who);

  /** Makes sure PWM slot `slot` drives `gpio` at `freqHz` / `bits`; (re)attaches when needed. */
  SuperBitError pwmEnsure(uint8_t slot, int gpio, uint32_t freqHz, uint8_t bits);
  /** Detaches PWM slot `slot` if it is in use. */
  void pwmRelease(uint8_t slot);

  /** True when a running stepper owns one of the channels first .. first + count - 1. */
  bool channelsBusy(uint8_t first, uint8_t count) const;
  /** Writes a channel group after checking begin() and stepper ownership; records errors. */
  SuperBitError writeGroup(uint8_t first, const SuperBitPwm* values, uint8_t count);
  /** Sends a servo pulse of `us` microseconds on channel `index` (checks the PWM frequency). */
  SuperBitError servoPulse(uint8_t index, float us);
  /** Drives DC motor `index` (0..3) with signed duty -4095..4095. */
  SuperBitError motorDrive(uint8_t index, int16_t duty);

  Pca9685 _pca;
  SuperBitPins _pins;
  bool _begun = false;
  SuperBitError _lastError = SuperBitError::Ok;
  SuperBit_DCMotor _motors[4];
  SuperBit_Servo _servos[8];
  SuperBit_Stepper _steppers[2];
  SuperBit_Rgb _rgb;
  uint8_t _buzzerMicrobitPin = 0;  ///< micro:bit pin of the buzzer, P0 by default

  /** State of the melody sequencer. */
  struct MelodyState {
    const SuperBitNote* notes = nullptr;
    uint16_t count = 0;
    uint16_t phase = 0;      ///< next phase: 2 * note = sound, 2 * note + 1 = gap
    uint32_t deadline = 0;   ///< millis() value at which the current phase ends
    int gpio = -1;           ///< buzzer pin while playing
    bool playing = false;
  } _melody;

  P12Owner _p12Owner = P12_FREE;
  // GPIO attached to each PWM slot (-1 = free): slots 0..5 vibration motor per port,
  // 6..8 RGB module red/green/blue (P13/P14/P12), 9 buzzer.
  int8_t _pwmGpio[10] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
  int8_t _vibrationGpio[6] = {-1, -1, -1, -1, -1, -1};  ///< GPIO with an attached callback per port
};

#endif
