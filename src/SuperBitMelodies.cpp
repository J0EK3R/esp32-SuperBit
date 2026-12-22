/*
 * SuperBitMelodies.cpp - note tables of the 19 built-in melodies.
 *
 * Own transcriptions of public domain works and original jingles, MIT licensed together
 * with the library. Nothing here is copied from the micro:bit melody tables. The classical
 * pieces are short, simplified main phrases and not note-exact scores (docs/melodies.md).
 * Frequencies are equal tempered (A4 = 440 Hz) rounded to whole Hz.
 */
#include "SuperBitMelodies.h"

#include <stddef.h>

namespace {
// Beethoven, Symphony No. 5, opening motif (public domain)
const SuperBitNote kDadadadum[] = {
    {0, 150}, {392, 150}, {392, 150}, {392, 150}, {311, 900}, {0, 250}, {349, 150}, {349, 150},
    {349, 150}, {294, 1200},
};

// Scott Joplin, The Entertainer, opening phrase (public domain)
const SuperBitNote kEntertainer[] = {
    {294, 110}, {311, 110}, {330, 110}, {523, 420}, {330, 110}, {523, 420}, {330, 110},
    {523, 640}, {0, 100}, {523, 110}, {587, 110}, {622, 110}, {659, 110}, {523, 110},
    {587, 110}, {659, 220}, {494, 110}, {587, 220}, {523, 640},
};

// J. S. Bach, Prelude in C major BWV 846, bars 1-6 (public domain)
const SuperBitNote kPrelude[] = {
    {262, 125}, {330, 125}, {392, 125}, {523, 125}, {659, 125}, {392, 125}, {523, 125},
    {659, 125}, {262, 125}, {294, 125}, {440, 125}, {587, 125}, {698, 125}, {440, 125},
    {587, 125}, {698, 125}, {247, 125}, {294, 125}, {392, 125}, {587, 125}, {698, 125},
    {392, 125}, {587, 125}, {698, 125}, {262, 125}, {330, 125}, {392, 125}, {523, 125},
    {659, 125}, {392, 125}, {523, 125}, {659, 125}, {262, 125}, {330, 125}, {440, 125},
    {659, 125}, {880, 125}, {440, 125}, {659, 125}, {880, 125}, {262, 125}, {294, 125},
    {370, 125}, {440, 125}, {587, 125}, {370, 125}, {440, 125}, {587, 125}, {262, 900},
};

// Beethoven, Ode to Joy (Symphony No. 9, finale), theme (public domain)
const SuperBitNote kOde[] = {
    {330, 400}, {330, 400}, {349, 400}, {392, 400}, {392, 400}, {349, 400}, {330, 400},
    {294, 400}, {262, 400}, {262, 400}, {294, 400}, {330, 400}, {330, 600}, {294, 200},
    {294, 800}, {330, 400}, {330, 400}, {349, 400}, {392, 400}, {392, 400}, {349, 400},
    {330, 400}, {294, 400}, {262, 400}, {262, 400}, {294, 400}, {330, 400}, {294, 600},
    {262, 200}, {262, 800},
};

// original jingle
const SuperBitNote kRingtone[] = {
    {659, 100}, {0, 40}, {659, 100}, {0, 40}, {659, 100}, {0, 160}, {523, 100}, {0, 40},
    {523, 100}, {0, 40}, {523, 100}, {0, 160}, {659, 100}, {0, 40}, {659, 100}, {0, 40},
    {659, 100},
};

// original jingle
const SuperBitNote kFunk[] = {
    {165, 120}, {0, 60}, {165, 120}, {196, 120}, {0, 60}, {220, 120}, {233, 120}, {220, 120},
    {196, 240}, {0, 120}, {165, 120}, {0, 60}, {165, 120}, {196, 120}, {0, 60}, {147, 120},
    {165, 360},
};

// original jingle (12-bar blues turnaround in C)
const SuperBitNote kBlues[] = {
    {262, 220}, {330, 220}, {392, 220}, {440, 220}, {466, 220}, {440, 220}, {392, 220},
    {330, 220}, {262, 220}, {330, 220}, {392, 220}, {440, 220}, {466, 220}, {440, 220},
    {392, 440}, {0, 110}, {392, 110}, {262, 660},
};

// Happy Birthday to You (melody public domain, ruled by a US court in 2016)
const SuperBitNote kBirthday[] = {
    {392, 250}, {392, 125}, {440, 500}, {392, 500}, {523, 500}, {494, 1000}, {392, 250},
    {392, 125}, {440, 500}, {392, 500}, {587, 500}, {523, 1000}, {392, 250}, {392, 125},
    {784, 500}, {659, 500}, {523, 500}, {494, 500}, {440, 1000}, {698, 250}, {698, 125},
    {659, 500}, {523, 500}, {587, 500}, {523, 1200},
};

// Wagner, Bridal Chorus from Lohengrin, simplified opening (public domain)
const SuperBitNote kWedding[] = {
    {262, 250}, {349, 500}, {349, 250}, {349, 500}, {349, 250}, {392, 500}, {349, 250},
    {330, 500}, {349, 750}, {0, 200}, {262, 250}, {349, 500}, {349, 250}, {349, 500},
    {349, 250}, {392, 500}, {440, 250}, {466, 1000},
};

// Chopin, Funeral March (Piano Sonata No. 2), simplified opening (public domain)
const SuperBitNote kFuneral[] = {
    {233, 600}, {233, 300}, {233, 300}, {233, 600}, {233, 300}, {233, 300}, {277, 900},
    {233, 300}, {233, 600}, {220, 300}, {233, 1200},
};

// original jingle
const SuperBitNote kPunchline[] = {
    {262, 120}, {330, 120}, {392, 120}, {523, 120}, {0, 200}, {392, 120}, {523, 480},
};

// original jingle
const SuperBitNote kBaddy[] = {
    {330, 250}, {311, 250}, {294, 250}, {277, 250}, {262, 500}, {0, 100}, {262, 150},
    {262, 150}, {262, 500},
};

// original jingle
const SuperBitNote kChase[] = {
    {440, 100}, {440, 100}, {523, 100}, {440, 100}, {659, 100}, {440, 100}, {523, 100},
    {440, 100}, {440, 100}, {440, 100}, {523, 100}, {440, 100}, {466, 100}, {494, 100},
    {523, 200},
};

// original jingle
const SuperBitNote kBaDing[] = {
    {988, 100}, {0, 20}, {1319, 600},
};

// original jingle (sad trombone)
const SuperBitNote kWawawawaa[] = {
    {330, 300}, {311, 300}, {294, 300}, {277, 250}, {262, 250}, {247, 250}, {233, 900},
};

// original jingle
const SuperBitNote kJumpUp[] = {
    {262, 60}, {294, 60}, {330, 60}, {392, 60}, {523, 60}, {659, 120},
};

// original jingle
const SuperBitNote kJumpDown[] = {
    {659, 60}, {523, 60}, {392, 60}, {330, 60}, {294, 60}, {262, 120},
};

// original jingle
const SuperBitNote kPowerUp[] = {
    {392, 80}, {523, 80}, {659, 80}, {784, 80}, {659, 80}, {784, 80}, {1047, 80}, {1319, 200},
};

// original jingle
const SuperBitNote kPowerDown[] = {
    {1319, 80}, {1047, 80}, {784, 80}, {659, 80}, {784, 80}, {659, 80}, {523, 80}, {392, 200},
};

/** One table entry; index = SuperBitMelody value. */
struct Entry {
  const SuperBitNote* notes;
  uint16_t count;
};

#define SUPERBIT_ENTRY(table) {table, (uint16_t)(sizeof(table) / sizeof(table[0]))}

// Same order as the SuperBitMelody enum.
const Entry kTable[] = {
    SUPERBIT_ENTRY(kDadadadum),
    SUPERBIT_ENTRY(kEntertainer),
    SUPERBIT_ENTRY(kPrelude),
    SUPERBIT_ENTRY(kOde),
    SUPERBIT_ENTRY(kRingtone),
    SUPERBIT_ENTRY(kFunk),
    SUPERBIT_ENTRY(kBlues),
    SUPERBIT_ENTRY(kBirthday),
    SUPERBIT_ENTRY(kWedding),
    SUPERBIT_ENTRY(kFuneral),
    SUPERBIT_ENTRY(kPunchline),
    SUPERBIT_ENTRY(kBaddy),
    SUPERBIT_ENTRY(kChase),
    SUPERBIT_ENTRY(kBaDing),
    SUPERBIT_ENTRY(kWawawawaa),
    SUPERBIT_ENTRY(kJumpUp),
    SUPERBIT_ENTRY(kJumpDown),
    SUPERBIT_ENTRY(kPowerUp),
    SUPERBIT_ENTRY(kPowerDown),
};
}  // namespace

const SuperBitNote* superbitMelody(SuperBitMelody melody, uint16_t& count) {
  if ((unsigned)melody >= sizeof(kTable) / sizeof(kTable[0])) {
    count = 0;
    return nullptr;
  }
  count = kTable[melody].count;
  return kTable[melody].notes;
}
