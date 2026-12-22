/*
 * SuperBitBuzzer.cpp - passive buzzer: constant tones and the non-blocking melody sequencer.
 *
 * Ported in behaviour from `Music()` / `BuzzerPin()` of the Yahboom MakeCode drivers (MIT,
 * Copyright (C) 2010-2019 Shenzhen Yahboom Tech). The melodies themselves are new (see
 * SuperBitMelodies.cpp). The buzzer owns the LEDC timer settings 2 kHz / 10 bit; PWM modules
 * use other resolutions so a tone never retunes them (see SuperBitCompat.h).
 */
#include "SuperBit.h"

namespace {
const uint8_t kSlotBuzzer = 9;
const uint32_t kBuzzerAttachHz = 2000;  // start frequency, the tone calls retune it
const uint8_t kBuzzerBits = 10;         // the core's ledcWriteTone() uses 10 bit anyway
const uint16_t kMaxToneHz = 20000;
const uint16_t kMaxGapMs = 10;          // silence at the end of every note
}  // namespace

SuperBitError SuperBit::setBuzzerPort(SuperBitPort port) {
  uint8_t first = 0, second = 0;
  if (!SuperBitPins::portPins(port, first, second)) return note(SuperBitError::InvalidPort);
  int gpio = -1;
  SuperBitError e = note(_pins.resolvePin(first, SuperBitPinNeed::Output, gpio));
  if (e != SuperBitError::Ok) return e;
  buzzerOff();  // release the old pin before the buzzer moves
  _buzzerMicrobitPin = first;
  return SuperBitError::Ok;
}

SuperBitError SuperBit::buzzerOn(uint16_t hz) {
  if (hz == 0) return buzzerOff();
  if (hz > kMaxToneHz) return note(SuperBitError::InvalidArgument);
  stopMelody();
  int gpio = -1;
  SuperBitError e = note(_pins.resolvePin(_buzzerMicrobitPin, SuperBitPinNeed::Output, gpio));
  if (e != SuperBitError::Ok) return e;
  e = pwmEnsure(kSlotBuzzer, gpio, kBuzzerAttachHz, kBuzzerBits);
  if (e != SuperBitError::Ok) return e;
  superbit_compat::pwmTone(gpio, hz);
  return SuperBitError::Ok;
}

SuperBitError SuperBit::buzzerOff() {
  _melody.playing = false;
  if (_pwmGpio[kSlotBuzzer] >= 0) {
    superbit_compat::pwmTone(_pwmGpio[kSlotBuzzer], 0);  // duty 0 first: no click on detach
    pwmRelease(kSlotBuzzer);
  }
  return SuperBitError::Ok;
}

void SuperBit::stopMelody() {
  if (_melody.playing) buzzerOff();
}

SuperBitError SuperBit::playMelody(SuperBitMelody melody) {
  uint16_t count = 0;
  const SuperBitNote* notes = melody < MELODY_COUNT ? superbitMelody(melody, count) : nullptr;
  if (notes == nullptr) return note(SuperBitError::InvalidArgument);
  int gpio = -1;
  SuperBitError e = note(_pins.resolvePin(_buzzerMicrobitPin, SuperBitPinNeed::Output, gpio));
  if (e != SuperBitError::Ok) return e;
  e = pwmEnsure(kSlotBuzzer, gpio, kBuzzerAttachHz, kBuzzerBits);
  if (e != SuperBitError::Ok) return e;
  _melody.notes = notes;
  _melody.count = count;
  _melody.phase = 0;
  _melody.gpio = gpio;
  _melody.deadline = (uint32_t)millis();  // the timeline starts now and then runs without drift
  _melody.playing = true;
  melodyEnterPhase();
  return SuperBitError::Ok;
}

SuperBitError SuperBit::playMelodyBlocking(SuperBitMelody melody) {
  SuperBitError e = playMelody(melody);
  while (e == SuperBitError::Ok && _melody.playing) {
    update();
    delay(1);
  }
  return e;
}

void SuperBit::melodyEnterPhase() {
  // Skips phases without duration (e.g. no gap after a rest) until a real one starts.
  while (_melody.playing) {
    if (_melody.phase >= 2 * _melody.count) {  // all notes done
      buzzerOff();
      return;
    }
    const SuperBitNote& n = _melody.notes[_melody.phase / 2];
    const bool soundPhase = (_melody.phase % 2) == 0;
    const uint16_t gap = n.hz == 0 ? 0 : (n.ms / 8 < kMaxGapMs ? n.ms / 8 : kMaxGapMs);
    const uint16_t duration = soundPhase ? n.ms - gap : gap;
    superbit_compat::pwmTone(_melody.gpio, soundPhase ? n.hz : 0);
    _melody.phase++;
    if (duration > 0) {
      _melody.deadline += duration;
      return;
    }
  }
}

void SuperBit::updateMelody() {
  // Wrap-safe; a late call plays catch-up phases one after the other.
  while (_melody.playing && (int32_t)((uint32_t)millis() - _melody.deadline) >= 0) melodyEnterPhase();
}
