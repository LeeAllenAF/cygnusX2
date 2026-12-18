---
title: Dynamics
description: Compression and its settings (threshold, ratio, attack, release, knee, makeup), where to start on common sources, limiting, gates and expanders, sidechain and ducking, parallel compression, transient shaping and de-essing. Read before compressing anything, or when a part is too jumpy, too flat, or pumps.
section: mixing
kind: reference
tags: [compression, limiting, sidechain, ducking, gate, transients, dynamics]
status: current
updated: 2026-12-18
---

# Dynamics

Dynamics processors change level automatically. They make parts steadier, punchier, or breathe in time; overdone, they make
everything flat and small.

## A compressor's controls

| Control | Does | Typical |
|---|---|---|
| **Threshold** | the level above which it acts | set so it turns down the loud parts by the amount wanted |
| **Ratio** | how much: at 4:1, 4 dB over the threshold comes out 1 dB over | 1.5:1 to 3:1 gentle; 4:1 to 8:1 firm; 10:1 and more is limiting |
| **Attack** | how fast it acts once over | 0.1 to 1 ms catches transients (and dulls them); 10 to 30 ms lets the attack through (punch) |
| **Release** | how fast it lets go | 50 to 100 ms fast and lively; 200 ms to 1 s smooth; timed to the tempo, it breathes with the song |
| **Knee** | how gradually it starts acting | soft for transparent, hard for obvious |
| **Makeup gain** | brings the level back up | match the bypassed level before judging |
| **Gain reduction** | the meter: how much it is turning down | 2 to 6 dB is common on a part, 1 to 2 dB on a bus |

[practice]

**Read it as two things:** the attack and release shape the **sound** (punch, smoothness, pumping); the threshold and ratio
set **how much**. Set the attack and release by ear on a hard setting, then back the threshold off to the amount wanted.
[practice]

## Where to start

| Source | Ratio | Attack | Release | Gain reduction | Aim |
|---|---|---|---|---|---|
| Vocal | 3:1-4:1 | 5-10 ms | 50-150 ms | 3-6 dB | steady, upfront; often two compressors in series, each doing a little |
| Kick | 4:1 | 20-30 ms | 50-100 ms | 3-5 dB | punch: the attack passes, the body is held |
| Snare | 4:1-5:1 | 5-15 ms | about 100 ms | 4-5 dB | crack and body |
| Drum bus | 2:1-4:1 | 10-30 ms | about 100 ms, or in tempo | 1-3 dB | glue |
| Bass | 4:1 | 10-30 ms | 100-200 ms | 3-6 dB | every note the same weight |
| Acoustic guitar | 2:1-3:1 | 10-20 ms | 100-200 ms | 2-4 dB | even strumming |
| Mix bus | 1.5:1-2:1 | 10-30 ms | auto, or 100-300 ms | 1-2 dB | cohesion, not loudness |

[practice] Sources disagree, especially on drum-bus attack (1 to 30 ms): a fast one takes the edge off, so begin slow.

## Limiting

A limiter is a compressor with a very high ratio and a fast attack, often looking ahead, that stops peaks crossing a
ceiling. On the master it raises loudness by flattening peaks ([the master chain](../mastering/mastering-chain.md)). On
a part, it catches stray peaks. Pushed hard, it flattens the transients that make drums punch, and distorts.

## Gates and expanders

A **gate** silences a sound below its threshold: cleans spill between drum hits, cuts noise between phrases. An **expander**
turns quiet parts down gently rather than silencing them, which sounds more natural. Set the attack fast enough not to cut
the start of a hit, the release long enough not to chop its tail, and use **hold** to keep it open for a short time.

## Sidechain and ducking

A compressor driven by another signal (its **sidechain** or **key**) turns one part down while another plays.

- **Bass under the kick:** the bass dips for each kick, so the two never pile up in the low end. Only the sub, not the bass
  above it, keeps the bass audible. Start at 4:1, attack under 5 ms, release 50 to 150 ms, 4 to 8 dB of reduction. [practice]
- **Pads under the kick, audibly:** the "pumping" of house and French touch. Release timed to the beat (an eighth or a
  quarter, [note lengths](../theory/rhythm-and-meter.md#note-lengths)), deep reduction. A volume envelope or LFO in tempo
  does the same more precisely. [practice]
- **Music under a voice:** the backing ducks a few dB while the voice speaks or sings.
- **Reverb under its source:** a reverb ducked by its dry vocal stays out of the words and blooms in the gaps.

## Parallel compression

Mix a heavily compressed copy under the untouched signal ("New York compression"). The quiet details rise, the transients
stay. Common on drums, bass and vocals: crush the copy (10:1, fast, 10 dB or more of reduction) and blend it in until it is
felt rather than heard. [practice]

## Transients

- **Transient shaper:** raises or lowers the attack and the sustain of a sound directly, independent of level. More attack
  for punch, less sustain for a tighter, drier drum.
- **With a compressor:** a slow attack (20 ms or so) and a fast release lifts the attack against the body; a very fast attack
  softens it.
- **Crest factor** (peak against average) shows how much transient is left: raw drums 15 to 20 dB, under 6 dB is squashed.
  [practice] On a drum, peak-to-average can hide squashing; compare hits against the level between them.

## De-essing

A compressor that listens only to the sibilant band (5 to 9 kHz) and turns it down when an "s" crosses the threshold. A
dynamic EQ band does the same more precisely. Watch for lisping: too much turns "s" into "th".

## Sources

- Sound On Sound, "Drum compression". https://www.soundonsound.com/techniques/drum-compression
- iZotope, "Drum compression". https://www.izotope.com/en/learn/drum-compression
- Native Instruments on sub bass and sidechaining. https://www.native-instruments.com/de/blogs/blog/sub-bass
- Waves on mixing the low end. https://www.waves.com/mixing-low-end
