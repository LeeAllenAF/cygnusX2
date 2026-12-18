---
title: Rhythm and meter
description: Beats, bars and meters, subdivisions and how long each lasts at a tempo, syncopation and how to count it, swing, triplets, polyrhythm and tempo ranges of common styles. Read when you need a note length in milliseconds, a meter, or the names for how a rhythm leans.
section: theory
kind: reference
tags: [rhythm, meter, tempo, swing, syncopation, polyrhythm]
status: current
updated: 2026-12-18
---

# Rhythm and meter

How to use rhythm to make people move is on [groove](../writing/groove.md). This page names the parts and does the arithmetic.

## Beats, bars and meter

- **Tempo** is beats a minute (BPM). A beat lasts 60000 / BPM milliseconds.
- **Meter** groups beats into bars. The top number of a time signature counts beats in a bar, the bottom says which note is
  the beat: 4/4 is four quarter notes, 6/8 is six eighths felt as two beats of three.

| Meter | Felt as | Common in |
|---|---|---|
| 4/4 | 1 2 3 4, strong on 1, a backbeat on 2 and 4 | nearly all pop, rock, hip hop, electronic |
| 3/4 | 1 2 3 | waltz, some folk and ballads |
| 6/8 | 1 2 3 4 5 6, two beats | ballads, folk, some blues and metal |
| 12/8 | four beats of three | slow blues, soul, gospel |
| 5/4, 7/8 | 3+2, 2+2+3 and so on | progressive rock, Balkan music, film |

**Half-time** puts the backbeat on beat 3 instead of 2 and 4, so a track at 140 feels like 70: dubstep, trap and much
drum and bass use it. **Double-time** does the opposite.

## Note lengths

At tempo T, in milliseconds. [inferred]

| Note | Beats | Formula | 90 BPM | 120 BPM | 128 BPM | 140 BPM | 174 BPM |
|---|---|---|---|---|---|---|---|
| Whole (a bar of 4/4) | 4 | 240000 / T | 2667 | 2000 | 1875 | 1714 | 1379 |
| Half | 2 | 120000 / T | 1333 | 1000 | 938 | 857 | 690 |
| Dotted quarter | 1.5 | 90000 / T | 1000 | 750 | 703 | 643 | 517 |
| Quarter (a beat) | 1 | 60000 / T | 667 | 500 | 469 | 429 | 345 |
| Dotted eighth | 0.75 | 45000 / T | 500 | 375 | 352 | 321 | 259 |
| Quarter triplet | 0.667 | 40000 / T | 444 | 333 | 313 | 286 | 230 |
| Eighth | 0.5 | 30000 / T | 333 | 250 | 234 | 214 | 172 |
| Eighth triplet | 0.333 | 20000 / T | 222 | 167 | 156 | 143 | 115 |
| Sixteenth | 0.25 | 15000 / T | 167 | 125 | 117 | 107 | 86 |
| Thirty-second | 0.125 | 7500 / T | 83 | 63 | 59 | 54 | 43 |

These are the delay times that lock an echo to the beat, and the release times that make a compressor breathe in time
([dynamics](../mixing/dynamics.md)). A quarter at 60000 / T is also a rate: an LFO that cycles once a beat runs at T / 60 Hz.

## Tempo by style

Typical ranges, not rules. [practice]

| Style | BPM |
|---|---|
| Hip hop, boom bap | 85 to 95 |
| Lo-fi hip hop | 70 to 90 |
| R&B, neo-soul | 60 to 80 (often felt in double time) |
| Pop | 95 to 125 |
| House | 120 to 128 |
| Techno | 125 to 140 (hard styles up to 150 and more) |
| Trance | 132 to 140 |
| Dubstep, trap, future bass | 140 to 150, felt as half-time (70 to 75) |
| Drum and bass, jungle | 160 to 178 |
| Rock | 100 to 140 |
| Punk | 160 to 200 |
| Ballad | 60 to 80 |

## Subdivision and syncopation

A beat divides into two eighths or four sixteenths; counted "1 e and a, 2 e and a". The **downbeat** (1) is strongest, then
beat 3, then 2 and 4, then the "and"s, then the "e" and "a" positions.

**Syncopation** is a note on a weak position followed by silence, or a held note, on the stronger one after it: the
listener's sense of the beat is contradicted for a moment. A fair way to count it: for each note followed by a rest on a
stronger place, add how much stronger that place is (downbeat 4, half bar 3, beat 2, eighth 1). [inferred] Listeners like
grooves with a middle amount of syncopation best, and both too little and too much reduce the wish to move. [study]
[Groove](../writing/groove.md) gives the numbers.

## Swing and shuffle

**Swing** lengthens the first of each pair of subdivisions and shortens the second. As a ratio of long to short: 1:1 is
straight, 2:1 is a triplet shuffle, 3:1 is a dotted feel.

- Drummers do not play one ratio. Jazz drummers' swing ratio fell from about 3.5:1 at slow tempos to near 1:1 at fast
  ones, the short note staying near 100 ms. [study]
- Most software sets swing as a percentage (50% straight, 66% a triplet shuffle) or as a share of a step to delay the
  off-beat. Sixteenth swing of 55 to 62% is the usual range for house and hip hop. [practice]
- Give every part in sixteenths the same swing, or they drift apart; leaving one part straight against swung ones is a choice,
  and it sounds like one.

## Triplets and polyrhythm

- **Triplets** fit three notes in the time of two. Eighth triplets over a straight beat give a rolling, galloping feel.
- **Polyrhythm** plays two divisions at once: 3 against 2 (the hemiola), 3 against 4, 5 against 4. A **polymeter** repeats
  patterns of different lengths over the same pulse, such as a 3-step figure over 4/4: it comes back to the downbeat only
  every three bars, which keeps a loop from feeling like a loop.
- **3+3+2** (the tresillo, eight sixteenths grouped 3+3+2) underlies reggaeton, dancehall, much pop and Latin music. Over a
  whole bar of sixteenths it becomes 3+3+3+3+4. [practice]

## Sources

- Witek and others, "Syncopation, Body-Movement and Pleasure in Groove Music", 2014.
  https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0094446
- Friberg and Sundström on swing in jazz drumming, Acoustical Society of America.
  https://acoustics.org/pressroom/httpdocs/137th/friberg.html
- Butler, "Turning the Beat Around", Music Theory Online, 2001, on 3+3+2 in dance music.
  https://www.mtosmt.org/issues/mto.01.7.6/mto.01.7.6.butler.html
