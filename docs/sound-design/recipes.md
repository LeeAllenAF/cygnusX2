---
title: Recipes
description: Starting points for common sounds on any synth - sub and bass, reese, acid, pluck, pad, lead, keys, bells, brass and strings - and for synthesizing kick, snare, clap and hats from sines and noise. Read when a part needs a sound and you want a sure place to begin.
section: sound-design
kind: guide
tags: [recipes, patches, bass, pad, lead, pluck, drums, kick, snare]
status: current
updated: 2026-12-18
---

# Recipes

Starting points, not finished sounds. Each is subtractive unless it says otherwise, so it works on almost any synth. Terms
are on [synthesis](synthesis.md) and [shaping a sound](shaping-a-sound.md). Values are where producers commonly start.
[practice] Tune to taste, in context.

## Pitched sounds

| Sound | Source | Filter | Amp envelope (A D S R) | Extra |
|---|---|---|---|---|
| **Sub bass** | sine (or triangle for a touch more) | none | 2-5 ms, -, 100%, 20-50 ms | mono; one note at a time; a little saturation so it is heard on small speakers |
| **Synth bass** | saw + square an octave down | low-pass 24 dB, cutoff 300-800 Hz, resonance low | 0-2 ms, 300 ms, 70%, 50 ms | filter envelope: short decay, amount moderate; key tracking 50% |
| **Reese** | two or more saws detuned 10-25 cents | low-pass 24 dB, 400-1500 Hz | 5 ms, -, 100%, 100 ms | slow LFO or envelope on the cutoff; distortion after; keep the sub as a separate sine layer |
| **Acid** | saw or square, mono | low-pass 24 dB, low cutoff, high resonance | 0 ms, 200 ms, 50%, 50 ms | filter envelope with fast decay; accents raise cutoff and level; glide on overlapping notes |
| **Wobble** | saw or wavetable | low-pass 24 dB | 0 ms, -, 100%, 50 ms | LFO on the cutoff, synced: 1/4, 1/8, 1/8 triplet; distortion after |
| **Pluck** | saw or square, 2 detuned voices | low-pass 12-24 dB, cutoff low | 0 ms, 150-300 ms, 0, 150 ms | filter envelope: fast decay, high amount; a short delay or reverb |
| **Pad** | 2 saws detuned, or wavetable | low-pass 12 dB, 1-3 kHz | 300 ms-1.5 s, 1 s, 80%, 1-3 s | slow LFO on cutoff or wavetable position; chorus; high-pass below 150-200 Hz in the mix |
| **Supersaw lead** | 7 saws in unison, 15-30 cents | low-pass 12 dB, high | 0-10 ms, -, 100%, 200 ms | stereo spread; reverb and delay; an octave layer |
| **Mono lead** | saw or square, mono | low-pass 12-24 dB, mid | 5 ms, 300 ms, 80%, 150 ms | glide 50-100 ms; vibrato delayed 200-400 ms, 5-6 Hz |
| **Electric piano** | FM: carrier and modulator 1:1, a little 14:1 for the tine | none | 0 ms, 1.5 s, 20%, 300 ms | modulation index falls with an envelope; velocity to the index; chorus or tremolo |
| **Organ** | additive: sines at 1, 2, 3, 4, 6, 8 times the note | none | 0 ms, -, 100%, 20 ms | a rotary or chorus effect; a key click for realism |
| **Bell** | FM with a non-integer ratio (1:3.5, 1:1.41) | none | 0 ms, 2-4 s, 0, 2 s | index envelope decays; reverb |
| **Brass** | saw | low-pass 12-24 dB | 50-100 ms, 300 ms, 80%, 150 ms | filter envelope with a slower attack than the amp: the "blat" |
| **Strings** | saw, or pulse with slow PWM | low-pass 12 dB, gentle | 200-500 ms, -, 100%, 500 ms | chorus or unison; vibrato; slow attack |
| **Breath, air** | pink or white noise | band-pass 1-4 kHz, slight resonance | 300 ms, -, 100%, 800 ms | slow LFO on the cutoff; quiet, under pads |

## Synthesized drums

Drums are short sounds with a fast pitch or noise shape. Here from the two simplest sources, sines and noise, as classic
drum machines did. [practice]

| Drum | Body | Snap or noise | Notes |
|---|---|---|---|
| **Kick** | sine; pitch falling from 150-300 Hz to 40-60 Hz in 30-80 ms; amp decay 200-600 ms | a click: 1-5 ms of noise or a short high sine, high-passed | tune the end pitch to the key; shorter decay when a sub bass shares the low end ([the low end](../mixing/low-end.md)) |
| **Snare** | sine or triangle at 150-250 Hz, decay 80-150 ms | noise, high-pass at 1-2 kHz, decay 150-300 ms | the balance of body to noise sets the character; two tones a fourth apart for a vintage machine sound |
| **Clap** | none | noise, band-pass around 1-2 kHz, three or four bursts 10 ms apart, then a tail of 100-300 ms | the bursts are what make it a clap rather than a snare |
| **Closed hat** | none (or square waves at inharmonic ratios, as the 808 did) | noise, high-pass at 7-10 kHz, decay 30-80 ms | velocity to decay and level |
| **Open hat** | as closed | decay 200-500 ms | the closed hat cuts the open one off (a **choke group**) |
| **Tom** | sine, pitch falling a little, decay 200-400 ms | a little noise | toms a third or fourth apart |
| **Rim, cowbell** | two square waves at an inharmonic interval, band-passed | | short: 20-80 ms |

## Built from layers

A finished sound often has two or three layers, each with one job: **weight** (the low body), **attack** (the transient),
**air** (high noise or shimmer). Line up their starts, and check the layers together have at least as much in the body's octave
as the strongest alone: if not, they cancel. [inferred] More than three layers rarely adds anything but mud.

## Sources

- Sound On Sound, "Synth Secrets", including its articles on synthesizing drums, brass and strings.
  https://www.soundonsound.com/series/synth-secrets-sound-sound
- Sound On Sound, "Dubstep Drums". https://www.soundonsound.com/techniques/dubstep-drums
- MusicRadar, "The ultimate guide to sub bass". https://www.musicradar.com/news/ultimate-guide-to-sub-bass
