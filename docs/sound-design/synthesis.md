---
title: Synthesis
description: How synthesizers make sound - waveforms and their harmonics, and the main methods - subtractive, FM, wavetable, additive, granular, physical modelling and sampling - with what each is good at and how to think in it. Read before designing a sound from scratch, or choosing which kind of instrument suits a part.
section: sound-design
kind: concept
tags: [synthesis, oscillators, waveforms, harmonics, fm, wavetable, sampling]
status: current
updated: 2026-12-18
---

# Synthesis

Every pitched sound is a set of **partials**: sine waves at frequencies above the note. When they are whole multiples of the
lowest (the **fundamental**), they are **harmonics** and the sound has a clear pitch. When they are not, the sound is bell-like,
metallic or noisy. Timbre is which partials are present, how loud, and how they change over time.

## Waveforms

| Wave | Harmonics | Sounds | Used for |
|---|---|---|---|
| **Sine** | none: the fundamental only | pure, round, soft | sub bass, flutes, whistles, FM building block |
| **Triangle** | odd only, falling fast (1/n²) | soft, hollow, a little brighter than a sine | soft leads, flutes, gentle basses |
| **Square** | odd only, falling as 1/n | hollow, woody, reedy | clarinets, chiptune, hollow basses |
| **Pulse** (narrow square) | most harmonics; which are missing depends on the width | nasal, thin as it narrows | reeds, strings with **pulse-width modulation** |
| **Sawtooth** | all, falling as 1/n | bright, buzzy, full | strings, brass, pads, leads, basses; the workhorse of subtractive synths |
| **Noise** | all frequencies, no pitch | hiss (white), softer (pink, 3 dB less each octave) | drums, breath, wind, risers |

[standard] for the harmonic series of each wave; the descriptions are [practice].

## Methods

### Subtractive

Start rich (saw, square, noise) and remove with a **filter**, shaped over time by **envelopes** and **LFOs**
([shaping a sound](shaping-a-sound.md)). The classic analogue synth. Intuitive: brightness is the filter's cutoff, motion is
the cutoff moving. Good for basses, pads, leads, brass, strings. Weak at bells, metallic sounds and realistic instruments.

### FM (frequency modulation)

One oscillator (the **modulator**) varies the frequency of another (the **carrier**) at audio rate, creating new partials.
[standard]

- The **ratio** of modulator to carrier sets which partials appear. Whole-number ratios (1:1, 2:1, 3:1) give harmonic,
  pitched tones; other ratios (1:1.41, 1:3.5) give bells, metal and clangs.
- The **index** (how much modulation) sets how many partials: more is brighter. An envelope on the index makes a sound
  bright at the attack and mellow after, like a struck instrument.
- Good for electric pianos, bells, mallets, plucked basses, metallic percussion, aggressive "growl" basses. Harder to steer
  by ear than subtractive.

### Wavetable

An oscillator steps or sweeps through a table of single-cycle waves. Moving the **position** with an envelope or LFO
changes the timbre over time without a filter. Good for evolving pads, modern basses (the "talking" or "growl" basses of
dubstep), and leads with motion.

### Additive

Builds the sound from many sines, each with its own level and envelope. Total control, many parameters; good for organs
(the drawbar organ is additive), bells, and spectra that move in exact ways.

### Granular

Cuts a sample into **grains** of 1 to 100 ms and replays many at once, with position, pitch, length and density moving.
Turns any sound into textures, clouds, drones and pads; time-stretches without changing pitch. Good for ambient, film and
sound effects.

### Physical modelling

Simulates the physics of a string, tube, membrane or body. Responds like an instrument to how it is played: harder hits are
brighter, not only louder. Good for plucked strings, mallets, winds and drums that need to feel played.

### Sampling

Plays back recordings, pitched across the keyboard. The most realistic for acoustic instruments, with **multisamples**
(recorded at many pitches and velocities) and **round robins** (several takes of the same note, cycled so repeats do not
sound machine-like). Sampled one-shots and loops are the basis of most drum programming and hip hop.

## Thinking in partials

- **Brightness** is how high the weight of the partials lies. A higher note is brighter only because it moves that weight up.
  [study]
- **Two oscillators a few cents apart** beat against each other: the slow shimmer of a detuned saw. A fifth or an octave
  apart, they fuse into one richer tone.
- **A sound's first 50 ms** (its **transient**) does much of the work of naming it. A violin with its attack cut off is hard
  to tell from a flute. Design the attack as carefully as the body. [study]
- **Inharmonic partials** (not whole multiples) read as metal, bells, or drums. Add them for clang; avoid them where a
  pitch must be clear.

## Sources

- Wikipedia, "Frequency modulation synthesis". https://en.wikipedia.org/wiki/Frequency_modulation_synthesis
- Sound On Sound, "Synth Secrets", Gordon Reid's series on subtractive synthesis and beyond.
  https://www.soundonsound.com/series/synth-secrets-sound-sound
- Schubert and Wolfe, "Does timbral brightness scale with frequency and spectral centroid?", 2006.
  https://www.phys.unsw.edu.au/jw/reprints/SchubertWolfe06.pdf
