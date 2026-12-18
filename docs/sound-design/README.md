---
title: Sound design
description: The map of the pages on making sounds - synthesis, shaping with filters, envelopes and modulation, words people use for sounds, recipes by role, and effects as tools for design - and what CygnusX2 can make today. Read before making or changing a sound, or when a person asks for one in words.
section: sound-design
kind: overview
tags: [sound-design, synthesis, index, timbre]
status: current
updated: 2026-12-18
---

# Sound design

How a sound is made and changed: its source, its shape over time, its movement, and what effects do to it. These pages
describe the craft in general, so they hold for any synth or sampler. How a sound sits beside others is in
[mixing](../mixing/README.md).

| Page | For |
|---|---|
| [Synthesis](synthesis.md) | Waveforms and harmonics; subtractive, FM, wavetable, additive, granular, physical modelling and sampling |
| [Shaping a sound](shaping-a-sound.md) | Filters, envelopes, LFOs, modulation, unison, glide, velocity |
| [Words for sounds](words-for-sounds.md) | What "warm", "bright", "thick", "metallic" or "far away" mean in the sound, and the first move for each |
| [Recipes](recipes.md) | Where to start for basses, pads, leads, plucks, keys, bells and synthesized drums |
| [Effects for design](effects.md) | Distortion, chorus, flanger, phaser, delay, reverb, bit reduction, used to make a sound and not only to place it |

## In CygnusX2 today

The real instruments and effects are not built yet. Today the catalog holds a **test synth** (a sine with a softer octave
above, with level, attack, release and how much octave), a **test kit** of four drums made from sines and noise, and three
blocks: **gain**, a stereo **delay** and an **LFO** that moves other blocks' settings. An agent can list them, with every
setting's range, through the agent port's `describe` ([working with AI agents](../using/agents.md)). These pages say what a
good instrument and effect can do, so they serve both the person and the agents designing sounds now, and later the work of
building them.

## How to work

- **Change the note or octave first, then the filter, then the envelopes, then effects, and the level last.** Most "this
  sound is wrong" is the wrong register or the wrong brightness. [practice]
- **Design in context.** A sound that is huge alone is often too big in the song. Judge it with the parts it plays with.
- **One sound, one job.** A bass that also wants to be a lead will be a poor bass; split it into two layers
  ([arranging](../writing/arranging.md#roles)).
- **Listen, and measure.** `listen` gives a track's level and its energy in eight bands; brightness and weight can be checked
  in numbers ([listening with numbers](../mixing/listening-with-numbers.md)). Say what you measured and what you heard.

## How sure

What words for sounds mean comes from research on timbre and hearing (**[study]**); settings are where producers commonly
start (**[practice]**). The labels are on [the first page](../README.md#how-sure-a-fact-is).
