---
title: Levels and gain staging
description: Decibels and the meters that read them (dBFS, peak, true peak, RMS, LUFS), headroom, gain staging through a chain and a mix, and how to build a static balance from the faders. Read before setting levels anywhere, or when a mix clips, sounds squashed or is too quiet to work on.
section: mixing
kind: guide
tags: [levels, decibels, meters, headroom, gain-staging, balance]
status: current
updated: 2026-12-18
---

# Levels and gain staging

## Decibels

A decibel compares two levels on a log scale: +6 dB is about twice the amplitude, +10 dB is heard as about twice as loud,
+3 dB is twice the power. [standard] 1 dB is about the smallest change most people notice in music. [practice]

| Unit | Measures | Read it for |
|---|---|---|
| **dBFS** | level against digital full scale; 0 dBFS is the largest sample a fixed-point file can hold | clipping |
| **Sample peak** | the highest sample | whether a file clips |
| **True peak (dBTP)** | the highest point of the wave between samples, estimated by oversampling [standard] | whether playback or encoding will clip; can be 1 to 3 dB above sample peak in loud masters [practice] |
| **RMS** | average power over a window | how dense a sound is |
| **LUFS** | loudness as heard, after K-weighting and gating, per ITU-R BS.1770 [standard] | how loud a song or part sounds, and what streaming services do to it ([loudness](../mastering/loudness.md)) |
| **Crest factor** | peak minus RMS, in dB | how dynamic or squashed: drums 15 to 20 dB raw, a loud master under 8 [practice] |

Floating-point audio, as inside CygnusX2's engine, does not clip between blocks: a track at +10 dBFS comes back unharmed when
turned down. It clips where it meets a fixed-point output: the audio interface, or a 16- or 24-bit file. [standard]

## Headroom

Headroom is the space between the loudest peak and the point where it clips.

- **While mixing,** keep the master's peaks around -6 dBFS, and the mix's loudness around -18 to -14 LUFS. The master stage
  then has room to work. [practice]
- **Many processors** that model analogue gear expect a level near -18 dBFS RMS (about 0 VU): too hot, and they distort
  more than intended. [practice]
- **A limiter on the master while mixing** hides problems. Mix without one, or check with it off. [practice]

## Gain staging

Set each stage so the next gets a healthy level, neither near clipping nor near the noise.

1. **At the source,** record peaks around -12 to -6 dBFS at 24 bits ([recording](recording.md)).
2. **Into each processor,** about the level it came out of the one before: match **output** to **input** when comparing a
   processor on and off, or the louder one wins ([fair comparisons](mix-workflow.md#fair-comparisons)).
3. **At the fader,** start every fader at 0 dB with a clip or trim gain setting level, so faders sit near 0 where they are
   finest. [practice]
4. **On busses,** each bus sums its tracks: eight tracks each peaking at -6 can peak above 0 together. Pull the bus or the
   tracks down, not the master.

## A static balance

Before any EQ or compression, set faders and pans with the song looping at its fullest section. [practice]

1. **Start with what matters most:** usually the vocal or lead, or the kick and bass in dance music. Set it to peak near
   -10 dBFS.
2. **Bring the rest up under it,** one at a time, until each is just heard, then a little more. It is easier to hear
   too loud than too quiet, so come up from below.
3. **Kick and bass to each other,** then the snare against the kick (one engineer starts the snare about 2.5 dB under the
   kick, hats about 10 dB under). [practice]
4. **Check quietly.** At a low listening level, only the most important parts should remain clear. If the lead vanishes, it
   is too low.
5. **Check in mono** ([width and mono](space-and-depth.md#width-and-mono)).

Typical results in a pop or rock mix, for orientation only: vocal on top; kick and snare close behind; bass just under the
kick; guitars, keys and pads 6 to 12 dB under the vocal; reverbs and effects much lower. [practice]

## Sources

- ITU-R BS.1770, "Algorithms to measure audio programme loudness and true-peak audio level".
  https://www.itu.int/rec/R-REC-BS.1770
- Avid, on mixing drums (the snare against kick starting point). https://www.avid.com/resource-center/mixing-drums
- Waves, on the low end and headroom. https://www.waves.com/mixing-low-end
