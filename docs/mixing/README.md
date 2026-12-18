---
title: Mixing and recording
description: The map of the audio engineering pages - recording, levels and gain staging, frequency and EQ, dynamics, space and depth, the low end, drums, a mix's order of work, and judging a mix from measurements - and what CygnusX2 can do of it today. Read before recording, balancing or fixing a mix.
section: mixing
kind: overview
tags: [mixing, recording, engineering, index]
status: current
updated: 2026-12-18
---

# Mixing and recording

Audio engineering: getting sound in cleanly, then making every part heard, in its place, and the whole feel as it should.
Making the sounds themselves is in [sound design](../sound-design/README.md); finishing the stereo file for release is in
[mastering](../mastering/README.md).

| Page | For |
|---|---|
| [Recording](recording.md) | Input levels, bit depth and sample rate, latency and monitoring, microphones, DI, the room, phase |
| [Levels and gain staging](levels-and-gain-staging.md) | Decibels, meters, headroom, gain staging, building a static balance |
| [Frequency and EQ](frequency-and-eq.md) | Where instruments live, EQ types and how to use them, masking, what to cut |
| [Dynamics](dynamics.md) | Compression, limiting, gates, sidechain and ducking, parallel compression, transient shaping |
| [Space and depth](space-and-depth.md) | Panning, width and mono, reverb, delay, front to back, throws |
| [The low end](low-end.md) | Kick and bass together, the sub, mono, cleaning below 100 Hz |
| [Drums](drums.md) | Where drums live, layering, compression, space, balance |
| [Mix workflow](mix-workflow.md) | The order of work, references, fair comparisons, checks before calling it done |
| [Listening with numbers](listening-with-numbers.md) | What CygnusX2's `listen` measures, and how to judge a mix from it |
| [Machine listening](machine-listening.md) | What else a computer can hear (pitch, tempo, key, chords, width), how reliably, and what `listen` should measure next |

## The few ideas under all of it

1. **Arrangement first.** Two parts in one register at once fight however they are processed
   ([arranging](../writing/arranging.md)).
2. **Balance is most of a mix.** Faders and pans, set well, get a mix most of the way; everything else is refinement.
   [practice]
3. **Louder seems better.** Listeners prefer the louder of two versions even when it is worse, so every comparison is made at
   matched loudness ([mix workflow](mix-workflow.md#fair-comparisons)). [practice]
4. **Every move has a reason.** "The vocal is masked at 2 kHz by the guitar" is a reason; "EQ usually goes on vocals" is not.
5. **Check it everywhere.** Headphones, small speakers, mono, quiet and loud. A mix lives on the worst system it plays on.

## In CygnusX2 today

Built: tracks with faders and a balance pan, busses and sends, recording audio from an interface's inputs, bouncing a track to audio, a
**gain** block, a stereo **delay**, an **LFO**, and the agent port's `listen`, which renders the mix or one track silently
and measures its peak, RMS, integrated loudness in LUFS, energy in eight bands, and where sound starts and ends
([using CygnusX2](../using/README.md), [working with AI agents](../using/agents.md)). Not built yet: EQ, compressors, reverb,
stereo width, and automation lanes. These pages describe the craft as a whole, for the person and for
the agents mixing with them, and for building what is missing.

## How sure

Standards carry **[standard]**, research **[study]**, what engineers commonly write **[practice]**, and our own arithmetic
**[inferred]**. Settings marked [practice] are places to begin, not rules. The labels are on
[the first page](../README.md#how-sure-a-fact-is).
