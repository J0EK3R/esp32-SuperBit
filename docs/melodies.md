# Melodies: origin and licence

The MakeCode `Music()` block of the original Super:bit drivers plays the 20 built-in melodies of the
micro:bit (`Dadadadum` ... `PowerDown`). **This library does not copy the micro:bit note tables.**
Every melody in `src/SuperBitMelodies.cpp` is one of

- an **own transcription** of the main phrase of a public domain work (simplified, a few dozen notes), or
- an **original jingle** written for this library with the intended character of the micro:bit tune.

All note data is licensed under the library's MIT licence. Because the tunes are written independently
they are **not note-identical** to the micro:bit melodies; this is a documented deviation.

The **Nyan Cat theme** (`MELODY_NYAN` in the original) is a copyrighted tune and is **not included**:
19 of the 20 original melodies are available.

The transcriptions are short and simplified. They were written from the well known melodies, not
checked against a printed score and not heard on the board; expect small differences from the
originals. No hardware validation was possible (see [testing.md](testing.md)).

| `SuperBitMelody` | Kind | Source work / description | Licence |
|---|---|---|---|
| `MELODY_DADADADUM` | own transcription | Beethoven, Symphony No. 5, opening motif (composer died 1827) | public domain work, MIT notes |
| `MELODY_ENTERTAINER` | own transcription | Scott Joplin, *The Entertainer* (1902), opening phrase | public domain work, MIT notes |
| `MELODY_PRELUDE` | own transcription | J. S. Bach, Prelude in C major BWV 846, bars 1-6 as arpeggios | public domain work, MIT notes |
| `MELODY_ODE` | own transcription | Beethoven, *Ode to Joy* (Symphony No. 9), theme (two phrases) | public domain work, MIT notes |
| `MELODY_RINGTONE` | original jingle | three-note repeated alert pattern | MIT, own work |
| `MELODY_FUNK` | original jingle | syncopated bass riff in E | MIT, own work |
| `MELODY_BLUES` | original jingle | blues turnaround riff in C | MIT, own work |
| `MELODY_BIRTHDAY` | own transcription | *Happy Birthday to You*, melody (a US court ruled in 2016 that the song is not protected) | public domain, MIT notes |
| `MELODY_WEDDING` | own transcription | Wagner, Bridal Chorus from *Lohengrin*, simplified opening (composer died 1883) | public domain work, MIT notes |
| `MELODY_FUNERAL` | own transcription | Chopin, Funeral March from Piano Sonata No. 2, simplified opening (composer died 1849) | public domain work, MIT notes |
| `MELODY_PUNCHLINE` | original jingle | rising arpeggio, pause, final note | MIT, own work |
| `MELODY_BADDY` | original jingle | descending chromatic villain motif | MIT, own work |
| `MELODY_CHASE` | original jingle | fast repeated pursuit figure | MIT, own work |
| `MELODY_BA_DING` | original jingle | two note "ba-ding" | MIT, own work |
| `MELODY_WAWAWAWAA` | original jingle | descending chromatic "sad trombone" | MIT, own work |
| `MELODY_JUMP_UP` | original jingle | short rising arpeggio | MIT, own work |
| `MELODY_JUMP_DOWN` | original jingle | short falling arpeggio | MIT, own work |
| `MELODY_POWER_UP` | original jingle | rising arpeggio with repeat | MIT, own work |
| `MELODY_POWER_DOWN` | original jingle | falling arpeggio with repeat | MIT, own work |

If exact micro:bit parity is wanted later, first check the licence of the MakeCode packages that
contain those tables (`pxt-common-packages`, `pxt-microbit`), then add the attribution they require.
