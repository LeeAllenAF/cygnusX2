---
title: Listening with numbers
description: What CygnusX2's listen measures - peak, RMS, loudness in LUFS, energy in eight bands, where sound starts and ends - and how an agent judges levels, balance, masking, the low end and sections from those numbers, with what numbers cannot tell. Read before using listen to check a sound, a part or a mix.
section: mixing
kind: guide
tags: [listen, metering, agents, loudness, spectrum, analysis]
status: current
updated: 2026-12-18
---

# Listening with numbers

An agent working in CygnusX2 cannot hear. It can **listen**: the agent port renders the mix, or one track alone, silently and
offline, and answers with numbers ([working with AI agents](../using/agents.md)). This page says what the numbers are and
how to judge a mix with them. A person's ears decide; numbers find problems and confirm fixes.

## What listen gives

Ask for up to 30 seconds (4 by default), from a position in ticks (960 to a quarter note), of the mix or of one `track`.
With `file`, it also writes a 32-bit float WAV.

| Field | Is | Read it as |
|---|---|---|
| `silent` | nothing reaches -60 dBFS | the track or section makes no sound: a wrong note range, a muted strip, a region elsewhere |
| `peakDb` | each channel's highest sample, in dBFS | above 0, it will clip at the output or in a fixed-point file. It is a **sample** peak: the true peak can be 1 to 3 dB higher in loud material ([levels](levels-and-gain-staging.md#decibels)) |
| `rmsDb` | each channel's average level | the two channels far apart: the part or mix leans to one side |
| `loudnessLufs` | integrated loudness per ITU-R BS.1770, gated; empty when silent | how loud it sounds over the whole window; the number to compare parts, sections and versions by. There is no short-term or momentary reading: for a 3 s short-term figure, listen to 3 s ([loudness](../mastering/loudness.md)) |
| `bands` | energy in eight bands, sub to air, in dB and as a percent of the total | where the weight of the sound lies ([the bands](frequency-and-eq.md#the-bands)) |
| `start`, `end` | where the sound first and last reaches -60 dBFS, in seconds and ticks | late or early entries, tails that ring on, a note that never sounds |

The bands are the average spectrum over the whole window, unweighted: low bands hold more energy than high ones in almost all
music, so the percentages always lean low. Compare them, never read them alone. [inferred]

## How to judge

**Compare, do not target.** There is no right number for the bass band. There are right differences: this track against that
one, the chorus against the verse, after a change against before. [inferred]

| Question | Listen to | Judge by |
|---|---|---|
| Is it too loud to work on? | the mix, at the fullest section | peaks above about -6 dBFS, or loudness above about -14 LUFS: turn tracks down, not the master ([headroom](levels-and-gain-staging.md#headroom)) |
| Does a part sit under the lead? | each track alone, same window | the lead's loudness some dB above the parts it should lead; then the mix, with and without the part |
| Are two parts masking? | each alone | both strongest in the same band, within a few dB: move one an octave or cut one there ([masking](frequency-and-eq.md#masking)) |
| Is the low end clean? | kick and bass alone, then together | together, the bass band must have at least as much as the stronger alone; less means they cancel ([the low end](low-end.md#kick-and-bass)) |
| Is the mix muddy? | the mix | the low-mid band rising against bass and mid as parts are added; find which track brings most there |
| Is it harsh or dull? | the mix, against an earlier version | presence and brilliance against mid, before and after the change |
| Does the chorus lift? | verse and chorus, same length | the chorus louder by 1 to 3 LU, or the same loudness with more in sub, bass and the top bands: lift by parts, not level ([arranging](../writing/arranging.md#energy-over-a-song)) |
| Does the drop land? | the build's last bars and the drop's first | the sub and bass bands jump in the drop; loudness about the same or a little up |
| Does a note sound where written? | the track, from the region's start | `start` at the note's position; `end` where its release should finish |
| Did my change do anything? | the same window, before and after | any difference; if none, the change touched something that does not sound |

## How to listen well

- **Same window for every comparison.** Same `from`, same `seconds`. Loudness over a window with a silent bar in it reads
  lower.
- **Whole bars.** Start on a bar and listen to 2, 4 or 8 bars, so a pattern is measured whole. At 120 BPM, 8 bars is 16 s.
- **One change at a time.** Listen, change one thing, listen again.
- **Alone, then together.** A track alone says what it is; the mix says what is left of it.
- **Say what you measured.** "The bass band rose 4 dB and the kick's low end no longer cancels" is a claim a person can check.
  "It sounds better" is not, from numbers.

## What numbers cannot tell

- **Whether it is good.** Feel, taste, emotion, whether a part is interesting.
- **Pitch and harmony.** Bands are too wide to name notes or hear a wrong one.
- **Time inside the window.** A sound that is loud in one bar and quiet in the next averages out; listen in shorter windows
  to find where.
- **Stereo image.** Peak and RMS per channel show a lean, not width or mono compatibility.
- **Distortion and clicks,** unless they are big enough to move peak or the top bands.

So: use numbers to catch the mistakes that are measurable, and say plainly to the person what was measured and what still
needs their ears.
