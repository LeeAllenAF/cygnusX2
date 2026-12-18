---
title: Delivering
description: The files a finished song goes out as - formats, bit depth and dither, sample rates and conversion, lossy encoding, metadata and ISRCs, albums and gaps, stems and alternate versions, and what vinyl and CD need. Read before exporting a master for release or for someone else.
section: mastering
kind: reference
tags: [delivery, export, dither, bit-depth, sample-rate, metadata, isrc, stems]
status: current
updated: 2026-12-18
---

# Delivering

## Formats

| File | For | Why |
|---|---|---|
| **WAV or AIFF, 24-bit, at the session's rate** | the master, digital distribution, mastering engineers | lossless, the full resolution; what distributors and Apple Digital Masters ask for |
| **WAV, 32-bit float** | mixes going to mastering | cannot clip in the file |
| **WAV, 16-bit 44.1 kHz** | CD, and distributors that ask for it | the CD format [standard] |
| **FLAC** | lossless downloads, archives | WAV's sound in about half the size |
| **MP3 320 kbps or AAC 256 kbps** | previews, sharing | lossy: smaller, and slightly changed |

Distributors encode for each service themselves. Send them lossless files, never an MP3. [practice]

## Bit depth

| Bits | Dynamic range | Use |
|---|---|---|
| 16 | about 96 dB | CD and final delivery |
| 24 | about 144 dB (converters reach about 120) | recording, mixing, masters |
| 32 float | effectively unlimited, cannot clip in the file | processing, mixes |

[standard] for the arithmetic: about 6 dB a bit.

## Dither

Reducing bit depth (24 to 16) rounds every sample. Without **dither**, quiet passages and fades get a harsh, gritty
distortion that follows the music. Dither adds a very small noise before rounding, turning that distortion into a steady,
much less audible hiss. [standard]

- **TPDF dither** is the plain, correct kind; **noise-shaped** dither moves the noise to where the ear hears it least. [standard]
- **Once, last.** Dither only when going to a lower fixed bit depth, as the very last step, after the limiter. Never dither
  twice. [practice]
- **Not to float.** A 32-bit float file needs no dither.

## Sample rate

- **Deliver at the rate the session ran at,** if the destination accepts it. Apple Digital Masters accepts 44.1 to 192 kHz
  at 24 bits. [manual]
- **Converting** (96 to 44.1) should be done once, with a good converter, before the final limiter or with the limiter in
  true-peak mode, since conversion can raise peaks.
- **Do not convert up** to make a file "high resolution": it adds nothing.

## Lossy encoding

AAC, MP3, Ogg and Opus remove what they judge inaudible. Their decoded output can peak higher than the original, so a master
at 0 dBFS can clip after encoding: keep true peak at or under -1 dBTP, -2 for loud masters
([loudness](loudness.md#how-loud-to-master)). [manual] Listen to an encoded preview before release.

## Metadata

| Field | What | Notes |
|---|---|---|
| **ISRC** | International Standard Recording Code: one per recording, 12 characters | identifies the recording for royalties; issued by the national agency, or by a distributor; a remix or new master gets a new one [standard] |
| **UPC / EAN** | barcode for the release (single, EP, album) | from the distributor |
| **Title, artist, featured artists** | exactly as they should appear | consistent spelling across every release |
| **Writers, publishers, splits** | who wrote what, and shares | for collecting societies |
| **Explicit** | a lyric flag | services require it |
| **Artwork** | usually a square of at least 3000 by 3000 pixels | the distributor's own rules apply |

## Albums and EPs

- **Order** for flow: the strongest songs early, a lift in the middle, an ending that closes.
- **Gaps:** from none (continuous mixes) to about 2 s; set by ear, by the end of one song and the start of the next.
- **Relative levels** for the album as a whole: a quiet song stays quieter ([loudness](loudness.md#how-loud-to-master)).
  Services that normalize albums keep those levels; shuffle does not.

## Alternate versions and stems

Often asked for, cheapest to make at the end of mixing. [practice]

- **Instrumental**, **a cappella**, **clean** (radio edit with lyrics changed or muted), **TV mix** (no lead vocal),
  **extended** or **club mix** (long intro and outro of plain beat, 16 to 32 bars).
- **Stems:** the mix as four to eight stereo groups (drums, bass, music, vocals, effects) that sum exactly to the mix, each
  from the same start, at the same length and rate. For remixers, sync licensing, live playback and stem mastering.

## Vinyl and CD

- **Vinyl:** bass in the middle (mono below about 150 Hz) or the stylus jumps; harsh sibilance and very loud highs distort;
  long sides are quieter (a side of more than about 18 to 20 minutes at 33 rpm costs level and low end). Masters for vinyl
  are usually less limited than for streaming. [practice]
- **CD:** 16-bit 44.1 kHz, at most 74 to 80 minutes, with track marks, ISRCs and gaps set in a DDP image, which plants accept.
  [standard]

## Sources

- Wikipedia, "Dither". https://en.wikipedia.org/wiki/Dither
- IFPI, the ISRC handbook. https://isrc.ifpi.org/
- Apple, "Apple Digital Masters". https://www.apple.com/itunes/docs/apple-digital-masters.pdf
- Spotify for Artists, "Loudness normalization". https://support.spotify.com/us/artists/article/loudness-normalization/
