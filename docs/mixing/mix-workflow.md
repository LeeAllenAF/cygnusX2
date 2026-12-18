---
title: Mix workflow
description: An order of work for a mix from setup to bounce, reference tracks, fair comparisons at matched loudness, ear fatigue, and the checks to make before calling a mix done. Read when starting a mix, when a mix has stalled, or before handing a mix to mastering.
section: mixing
kind: guide
tags: [workflow, mixing, references, comparison, checklist]
status: current
updated: 2026-12-18
---

# Mix workflow

One order that works. Many engineers work differently; what matters is going from big decisions to small ones, and judging
fairly. [practice]

## Order of work

1. **Prepare.** Name and colour tracks, group them (drums, bass, music, vocals, effects) into busses, remove silence and noise,
   check every track's level ([gain staging](levels-and-gain-staging.md#gain-staging)).
2. **Choose references.** Two or three finished songs in the same style, loaded beside the mix.
3. **Static balance:** faders and pans only, at the song's fullest section ([a static balance](levels-and-gain-staging.md#a-static-balance)).
4. **Fix problems:** clicks, noise, resonances, masking, the low end ([the low end](low-end.md)). Subtractive EQ and
   high-pass first ([frequency and EQ](frequency-and-eq.md)).
5. **Shape:** compression for control and punch ([dynamics](dynamics.md)), tone EQ.
6. **Space:** shared reverbs and delays on sends ([space and depth](space-and-depth.md)).
7. **Bus processing:** gentle glue on the drum and mix busses.
8. **Movement:** automation, the rides that lift a word, push a chorus, pull back a verse; throws; ear candy.
9. **Check** (below), rest, check again.
10. **Bounce** at the session's rate and 24-bit or 32-bit float, with peaks under about -3 dBFS and no limiter, unless the
    person masters it themselves ([mastering](../mastering/README.md)).

## Fair comparisons

Listeners prefer the louder of two versions even when it is worse, and even a difference too small to notice as loudness
biases the choice. [practice]

- **Match loudness** before comparing a processor on and off, two mixes, or a mix and a reference. LUFS is the measure
  ([levels and gain staging](levels-and-gain-staging.md#decibels)).
- **Compare blind** when it matters: let someone else switch, or randomise.
- **Compare short sections,** a few seconds each, at the same place in the song. Memory for timbre fades in seconds.
- **Turn references down** to the mix's loudness, not the mix up to theirs: a master is 6 to 10 dB louder than a mix.

## Ears

- **Rest.** Ears adapt to a sound within minutes and to a mix within an hour; after that, decisions drift. Ten minutes away
  every hour, and a fresh listen the next day before calling it done. [practice]
- **Mostly moderate level,** briefly loud and often quiet ([hearing changes with level](frequency-and-eq.md#hearing-changes-with-level)).
- **Protect them.** Exposure to 85 dBA for eight hours a day is the US NIOSH limit, and every 3 dB more halves the safe
  time. [standard]

## Checks before it is done

| Check | Listening for |
|---|---|
| **Mono** | nothing disappears or thins badly; the lead stays clear |
| **Quiet** | only the important parts remain: lead, kick, snare, bass |
| **Small speaker** (phone, laptop) | the bass is still heard; the lead is not harsh |
| **Headphones** | nothing too wide, no clicks, no harsh sibilance |
| **References** | at matched loudness: the low end, the brightness, the vocal level, the width |
| **The whole song, start to end** | each section lifts or rests as it should; nothing jumps out |
| **Numbers** | no clipping; loudness and the balance of bands near the references ([listening with numbers](listening-with-numbers.md)) |

## When a mix stalls

- **Go back to the balance:** pull every fader down and set it again from scratch, with all processing on. Often the
  processing was compensating for a fader.
- **Mute something.** The part that is not missed was not needed.
- **Compare with a reference** at matched loudness and name the one biggest difference. Fix that.

## Sources

- Bob Katz, "Mastering Audio", and his writing on level matching and monitor calibration, Focal Press.
- NIOSH, on occupational noise exposure. https://www.cdc.gov/niosh/noise/
