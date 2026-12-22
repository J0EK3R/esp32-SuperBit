/*
 * test_buzzer.cpp - melody sequencing at fake time, tone control and the melody tables.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "test_main.h"

using fake::LedcEvent;

/** Frequency of the most recent tone call, -1 when none. */
static long lastTone() {
  for (size_t i = fake::ledcLog.size(); i-- > 0;)
    if (fake::ledcLog[i].kind == LedcEvent::Tone) return fake::ledcLog[i].a;
  return -1;
}

static void startBoard(SuperBit& sb) {
  sb.setPins(SuperBitPins::mPython());  // P0 = GPIO33
  CHECK(sb.begin(50) == SuperBitError::Ok);
}

/** Advances the fake clock by `ms` and lets the sequencer run. */
static void advance(SuperBit& sb, uint32_t ms) {
  fake::nowUs += ms * 1000UL;
  sb.update();
}

TEST(buzzer_tone_on_off) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.buzzerOn(440) == SuperBitError::Ok);
  CHECK_EQ(fake::ledcLog[0].kind, LedcEvent::Attach);
  CHECK_EQ(fake::ledcLog[0].pin, 33);  // micro:bit P0 on the mPython board
  CHECK_EQ(fake::ledcLog[0].a, 2000);
  CHECK_EQ(fake::ledcLog[0].b, 10);    // the buzzer's own resolution
  CHECK_EQ(lastTone(), 440);
  CHECK(sb.buzzerOn(880) == SuperBitError::Ok);
  CHECK_EQ(lastTone(), 880);
  CHECK(sb.buzzerOff() == SuperBitError::Ok);
  CHECK_EQ(lastTone(), 0);
  CHECK_EQ(fake::ledcLog.back().kind, LedcEvent::Detach);
  CHECK(sb.buzzerOn(30000) == SuperBitError::InvalidArgument);
}

TEST(buzzer_port_and_errors) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.setBuzzerPort(PORT_P1P2) == SuperBitError::Ok);  // GPIO32
  sb.buzzerOn(440);
  CHECK_EQ(fake::ledcLog[0].pin, 32);
  CHECK(sb.setBuzzerPort(PORT_P4P6) == SuperBitError::PinNotOutput);  // GPIO39 input only
  CHECK(sb.setBuzzerPort((SuperBitPort)0) == SuperBitError::InvalidPort);
  SuperBit bare;  // no pin table
  CHECK(bare.buzzerOn(440) == SuperBitError::PinUnavailable);
  CHECK(bare.playMelody(MELODY_ODE) == SuperBitError::PinUnavailable);
  CHECK(sb.playMelody(MELODY_COUNT) == SuperBitError::InvalidArgument);
  CHECK(sb.playMelody((SuperBitMelody)200) == SuperBitError::InvalidArgument);
}

TEST(buzzer_melody_sequence_at_fake_time) {
  SuperBit sb;
  startBoard(sb);
  CHECK(sb.playMelody(MELODY_ODE) == SuperBitError::Ok);
  CHECK(sb.isPlayingMelody());
  CHECK_EQ(lastTone(), 330);  // E4, 400 ms: 390 ms sound + 10 ms gap
  advance(sb, 389);
  CHECK_EQ(lastTone(), 330);
  advance(sb, 1);  // 390 ms: the gap starts
  CHECK_EQ(lastTone(), 0);
  advance(sb, 9);
  CHECK_EQ(lastTone(), 0);
  advance(sb, 1);  // 400 ms: second E4
  CHECK_EQ(lastTone(), 330);
  advance(sb, 400);  // 800 ms: F4
  CHECK_EQ(lastTone(), 349);
  advance(sb, 400);  // 1200 ms: G4
  CHECK_EQ(lastTone(), 392);
}

TEST(buzzer_rest_has_no_gap_and_is_silent) {
  SuperBit sb;
  startBoard(sb);
  sb.playMelody(MELODY_DADADADUM);  // starts with a 150 ms rest, then G4
  CHECK_EQ(lastTone(), 0);
  advance(sb, 149);
  CHECK_EQ(lastTone(), 0);
  advance(sb, 1);
  CHECK_EQ(lastTone(), 392);
}

TEST(buzzer_melody_end_silences_and_detaches) {
  SuperBit sb;
  startBoard(sb);
  sb.playMelody(MELODY_BA_DING);  // B5 100, rest 20, E6 600
  advance(sb, 719);
  CHECK(sb.isPlayingMelody());
  advance(sb, 1);
  CHECK(!sb.isPlayingMelody());
  CHECK_EQ(lastTone(), 0);
  CHECK_EQ(fake::ledcLog.back().kind, LedcEvent::Detach);
}

TEST(buzzer_stop_melody_and_replace) {
  SuperBit sb;
  startBoard(sb);
  sb.playMelody(MELODY_ODE);
  advance(sb, 100);
  sb.stopMelody();
  CHECK(!sb.isPlayingMelody());
  CHECK_EQ(lastTone(), 0);
  size_t events = fake::ledcLog.size();
  advance(sb, 5000);
  CHECK_EQ(fake::ledcLog.size(), events);  // nothing happens after the stop
  sb.playMelody(MELODY_ODE);
  sb.playMelody(MELODY_JUMP_UP);  // replaces the running one
  CHECK_EQ(lastTone(), 262);      // C4
}

TEST(buzzer_late_update_catches_up) {
  SuperBit sb;
  startBoard(sb);
  sb.playMelody(MELODY_JUMP_UP);  // 6 notes, 420 ms
  advance(sb, 1000);              // update() was not called for a long time
  CHECK(!sb.isPlayingMelody());
}

TEST(buzzer_blocking_play_takes_the_melody_time) {
  SuperBit sb;
  startBoard(sb);
  uint32_t before = fake::nowUs;
  CHECK(sb.playMelodyBlocking(MELODY_JUMP_DOWN) == SuperBitError::Ok);
  uint32_t ms = (fake::nowUs - before) / 1000;
  CHECK(ms >= 420 && ms <= 425);
  CHECK(!sb.isPlayingMelody());
}

TEST(buzzer_melody_survives_millis_wraparound) {
  SuperBit sb;
  startBoard(sb);
  fake::millisOffset = 0xFFFFFFFFu - 100;
  sb.playMelody(MELODY_JUMP_UP);
  advance(sb, 500);
  CHECK(!sb.isPlayingMelody());
}

TEST(buzzer_melody_table_sanity) {
  CHECK_EQ(MELODY_COUNT, 19);  // 20 original tunes minus Nyan
  for (int m = 0; m < MELODY_COUNT; m++) {
    uint16_t count = 0;
    const SuperBitNote* notes = superbitMelody((SuperBitMelody)m, count);
    CHECK(notes != nullptr);
    CHECK(count >= 3);
    uint32_t total = 0;
    for (uint16_t i = 0; i < count; i++) {
      CHECK(notes[i].hz == 0 || (notes[i].hz >= 100 && notes[i].hz <= 5000));
      CHECK(notes[i].ms >= 20 && notes[i].ms <= 3000);
      total += notes[i].ms;
    }
    CHECK(total > 300 && total < 60000);
  }
  uint16_t count = 99;
  CHECK(superbitMelody(MELODY_COUNT, count) == nullptr);
  CHECK_EQ(count, 0);
}
