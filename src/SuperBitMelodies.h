/*
 * SuperBitMelodies.h - note tables of the 19 built-in melodies (flash resident).
 *
 * The tunes are NOT copied from the micro:bit: the well-known classical pieces are the
 * library's own short transcriptions of public domain works, the other tunes are original
 * jingles written for this library (MIT). See docs/melodies.md for the origin of each tune.
 */
#ifndef SUPERBIT_MELODIES_H
#define SUPERBIT_MELODIES_H

#include <stdint.h>

#include "SuperBitTypes.h"

/** One note: frequency in Hz (0 = rest) and total duration in milliseconds. */
struct SuperBitNote {
  uint16_t hz;
  uint16_t ms;
};

/**
 * Looks up the note table of a melody. Returns nullptr (and count 0) for an unknown value.
 * The table lives in flash and must not be modified.
 */
const SuperBitNote* superbitMelody(SuperBitMelody melody, uint16_t& count);

#endif
