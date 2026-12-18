---
title: Mastering
description: The map of the mastering pages - loudness and how streaming services play it, the master chain, and delivering files - with what mastering is for, what it cannot fix, and what CygnusX2 can do of it today. Read before finishing a song for release, or when asked how loud a song should be.
section: mastering
kind: overview
tags: [mastering, loudness, delivery, index]
status: current
updated: 2026-12-18
---

# Mastering

Mastering is the last step: it takes a finished stereo mix and makes it sound its best everywhere it will be played, at the
right loudness, consistent with the songs around it, in the files each place needs.

| Page | For |
|---|---|
| [Loudness](loudness.md) | LUFS, true peak and loudness range; what Spotify, Apple Music, YouTube and others do to loud and quiet songs; how loud to master |
| [The master chain](mastering-chain.md) | EQ, compression, saturation, stereo and limiting on a full mix, in order, with how much is enough |
| [Delivering](delivering.md) | Formats, bit depth and dither, sample rates, lossy encoding, metadata and ISRCs, albums, stems, vinyl and CD |

## What mastering is for

- **Translation:** the song sounds right on phones, cars, earbuds, clubs and hi-fi, not only where it was mixed.
- **Loudness:** right for where it is going, without losing what makes it move.
- **Consistency:** the songs of an album or EP sit together in level and tone.
- **A fresh ear:** a mastering engineer hears the mix for the first time, on accurate speakers, and catches what the mixer
  stopped hearing.
- **Delivery:** the right files, with the right metadata, free of clicks, clipping and errors.

## What it cannot fix

Mastering works on the whole mix at once. A vocal too quiet, a bass that masks the kick, a harsh synth: anything wrong with
one part is best fixed in the mix, where that part can be touched alone. If a master needs more than a few dB of EQ anywhere,
go back to the mix. [practice] Mixers who master their own songs should leave the mix at least a day, and master in a separate
session.

## In CygnusX2 today

CygnusX2 can bounce a track to audio and `listen` can measure a mix's sample peak and integrated loudness
([listening with numbers](../mixing/listening-with-numbers.md)). It has no limiter, EQ or compressor yet, no true-peak meter,
and does not export a finished stereo file for release.
(`listen` with `file` does write the rendered mix as a 32-bit float WAV to the temp folder, for checking, not for release.) These pages describe the craft for the person and the agents helping
them, and say what the app will need to do.

## How sure

Loudness standards carry **[standard]**; what a service states in its own documentation **[manual]**; what is reported about
services that publish no number, and engineers' practice, **[practice]**. Services change their behaviour: each figure is
dated. The labels are on [the first page](../README.md#how-sure-a-fact-is).
