---
title: Effects for design
description: Effects used to make a sound and not only to place it - saturation and distortion, bit reduction, chorus, flanger, phaser, tremolo and auto-pan, delay, reverb, pitch and formant shifting - what each does, its main settings, and common uses. Read when choosing or setting an effect on a sound.
section: sound-design
kind: reference
tags: [effects, distortion, saturation, chorus, delay, reverb, modulation]
status: current
updated: 2026-12-18
---

# Effects for design

Effects that place a sound in a mix (EQ, compression, reverb and delay as space) are on [mixing](../mixing/README.md). This
page is about effects that change what the sound is. The same reverb can do both.

**Order matters.** Distortion before a filter is shaped by it; after, it adds harmonics to whatever the filter left.
Distortion before reverb is clean in its tail; after, it distorts the tail. A common order: source, filter, distortion,
modulation (chorus, phaser), delay, reverb. [practice]

## Saturation and distortion

Push a signal into a curve that rounds or clips its peaks, which adds harmonics.

| Kind | Adds | Sounds | Use |
|---|---|---|---|
| **Tape, tube (soft)** | mostly 2nd and 3rd harmonics, gently | warm, thicker, louder-seeming | a little on everything: bass, drums, buses |
| **Overdrive** | odd harmonics, more | gritty, guitar-like | leads, basses, drums |
| **Hard clip, fuzz** | many odd harmonics | aggressive, buzzy | basses, industrial, rock |
| **Wavefolding** | complex harmonics that change with level | metallic, alive | modern basses, West Coast synthesis |
| **Bit reduction** | quantization noise and aliasing | lo-fi, crunchy, digital | lo-fi beats, glitch, retro games |

- **Mix (wet against dry)** lets distortion add grit and keep the clean body: parallel distortion. 20 to 50% is common on
  basses. [practice]
- **Saturating a sub** adds harmonics at 80 to 300 Hz, so it is heard on phones and laptop speakers that give nothing
  below about 100 Hz. [practice]
- **Distort a band, not all of it:** split a bass, distort only above 150 Hz, keep the sub clean and mono.
- **Fewer bits rather than a lower sample rate** gives lo-fi without harsh aliasing; a gentle low-pass after either. [practice]

## Modulation effects

| Effect | How it works | Settings | Use |
|---|---|---|---|
| **Chorus** | copies delayed 10-30 ms, the delay moved by a slow LFO | rate 0.3-3 Hz, depth moderate, mix 30-50% | width and thickness: pads, keys, guitars; the classic synth string ensemble |
| **Flanger** | one copy delayed 1-10 ms, moved; with feedback | rate slow, feedback for the jet sound | drums, guitars, transitions |
| **Phaser** | notches swept through the spectrum by all-pass filters | rate 0.1-2 Hz, 4 to 12 stages | electric pianos, pads, funk guitar |
| **Tremolo** | level moved by an LFO | rate in tempo (1/8, 1/16), depth 30-100% | pulsing pads, guitars; a sidechain-like pump |
| **Auto-pan** | each side's level moved in opposite phase | rate in tempo | movement in pads and repeats; keep it off the low end |
| **Vibrato** | pitch moved by an LFO | 5-7 Hz, a few cents | leads, strings, voices |
| **Ring modulation** | multiplied by another tone: sum and difference frequencies | the carrier's pitch | metallic, robotic, bells |

## Delay as design

- **Slapback:** one repeat at 60 to 120 ms, no feedback. Thickens without blurring: rockabilly vocals, guitars. [practice]
- **Doubling:** 10 to 30 ms, the copy panned opposite. Widens; check it in mono, where it can comb-filter.
- **In tempo:** quarter, eighth and dotted eighth repeats ([note lengths](../theory/rhythm-and-meter.md#note-lengths)). The
  dotted eighth falls between the beats and adds a rhythm of its own: the "U2 guitar". [practice]
- **Ping-pong:** repeats alternate left and right.
- **Feedback** sets how many repeats; near 100% the delay rings on its own, a tool for dub and transitions. Filter inside the
  loop (high-pass and low-pass on the repeats) so they get darker and thinner as they fade, and stay out of the way.
- **Very short delays with high feedback** become pitched: a comb filter, a Karplus-Strong string. [standard]

## Reverb as design

- **Huge, long reverb, 100% wet** on a pad or note turns it into a texture; freeze it, filter it, sidechain it.
- **Reverse reverb:** the tail plays before the sound, a swell into a hit.
- **Shimmer:** reverb with an octave-up pitch shift in its feedback: rising, glassy pads.
- **Gated reverb:** a big room cut off sharply: the 1980s snare.
- **Convolution** with unusual impulse responses (a can, a pipe, a cathedral) puts a sound inside an object.

How reverb places sounds in a mix is on [space and depth](../mixing/space-and-depth.md).

## Pitch and formant

- **Pitch shift** up or down an octave and mix under the original for thickness.
- **Formant shift** changes the apparent size of a voice or instrument without its pitch: a lower formant sounds bigger.
- **Vocoder:** a carrier synth shaped by a voice's spectrum, the robot voice; **talk box** and formant filters do it more
  roughly.

## In CygnusX2 today

The catalog has a stereo **delay** (time 1 to 2000 ms, feedback 0 to 0.95, mix), **gain**, and an **LFO** that can move
another block's settings. The rest of this page is what a full set of effects can do. Ask the app with `describe` for what
exists now ([working with AI agents](../using/agents.md)).

## Sources

- Mode Audio on lo-fi tools. https://modeaudio.com/magazine/lofi-essential-production-tools
- Sound On Sound, "Synth Secrets", on modulation effects and Karplus-Strong strings.
  https://www.soundonsound.com/series/synth-secrets-sound-sound
