---
title: Frequency and EQ
description: The audible range in bands and what each band does, where common instruments live, how hearing changes with level, masking, the kinds of EQ and how to set them, and common cuts and boosts. Read before using EQ, or when a mix is muddy, harsh, thin, dull or parts hide each other.
section: mixing
kind: reference
tags: [eq, frequency, spectrum, masking, bands, filters]
status: current
updated: 2026-12-18
---

# Frequency and EQ

## The bands

The eight bands below are the ones CygnusX2's `listen` reports ([listening with numbers](listening-with-numbers.md)). What
each does is [practice].

| Band | Hz | Holds | Too much | Too little |
|---|---|---|---|---|
| **sub** | 20-60 | the felt low end: sub bass, kick weight | rumble, wasted headroom, a mix that will not get loud | no weight on big systems |
| **bass** | 60-150 | the bass's body, the kick's punch | boom | thin |
| **low-mid** | 150-400 | warmth, body of guitars, pianos, snares, voices | mud: the commonest problem in home mixes | cold, hollow |
| **mid** | 400-1000 | the core of most instruments | boxy, honky | scooped, distant |
| **upper-mid** | 1000-2500 | definition, the "face" of guitars and voices | nasal, tiring | blurred, behind |
| **presence** | 2500-6000 | intelligibility, attack, bite; the ear is most sensitive here | harsh, shrill, fatiguing | dull, far |
| **brilliance** | 6000-12000 | sizzle, cymbals, sibilance ("s" sounds at 5 to 9 kHz) | brittle, hissy, spitty | dark |
| **air** | 12000-20000 | openness, breath | thin, synthetic | closed |

Many people over 40 hear little above 14 to 16 kHz; small speakers give little below 100 Hz. [study]

## Where instruments live

| Source | Fundamental range | Body | Presence and detail |
|---|---|---|---|
| Kick | 40-100 | 60-100 punch; 250-500 boxiness | 2-5 kHz beater click |
| Bass (synth or guitar) | 30-250 | 60-150 | 700 Hz-1.5 kHz growl and string |
| Snare | 150-250 | 150-250 | 2-5 kHz crack; 5-10 kHz snares' rattle |
| Hi-hats, cymbals | | 300-600 (cut) | 6-16 kHz |
| Male voice | 85-180 | 120-250 | 2-5 kHz; sibilance 5-8 kHz |
| Female voice | 165-255 | 200-400 | 3-6 kHz; sibilance 6-9 kHz |
| Acoustic guitar | 82-1000 | 100-250 | 2-5 kHz; air 10 kHz+ |
| Electric guitar | 82-1200 | 200-500 | 1.5-4 kHz |
| Piano | 27-4200 | 100-300 | 2-5 kHz |
| Pads, strings | varies | 200-500 | 3-8 kHz |

[practice]; fundamental ranges from the notes' frequencies ([notes, scales and keys](../theory/notes-scales-and-keys.md)).

## Hearing changes with level

The ear is less sensitive to lows and highs at low volume than at high volume, as the equal-loudness contours of ISO 226
show. [standard] So a mix made loud sounds thin played quietly, and one made quiet sounds boomy and harsh played loud. Mix
mostly at a moderate level, around 75 to 85 dB SPL at the listening position in a treated room, less at home, and check both
louder and quieter. [practice]

## Masking

A louder sound hides a quieter one near it in frequency. The ear splits sound into **critical bands**, about a third of an
octave wide above 500 Hz and wider below: two sounds in one band compete; in separate bands both are heard. [study]

- **Fix it in the arrangement first:** move one part an octave, or play it at another time ([arranging](../writing/arranging.md)).
- **Then by EQ:** cut the less important part where the important one is strongest, rather than boosting the important one.
  A vocal heard at 2 to 4 kHz: cut the guitars there by 2 to 4 dB. [practice]
- **Then dynamically:** duck the masking part only while the important one plays ([sidechain](dynamics.md#sidechain-and-ducking)).
- **Close tones rub:** two tones within about a critical band of each other beat and sound rough, worst at about a quarter
  of the band apart. [study] That is why thirds in the bass blur.

## Kinds of EQ

| Kind | Does | Settings |
|---|---|---|
| **High-pass (low cut)** | removes below a frequency | 12 to 24 dB per octave; the most used EQ in mixing |
| **Low-pass (high cut)** | removes above | tames harsh highs, pushes a part back |
| **Shelf** | raises or lowers everything above or below | broad tone: a high shelf at 10 kHz for air |
| **Bell (peak)** | raises or lowers a band | frequency, gain, **Q** (width: 0.5 is broad, 1 to 2 musical, 5 to 10 surgical) |
| **Notch** | removes a narrow band | ringing resonances, hum at 50 or 60 Hz |
| **Dynamic EQ** | a band that only moves when its level crosses a threshold | sibilance, harshness on loud notes, masking that comes and goes |
| **Linear phase** | no phase shift, at the cost of latency and pre-ringing | mastering, parallel processing where phase matters |

## How to use it

- **Cut narrow, boost wide.** Narrow boosts sound unnatural; narrow cuts remove problems. [practice]
- **Sweep to find a problem:** a narrow, high boost swept through the range makes a resonance jump out; then cut it.
  Do not leave the boost.
- **Small moves:** 1 to 3 dB is a lot on a full mix; 6 dB or more on a single part is a sign the source is wrong.
- **Judge in context,** not soloed. A part that sounds thin alone often sits perfectly in the mix.
- **Match the level** after an EQ move before deciding whether it helped ([fair comparisons](mix-workflow.md#fair-comparisons)).

## Common moves

| Where | Move | Why |
|---|---|---|
| Everything but kick and bass | high-pass at 80 to 200 Hz, gently | clears the low end for kick and bass |
| Reverb returns | high-pass at 200 to 500 Hz, low-pass at 5 to 10 kHz | reverb without mud or hiss |
| Kick | cut 250 to 500 Hz; lift 50 to 80 Hz or 3 to 5 kHz | less box, more weight or click |
| Bass | cut 200 to 400 Hz; lift 700 Hz to 1.5 kHz | less mud, heard on small speakers |
| Snare | lift 150 to 250 Hz or 3 to 5 kHz | body, crack |
| Voice | high-pass 80 to 100 Hz; cut 200 to 400 Hz; lift 3 to 5 kHz; high shelf at 10 kHz | clarity and air |
| Pads, guitars | cut where the voice or lead lives | make room |
| Cymbals | high-pass at 300 to 500 Hz | only the shimmer |

[practice]

## Sources

- ISO 226:2023, equal-loudness contours, and a review of it in Acoustical Science and Technology, 2024.
  https://www.iso.org/standard/83117.html and https://doi.org/10.1250/ast.e23.66
- Hugh Robjohns on masking and static EQ, Sound On Sound.
  https://www.soundonsound.com/sound-advice/q-can-static-eq-tackle-masking-effectively
- Plomp and Levelt, "Tonal consonance and critical bandwidth", 1965. https://www.mpi.nl/publications/item66382/tonal-consonance-and-critical-bandwidth
- Wikipedia, "Equivalent rectangular bandwidth". https://en.wikipedia.org/wiki/Equivalent_rectangular_bandwidth
- iZotope, "How to EQ drums". https://www.izotope.com/en/learn/how-to-eq-drums.html
