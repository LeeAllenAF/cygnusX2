---
title: Shaping a sound
description: The controls that turn a raw tone into an instrument - filters and their types and slopes, cutoff and resonance, ADSR envelopes for level and filter, LFOs and modulation, unison and detune, glide, and velocity - with the ranges producers usually start from. Read when setting up or fixing a synth patch.
section: sound-design
kind: reference
tags: [filter, envelope, adsr, lfo, modulation, unison, velocity]
status: current
updated: 2026-12-18
---

# Shaping a sound

## Filters

A filter removes part of the spectrum. Its **cutoff** says where; its **slope** says how steeply; its **resonance** lifts the
frequencies right at the cutoff.

| Type | Keeps | Used for |
|---|---|---|
| **Low-pass** | below the cutoff | darkening, warming, the "opening" sweep; the default |
| **High-pass** | above the cutoff | thinning, making room for the bass, risers |
| **Band-pass** | around the cutoff | telephone and radio voices, focused leads, noise sweeps |
| **Notch** | all but around the cutoff | phasing effects, hollow tones |
| **Comb** | a series of peaks | metallic, flanged, pitched noise |
| **Formant** | vowel-like peaks | talking basses, "ah", "ee", "oh" |

- **Slope:** 12 dB per octave (2-pole) is gentle and keeps more harmonics, good for pads and keys; 24 dB per octave (4-pole)
  is steep and thick, the classic bass and acid sound. [practice]
- **Resonance:** a little (0.1 to 0.3 of the range) adds character; a lot whistles and, at maximum on many filters,
  self-oscillates into a sine at the cutoff. A resonant low-pass swept fast is the "acid" squelch. [practice]
- **Key tracking** moves the cutoff with the note, so high notes are not dull and low notes not harsh. At 100% the cutoff
  follows the pitch exactly; 30 to 60% is common.
- **Drive** before the filter adds harmonics for the filter to shape: grit that stays musical.

## Envelopes

An envelope shapes a setting over the life of a note: **Attack** (time to rise), **Decay** (time to fall to the sustain),
**Sustain** (the level held while the key is down), **Release** (time to fade after the key is let go).

| Sound | Attack | Decay | Sustain | Release |
|---|---|---|---|---|
| Pluck, stab | 0 to 2 ms | 100 to 400 ms | 0 | 50 to 200 ms |
| Piano, keys | 0 to 5 ms | 1 to 3 s | 0 to 30% | 200 to 500 ms |
| Organ | 0 to 5 ms | | 100% | 10 to 50 ms |
| Bass | 0 to 5 ms | 200 ms to 1 s | 50 to 100% | 20 to 100 ms |
| Pad | 200 ms to 2 s | 1 to 3 s | 60 to 100% | 1 to 4 s |
| Brass, swell | 50 to 200 ms | 200 to 500 ms | 70 to 90% | 100 to 300 ms |
| Lead | 0 to 20 ms | 300 ms to 1 s | 60 to 100% | 100 to 400 ms |

[practice]. Notes:

- **Below about 2 ms**, a sine or sub starting mid-cycle clicks. 2 to 5 ms removes the click and keeps the punch. [practice]
- **A filter envelope** with a short decay on a low cutoff gives the "pluck" and the "wow" of classic basses: the sound
  opens on the hit and closes after it.
- **Long releases blur fast parts.** A pad with a 4 s release under chords that change every bar leaves every chord ringing
  into the next.
- At a tempo, decays and releases that match note lengths ([rhythm and meter](../theory/rhythm-and-meter.md#note-lengths))
  make a sound breathe with the groove.

## LFOs and modulation

An **LFO** (low-frequency oscillator) is a slow wave that moves another setting. **Modulation** in general is any source
(envelope, LFO, velocity, aftertouch, mod wheel, random) moving any setting by an amount.

| Rate | Heard as | Use |
|---|---|---|
| under 0.5 Hz | slow drift, evolution | pads, a filter breathing over bars |
| 0.5 to 8 Hz | pulsing, wobble | tremolo, vibrato, wobble bass |
| 4 to 7 Hz on pitch, a few cents | vibrato | leads, strings, voices; a singer's vibrato is about 5 to 7 Hz [study] |
| about 4 Hz on level | the strongest sense of pulsing | tremolo, sidechain-like pumping [study] |
| 20 to 300 Hz on level | roughness, grit | the boundary to audio-rate modulation, close to FM |

- **Sync it to the tempo** for rhythmic movement: a wobble in eighths, a filter opening over a bar. Free-running LFOs drift
  against the beat, which makes a part stand out ([arranging](../writing/arranging.md)).
- **Delay or fade in** a vibrato so it starts after the note, as players do.
- **Small amounts** of slow random modulation on pitch, cutoff and level make a static patch feel alive. [practice]

## Unison and detune

Several copies of each oscillator, detuned against each other and spread across the stereo field. The "supersaw" is seven or
more saws in unison.

- **3 voices, a few cents apart** thicken a sound; 7 or more with 15 to 30 cents make a wall. [practice]
- **Detuned voices cancel in mono** and blur the low end. Keep a bass's unison narrow or mono below about 120 Hz
  ([space and depth](../mixing/space-and-depth.md#width-and-mono)).
- **Retrigger** (all voices start at the same phase) gives a consistent attack; free phase is more alive but varies note to
  note.

## Glide, voices and velocity

- **Glide** (portamento): the pitch slides from one note to the next. Legato glide only slides when notes overlap, which is
  how 303-style and lead lines are played. 30 to 150 ms. [practice]
- **Mono** for basses and leads (one note at a time, last note wins); **poly** for chords and pads.
- **Velocity** should change more than level: also the filter cutoff and attack, so harder hits are brighter, as real
  instruments are. [practice]

## Sources

- Sound On Sound, "Synth Secrets", on filters, envelopes and modulation.
  https://www.soundonsound.com/series/synth-secrets-sound-sound
- Siemens on fluctuation strength and roughness.
  https://community.sw.siemens.com/articles/en_US/Knowledge/sound-modulation-metrics-fluctuation-strength-and-roughness
