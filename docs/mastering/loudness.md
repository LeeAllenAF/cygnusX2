---
title: Loudness
description: How loudness is measured (LUFS integrated, short-term and momentary, true peak, loudness range, PLR), the standards behind it, what streaming services do to songs louder or quieter than their target, and how loud to master for each destination. Read before setting a master's loudness, or when asked how loud a song should be.
section: mastering
kind: reference
tags: [loudness, lufs, true-peak, streaming, normalization, standards]
status: current
updated: 2026-12-18
---

# Loudness

## Measuring it

Loudness is measured per **ITU-R BS.1770**: the signal is K-weighted (a high shelf and a high-pass that roughly match
hearing), its power averaged over 400 ms blocks, and the blocks gated so silence does not pull the number down: blocks below
-70 LUFS are dropped, and then those more than 10 LU below the average of the rest. [standard] One LU is one dB.

| Measure | Window | Use |
|---|---|---|
| **Integrated (LUFS-I)** | the whole song, gated | the number services normalize by |
| **Short-term (LUFS-S)** | 3 s, sliding | how loud a section is: the chorus, the drop |
| **Momentary (LUFS-M)** | 400 ms, sliding | moment to moment |
| **True peak (dBTP)** | the highest point between samples, by 4x oversampling | headroom for playback and lossy encoding |
| **Loudness range (LRA, in LU)** | the spread of short-term loudness, 10th to 95th percentile, gated | how much loudness varies over the song |
| **PLR (peak to loudness ratio)** | true peak minus integrated loudness | how dynamic, how much punch is left: under about 8 dB is heavily limited [practice] |

[standard] for the windows and methods: ITU-R BS.1770 and EBU Tech 3341 and 3342. CygnusX2's `listen` reports integrated
loudness, gated by BS.1770, over the window asked for, and sample peak, not true peak
([listening with numbers](../mixing/listening-with-numbers.md)).

## Normalization

Most streaming services turn every song to about the same loudness during playback. A master louder than the target is
turned down; one quieter may be turned up, or may not. So beyond a point, a louder master is not louder for the listener: it
is only more squashed. [manual] for Spotify, [practice] for the rest.

| Where | Target | Quieter songs | Notes | Checked |
|---|---|---|---|---|
| **Spotify** | -14 LUFS (Loud setting -11, Quiet -19) | raised, but only until the true peak reaches -1 dB; in Loud, a limiter is applied instead | whole albums keep their relative levels; playlists and shuffle normalize each track. Advises true peak under -1 dBTP, or under -2 if the master is louder than -14 LUFS [manual] | 2026-12-18 |
| **Apple Music** | reported about -16 LUFS, by Sound Check | reported turned down only | Apple publishes no target number; Apple Digital Masters asks for 24-bit sources and no audible clipping | 2026-12-18 |
| **YouTube** | reported about -14 LUFS | not raised | "Stats for nerds" shows how much a video is turned down | 2026-12-18 |
| **Tidal, Amazon Music, Deezer** | reported about -14 to -15 LUFS | varies | none publishes a number in its own documentation, as far as found | 2026-12-18 |
| **AES TD1008** (recommendation for streaming) | -16 LUFS for music, track normalized; album normalized where practical | | an Audio Engineering Society recommendation, not a service's behaviour [standard] | 2026-12-18 |
| **EBU R128** (European broadcast) | -23 LUFS, within 0.5 LU; true peak at most -1 dBTP | | TV and radio programmes, not music releases [standard] | 2026-12-18 |
| **ATSC A/85** (US broadcast) | -24 LKFS, within 2 LU | | LKFS is the same unit as LUFS [standard] | 2026-12-18 |

## How loud to master

There is no single right number. Choose for the music, then check what each destination will do. [practice]

| Music | Integrated | Why |
|---|---|---|
| Classical, jazz, acoustic, film | -18 to -14 LUFS, true peak -1 dBTP | dynamics are the point; normalization raises it on most services anyway |
| Pop, rock, hip hop for streaming | -14 to -9 LUFS, true peak -1 dBTP | -14 matches the most common target with no turn-down; louder is normal in these styles and survives being turned down if the limiting is clean |
| EDM, club | -9 to -6 LUFS, true peak -1 dBTP | DJs and club systems play files as they are, without normalization; the style expects density |
| Broadcast | -23 or -24 LUFS | the broadcaster's specification |

- **Loudness the music cannot carry sounds worse after normalization:** a squashed master turned down to -14 sounds smaller
  than a dynamic one at -14. Compare masters at matched loudness ([fair comparisons](../mixing/mix-workflow.md#fair-comparisons)).
- **Keep the true peak at or below -1 dBTP** for anything going to lossy streaming: encoding to AAC, MP3 or Ogg raises peaks.
  Louder masters may need -2. [manual]
- **Loudest section:** one mastering engineer advises keeping the loudest short-term loudness no higher than about -10 LUFS-S
  for music that should keep its punch after normalization. [practice]
- **An album** is mastered as a whole: songs sit relative to each other as the album wants (a ballad quieter than the single),
  not each at the same number.

## Sources

- ITU-R BS.1770, the loudness and true-peak algorithm. https://www.itu.int/rec/R-REC-BS.1770
- EBU R128 (version 5.0, November 2023) and EBU Tech 3341 and 3342. https://tech.ebu.ch/publications/r128
- Spotify for Artists, "Loudness normalization", read 2026-12-18.
  https://support.spotify.com/us/artists/article/loudness-normalization/
- Ian Shepherd's summary of AES TD1008. https://productionadvice.co.uk/td1008/
- Production Expert, on AES TD1008. https://www.production-expert.com/production-expert-1/aes-update-loudness-recommendations-for-audio-only-streaming
- Apple, "Apple Digital Masters". https://www.apple.com/itunes/docs/apple-digital-masters.pdf
- Ian Shepherd on loudness and dynamics, Sound On Sound. https://www.soundonsound.com/techniques/ian-shepherd-loudness-dynamics
