---
title: The master chain
description: Mastering a stereo mix step by step - preparing the mix, listening and references, corrective and tonal EQ, compression, saturation, stereo and mid-side work, limiting, and checking the result - with how much of each is usually enough. Read when mastering a song, or when preparing a mix for someone else to master.
section: mastering
kind: guide
tags: [mastering, eq, compression, limiting, mid-side, chain]
status: current
updated: 2026-12-18
---

# The master chain

On a whole mix, small moves are big: 1 dB of EQ changes every part at once. Most masters use a few processors gently, not
many hard. [practice]

## Preparing the mix

What a mix should be before mastering, whoever masters it. [practice]

- **Peaks under about -3 to -6 dBFS,** no limiter or clipper on the master bus, at the session's sample rate, 24-bit or 32-bit
  float ([mix workflow](../mixing/mix-workflow.md#order-of-work)).
- **Gentle mix-bus processing is fine** if it is part of the sound; say so, and offer a version without it.
- **Leave the start and end:** a little silence before the first sound and all of the last tail, so fades can be set in
  mastering.
- **Name the references** and the destination: streaming, club, vinyl.

## The chain

A common order. Each step is optional; skip what the mix does not need. [practice]

| Step | Does | How much |
|---|---|---|
| **1. Listen** | the whole song, at matched loudness against references, before touching anything | write down the three biggest differences |
| **2. Corrective EQ** | removes problems: a resonance, a boomy note, rumble below 20 to 30 Hz | narrow cuts, 1 to 3 dB; if more is needed, fix the mix |
| **3. Compression** | glues, controls the loudest moments, adds density | 1.5:1 to 2:1, slow attack (10 to 30 ms or more) so transients pass, release by the groove; 1 to 2 dB of reduction |
| **4. Tonal EQ** | shapes the overall balance toward the references | broad shelves and bells, 0.5 to 2 dB: a high shelf for air, a low shelf for weight |
| **5. Saturation** | density, warmth, a little loudness without limiting | subtle: felt, not heard |
| **6. Stereo** | width and the low end's mono | mono below 100 to 150 Hz if the mix's low end wanders; a touch of side lift above 5 kHz for air, carefully |
| **7. Limiter** | the final loudness and the ceiling | ceiling -1 dBTP; 1 to 4 dB of gain reduction on peaks; more is a choice for loud styles |
| **8. Dither** | when reducing bit depth for a delivery file | once, last ([delivering](delivering.md#dither)) |

## Multiband and dynamic tools

- **Multiband compression** compresses bands separately: tames a bass that jumps on certain notes, or harsh moments in the
  upper mids, without touching the rest. Use it to fix, not to restyle. [practice]
- **Dynamic EQ** is often cleaner than multiband for one problem band: it moves only when the problem appears.
- **Mid-side EQ** treats the centre (vocal, kick, bass, snare) and the sides (guitars, pads, reverbs) separately: brighten the
  sides without making the vocal harsh, or clear mud from the sides alone.

## Limiting well

- **Two stages gently** (a clipper or a first limiter taking 1 to 2 dB, then the final limiter 1 to 2 dB) often sound cleaner
  than one stage taking 4. [practice]
- **Listen for** dulled transients, pumping, distortion on the bass, and a chorus that no longer lifts above the verse.
- **Turn the limited version down** to the original's loudness and compare: if it sounds smaller, back off
  ([fair comparisons](../mixing/mix-workflow.md#fair-comparisons)).
- **Oversampling** and **true-peak** mode keep peaks between samples under the ceiling ([loudness](loudness.md#measuring-it)).

## Checking the master

| Check | Looking for |
|---|---|
| Integrated loudness, true peak, PLR | on the targets chosen ([how loud](loudness.md#how-loud-to-master)) |
| Loudest short-term loudness | the chorus or drop not crushed |
| Start and end | clean fades, no clicks, no cut tails |
| Mono, phone, earbuds, car | the low end and the lead survive |
| Against the references, matched | tone, width, punch |
| Lossy preview | encode to AAC or MP3 and listen: no new distortion, peaks still under 0 |
| An album in order | songs sit together; transitions and gaps right |

## Mastering with an agent

An agent can measure loudness and balance, compare sections, catch peaks, and propose a chain with its reasons. It should
not claim a master sounds good: say what was measured, and leave the judgment to the person's ears on their speakers.

## Sources

- Ian Shepherd on loudness and dynamics, Sound On Sound. https://www.soundonsound.com/techniques/ian-shepherd-loudness-dynamics
- Bob Katz, "Mastering Audio: The Art and the Science", Focal Press.
- iZotope, mastering guides. https://www.izotope.com/en/learn.html
