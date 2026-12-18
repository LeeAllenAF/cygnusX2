---
title: Notes, scales and keys
description: Pitch as names, MIDI numbers and frequencies; intervals and how they sound; the major and minor scales, the seven modes, pentatonic and blues scales; keys and how near each is to another. Read when you need a note's number or frequency, a scale's notes, or which key to move to.
section: theory
kind: reference
tags: [pitch, midi, frequency, intervals, scales, modes, keys]
status: current
updated: 2026-12-18
---

# Notes, scales and keys

## Notes, numbers and frequencies

Twelve notes repeat in every octave: C, C#/Db, D, D#/Eb, E, F, F#/Gb, G, G#/Ab, A, A#/Bb, B. Each step is a **semitone**.
An octave up doubles the frequency.

- **MIDI note number** n: C4 (middle C) is 60, A4 is 69. Add 12 for each octave up. [standard]
- **Frequency** of note n, in equal temperament with A4 at 440 Hz: f = 440 × 2^((n − 69) / 12). [standard]
- **One semitone** is a ratio of 1.0595; **one cent** is a hundredth of a semitone. Two sounds a few cents apart beat against
  each other, which is the shimmer of detuned oscillators ([synthesis](../sound-design/synthesis.md)). [inferred]

| Note | MIDI | Hz | | Note | MIDI | Hz |
|---|---|---|---|---|---|---|
| A0 (lowest piano key) | 21 | 27.5 | | C4 (middle C) | 60 | 261.6 |
| E1 (lowest bass guitar string) | 28 | 41.2 | | A4 | 69 | 440 |
| A1 | 33 | 55.0 | | C5 | 72 | 523.3 |
| C2 | 36 | 65.4 | | A5 | 81 | 880 |
| E2 (lowest guitar string) | 40 | 82.4 | | C6 | 84 | 1046.5 |
| A2 | 45 | 110 | | C7 | 96 | 2093 |
| C3 | 48 | 130.8 | | C8 (highest piano key) | 108 | 4186 |

A sound's **pitch** is usually its lowest partial, the fundamental. Its **timbre** is the partials above it. A bass note at
41 Hz is heard on a phone speaker that gives nothing below 100 Hz because its partials at 82, 123 and 164 Hz are there and the
ear fills in the fundamental. That is why a sub bass needs some overtones ([the low end](../mixing/low-end.md)). [study]

## Intervals

| Semitones | Name | How it is commonly heard |
|---|---|---|
| 0 | unison | one sound |
| 1 | minor second | sharp clash, tension; film menace |
| 2 | major second | mild rub; a step in a melody |
| 3 | minor third | the minor colour: darker, inward |
| 4 | major third | the major colour: bright, open |
| 5 | perfect fourth | open, a little unresolved |
| 6 | tritone | unstable, wants to move; the pull in a dominant seventh |
| 7 | perfect fifth | open, strong, neither major nor minor (a "power chord") |
| 8 | minor sixth | bittersweet; falls well to the fifth |
| 9 | major sixth | warm, sweet |
| 10 | minor seventh | soft tension; blues and funk |
| 11 | major seventh | dreamy tension, a step below home |
| 12 | octave | the same note, higher |

Intervals above the octave are named on: 14 is a ninth, 17 an eleventh, 21 a thirteenth. Low down, close intervals turn to
mud: a third below about C3 (130 Hz) blurs, because the ear cannot part notes that close at low frequencies. Keep the bass to
roots, fifths and octaves, and put thirds higher. [study] The critical band behind this is on
[frequency and EQ](../mixing/frequency-and-eq.md#masking).

## Scales

Written as steps (W whole tone, H semitone) and as degrees from the root.

| Scale | Steps | Degrees | In C |
|---|---|---|---|
| Major (Ionian) | W W H W W W H | 1 2 3 4 5 6 7 | C D E F G A B |
| Natural minor (Aeolian) | W H W W H W W | 1 2 b3 4 5 b6 b7 | C D Eb F G Ab Bb |
| Harmonic minor | W H W W H 3H H | 1 2 b3 4 5 b6 7 | C D Eb F G Ab B |
| Melodic minor (rising) | W H W W W W H | 1 2 b3 4 5 6 7 | C D Eb F G A B |
| Major pentatonic | | 1 2 3 5 6 | C D E G A |
| Minor pentatonic | | 1 b3 4 5 b7 | C Eb F G Bb |
| Blues | | 1 b3 4 b5 5 b7 | C Eb F Gb G Bb |
| Chromatic | all H | all twelve | |
| Whole tone | all W | 1 2 3 #4 #5 b7 | C D E F# G# A# |

Pentatonic scales have no semitones, so no note in them clashes hard against another: almost any order sounds sure of itself.
That makes them the safest first choice for an improvised line over unknown chords.

## Modes

The seven modes of the major scale, brightest to darkest. Each differs from its neighbour by one note, so they are also the
easiest way to change colour without changing key.

| Mode | Degrees | What sets it apart | Heard in |
|---|---|---|---|
| Lydian | 1 2 3 #4 5 6 7 | the raised fourth: floating, wonder | film scores, dream pop |
| Ionian (major) | 1 2 3 4 5 6 7 | | most pop |
| Mixolydian | 1 2 3 4 5 6 b7 | major with a flat seventh: bluesy, rocking | rock, funk, folk |
| Dorian | 1 2 b3 4 5 6 b7 | minor with a raised sixth: hopeful minor | funk, soul, house, folk |
| Aeolian (natural minor) | 1 2 b3 4 5 b6 b7 | | most minor pop and electronic music |
| Phrygian | 1 b2 b3 4 5 b6 b7 | the flat second: dark, Spanish, metal | flamenco, metal, dark techno |
| Locrian | 1 b2 b3 4 b5 b6 b7 | no perfect fifth: unstable | rare; short passages |

To hear a mode as a mode and not as its parent major key, keep its root in the bass and let its own note (the #4 of Lydian,
the 6 of Dorian) fall on strong beats.

## Keys

A **key** is a scale with one note heard as home, the **tonic**. A major key and the minor key three semitones below it
share all their notes: C major and A minor are **relative** keys. C major and C minor share a tonic and are **parallel**.

The **circle of fifths** puts keys a fifth apart side by side, each one sharp more (going up) or one flat more (going down):

```
C  G  D  A  E  B  F#/Gb  Db  Ab  Eb  Bb  F  (C)
Am Em Bm F#m C#m G#m D#m/Ebm Bbm Fm Cm Gm Dm  (Am)
```

| Move to | How near | How it feels |
|---|---|---|
| The relative major or minor | shares every note | a change of mood, not of place |
| One step round the circle (the key of IV or V) | one note differs | smooth; the classic first move away |
| The parallel key | three notes differ | same home, light turned on or off; the source of borrowed chords ([chords](chords.md#borrowed-chords)) |
| Up a semitone or a whole tone | many notes differ | the "truck driver's" lift for a last chorus: a jolt of energy, used in pop since the 1950s |
| A third away (C to E or Ab) | two or three notes differ, one shared | cinematic, a sudden new light |

## Tuning

Equal temperament, where every semitone is the same, is the default of every synth and of CygnusX2. Its thirds are about
14 cents wider than the pure 5:4 of the harmonic series; most listeners raised on it do not hear that as wrong. [standard]
A pad with long held chords can sound calmer in just intonation, and some traditions (Arabic maqam, Indian raga, gamelan) use
intervals that equal temperament does not have at all. CygnusX2 does not yet tune any other way.
