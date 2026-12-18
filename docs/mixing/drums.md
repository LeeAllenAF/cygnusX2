---
title: Drums
description: Making drums sound finished - where each drum lives in frequency, choosing and layering samples, velocity and ghost notes, length, compression, space, panning and balance, and what to check. Read when choosing, layering or mixing drums, or when a drum track sounds thin, flat or cheap.
section: mixing
kind: guide
tags: [drums, kick, snare, hats, layering, compression, mixing]
status: current
updated: 2026-12-18
---

# Drums

Most of what is below comes from teaching articles, not research. It is where to begin. [practice] Patterns are on
[groove](../writing/groove.md); making drums from sines and noise on [recipes](../sound-design/recipes.md#synthesized-drums).

## Where they live, in Hz

| | Body | Attack | Cut |
|---|---|---|---|
| **Kick** | 40-150, most at 60-100 | 1-5 k | below 25-50; box at 250-500 |
| **Snare** | 150-250 | 2-5 k | below 80-200, away from the kick |
| **Clap** | none wanted | 1-4 k | below about 500 |
| **Toms** | 80-250 by size | 3-5 k | 300-600 boxiness |
| **Hats, cymbals** | | 6-12 k | below 300-500 |

## Choosing and layering

- **Choose the right sample before processing.** A kick that needs 10 dB of EQ is the wrong kick.
- **Two layers, three at most,** each with one job: weight, attack, air.
- **Line up their starts,** then check the layers together have at least as much in the body's octave as the strongest alone.
  If not, they cancel: shift one by a millisecond or two, or flip its polarity. [inferred]
- **Tune the kick** to the song's root or fifth, and the snare so it does not rub against the bass.

## Strength and length

- **Backbeat and first kick strongest.** Ghost notes at a third to a half of the main hit's velocity, ideally a softer
  sample, not the same one quieter. Hats vary the most, the snare the least.
- **Length in tempo:** at 140 a sixteenth is 107 ms, a beat 429 ([note lengths](../theory/rhythm-and-meter.md#note-lengths)).
  A kick sharing the low end with a sub: gone within 150 to 350 ms. A snare: 150 to 300 ms, then its room.

## Compression

| On | Ratio | Attack | Release | Reduction |
|---|---|---|---|---|
| Kick for punch | 4:1 | 20-30 ms | 50-100 ms | 3-5 dB |
| Snare | 4:1-5:1 | 5-15 ms | about 100 ms | 4-5 dB |
| Drum bus | 2:1-3:1 | 10-30 ms | about 100 ms | 1-3 dB |
| Parallel ("crush") | 10:1 and more | fast | fast | 10 dB and more, blended under |

More on [dynamics](dynamics.md).

## Space

- **The kick dry,** or nearly.
- **Snare:** a plate or room, 20 to 80 ms pre-delay, high-passed at 200 to 500 Hz, 1 to 2 s long; or a short gated room.
- **One big hit** at the end of a sparse bar may have far more room than everything else.
- **Room or overhead sound** glues a kit; a short room reverb on the drum bus does the same for programmed drums.

## Panning and balance

- Kick and snare in the middle; hats a quarter to a third to one side; percussion and ticks further out; toms across.
- One engineer starts the snare about 2.5 dB under the kick, and hats and the rest about 10 dB under; then listen.
- Hats less than about 6 dB under the snare tire the ear.

## Checks

| Seen or heard | Likely | Do |
|---|---|---|
| Hits barely above the level between them | squashed | less compression or limiting |
| Boxy kick | 250-500 Hz | cut there |
| The low octave drops when a layer is added | they cancel | shift, shorten, flip or cut one |
| Low energy in the reverb return | mud | high-pass the return |
| Every hit of a drum equally loud | machine-like | vary hats and ghosts, not the backbeat |

## Sources

- iZotope, "How to EQ drums". https://www.izotope.com/en/learn/how-to-eq-drums.html
- Sound On Sound, "Dubstep Drums". https://www.soundonsound.com/techniques/dubstep-drums
- Sound On Sound, "Drum compression". https://www.soundonsound.com/techniques/drum-compression
- iZotope, "Drum compression". https://www.izotope.com/en/learn/drum-compression
- Avid, on mixing drums. https://www.avid.com/resource-center/mixing-drums
- Attack Magazine, "Up-Front Future Garage". https://www.attackmagazine.com/technique/beat-dissected/up-front-future-garage/
