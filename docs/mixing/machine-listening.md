---
title: Machine listening
description: What a computer can reliably hear in audio beyond level and bands - pitch, notes, onsets, tempo and beats, key, chords, brightness, width and mono, dynamics - how well each works according to research, where each fails, and which would serve agents in CygnusX2 next. Read before judging music from analysis, or before adding a measure to listen.
section: mixing
kind: reference
tags: [analysis, mir, pitch, tempo, key, chords, metering, agents]
status: current
updated: 2026-12-18
---

# Machine listening

[Listening with numbers](listening-with-numbers.md) covers what CygnusX2's `listen` measures today: peak, RMS, integrated
loudness, eight bands, start and end. Research in music information retrieval (MIR) can measure much more, with known
accuracy and known failures. This page is for agents judging music from analysis, and for whoever adds measures to `listen`.

**Rule for every measure:** know how often it is wrong, and say so when reporting it.

## What can be measured, and how well

| Measure | How it is usually done | How well | Fails on |
|---|---|---|---|
| **Pitch of one voice** (monophonic f0) | autocorrelation (YIN, pYIN) or a neural net (CREPE) | about 90% of voiced frames within half a semitone on sung melody, for both pYIN and CREPE [study] | noise, reverb, breath, chords; very high or low notes |
| **Notes** (onset, pitch, length) | pitch tracking plus segmentation | good for clean solo lines; much worse for polyphony [study] | legato, glides, vibrato, several instruments at once |
| **Onsets** (when sounds start) | spectral flux: rises in energy across the spectrum | good on percussive sounds [study] | soft attacks: pads, strings, bowed and sung notes |
| **Beats and tempo** | onset strength plus a neural net and a tempo model | near perfect on mainstream, percussive music; poor on expressive music with changing tempo [study] | **octave errors** (half or double the tempo, right phase), rubato, sparse or ambient music |
| **Key** | correlate the pitch-class profile with major and minor templates (Krumhansl-Schmuckler) or a neural net | on classical corpora the classic template method got about 75% of key signatures right in one 2024 comparison, newer methods 93% [study] | the relative key (A minor for C major), a key a fifth away, modal music, music that changes key |
| **Chords** | chroma (energy per pitch class) plus a model of chord sequences | plateaued for years; trained human annotators disagree with each other on many chords [study] | extended and jazz chords, inversions, distorted guitars, fast changes |
| **Brightness** | the spectral centroid: the energy-weighted mean frequency | correlates with how bright people rate a sound, better than any ratio to the fundamental [study] | comparing different notes: a higher note moves the centroid up by itself; fast attacks also sound brighter [study] |
| **Width and mono safety** | correlation between left and right (+1 mono, 0 unrelated, below 0 fighting) and the level lost when summed to mono | exact arithmetic [standard] | says nothing about whether the width sounds good |
| **Dynamics** | short-term loudness over time, loudness range (LRA), peak to loudness ratio (PLR), crest factor | exact by the standard [standard] | |
| **Masking between two parts** | compare their spectra in critical bands where both are loud | a sound model of hearing exists, but judging whether a masked part matters is taste [inferred] | |

## How to report a measure

- **Give the uncertainty with the number:** "the tempo looks like 87 BPM, or 174 if the hats are the pulse".
- **Prefer differences to absolutes,** as with every measure ([listening with numbers](listening-with-numbers.md#how-to-judge)).
- **Check a measure against what you already know.** The project knows its own tempo, key and notes: analysis is for audio that
  came from outside (a recording, a sample), or for checking that what plays is what was written.
- **Never correct a person with a measure.** If key detection says E minor and they say G major, they are probably right: it
  is the relative key, the commonest error.

## What CygnusX2 knows without listening

The project holds every note, tempo, key and chord the person and agents wrote ([working with AI agents](../using/agents.md),
`get_state`). For music made in CygnusX2, read the project for pitch, key and rhythm; listen for what only the sound shows:
level, balance, masking, cancellation, timing of audio, and recordings. [inferred]

## Which measures would help agents most

In order of how often an agent needs them and how reliable they are. [inferred]

1. **Short-term loudness over time,** so sections can be compared without listening to each separately, and the loudest
   moment found ([loudness](../mastering/loudness.md#measuring-it)).
2. **True peak,** so a mix's real headroom for streaming is known.
3. **Stereo correlation and mono loss,** overall and below about 150 Hz ([width and mono](space-and-depth.md#width-and-mono)).
4. **Spectral centroid,** for brightness as one number.
5. **Onsets of recorded audio,** to check timing of takes and to line up recordings.
6. **Pitch of a recorded solo line,** to turn a hummed or played idea into notes.
7. **Tempo and key of imported audio,** with their typical errors stated.

## Sources

- Kim, Salamon, Li and Bello, "CREPE: A Convolutional Representation for Pitch Estimation", 2018. https://arxiv.org/abs/1802.06182
- "Comparing Conventional Pitch Detection Algorithms with a Neural Network Approach", 2022, on pYIN against CREPE.
  https://arxiv.org/abs/2206.14357
- "The SMC Blind Spot: A Failure Mode Analysis of State-of-the-Art Beat Tracking", 2026, on near-perfect mainstream results and
  octave errors on expressive music. https://arxiv.org/abs/2605.12287
- The tempo, beat and downbeat tutorial, on evaluation within ±70 ms. https://tempobeatdownbeat.github.io/tutorial/ch2_basics/evaluate.html
- "Engraving Oriented Joint Estimation of Pitch Spelling and Local and Global Keys", 2024, comparing key finding with
  Krumhansl-Schmuckler. https://arxiv.org/abs/2402.10247
- Humphrey and Bello, "Four Timely Insights on Automatic Chord Estimation", ISMIR 2015, on the plateau and annotators'
  disagreement.
- Bello, Daudet, Abdallah, Duxbury, Davies and Sandler, "A Tutorial on Onset Detection in Music Signals", IEEE Transactions
  on Speech and Audio Processing, 2005.
- Benetos, Dixon, Duan and Ewert, "Automatic Music Transcription: An Overview", IEEE Signal Processing Magazine, 2019, on
  polyphonic transcription being far harder than monophonic.
- Schubert and Wolfe, on brightness and the spectral centroid, 2006. https://www.phys.unsw.edu.au/jw/reprints/SchubertWolfe06.pdf
- Wikipedia, "Spectral centroid". https://en.wikipedia.org/wiki/Spectral_centroid
