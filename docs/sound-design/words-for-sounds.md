---
title: Words for sounds
description: What people mean in the sound when they ask for something bright, dark, warm, harsh, thick, thin, metallic, punchy, far away, close, underwater or lo-fi, and the first move for each. Read when a person describes a sound in words, or says a sound is wrong without saying how.
section: sound-design
kind: reference
tags: [timbre, vocabulary, brightness, warmth, distance, perception]
status: current
updated: 2026-12-18
---

# Words for sounds

People describe sounds in words, and the words mean fairly consistent things in the spectrum and in time. When a word is
not on this list, ask for a song where the sound appears, or offer two versions to choose between.

## What a word asks for

| Word | What it is in the sound | First move |
|---|---|---|
| **bright / dark** | how high the weight of the spectrum lies (its centroid). A higher note is brighter only because it moves that weight up [study] | the filter's cutoff, or the octave |
| **harsh, rough / soft, round, warm** | strong upper partials against weak ones. "Warm" goes with soft and round more than with dark [study] | low-pass at 1 to 3 kHz with a gentle slope; less distortion; a little 2nd-harmonic saturation |
| **thick, full, deep / thin, light** | partials slightly out of tune, a moving spectrum, low notes, energy at 100 to 300 Hz [study] | unison with a little detune; a second oscillator an octave down; less high-pass |
| **muddy, boomy** | too much at 150 to 500 Hz, or several parts there at once | cut 200 to 400 Hz; move a part an octave ([arranging](../writing/arranging.md)) |
| **boxy, honky** | a peak around 300 to 800 Hz, or around 1 kHz | cut there with a narrow EQ |
| **nasal** | a peak at about 1 to 2 kHz | cut there; or use it on purpose, with a band-pass |
| **metallic** | partials out of tune with each other, strong highs, a long ring [study] | inharmonic FM ratios, comb filters, high resonance; remove these to take it away |
| **punchy** | a fast, strong attack against a shorter body: the first 5 to 30 ms stand out | shorter attack and decay; a compressor with a slow attack ([dynamics](../mixing/dynamics.md)) |
| **soft, gentle** | slow attack, few highs, little dynamics | attack of 10 to 50 ms; low-pass; velocity lower |
| **pulsing / gritty** | level moving under about 20 times a second is a pulse, strongest near 4 Hz; 20 to 300 times is roughness, strongest near 70 Hz [study] | an LFO on level in tempo for pulse; distortion or audio-rate modulation for grit |
| **wide, big** | the two sides different: detune, stereo delay, chorus, reverb | unison spread, chorus, a short stereo delay; keep the low end in the middle |
| **far away** | quieter, and more reverberant sound against direct sound: indoors that is the main cue. Dullness only tells distance beyond about 15 m [study] | level down, reverb send up. Dulling the highs is a mixing habit that helps [practice] |
| **close, intimate** | dry, detailed, with more highs and the low end of proximity | no reverb, or reverb that starts 80 to 120 ms late; a lift at 5 to 10 kHz [practice] |
| **underwater, muffled** | low-pass at about 300 to 500 Hz, often with slow chorus | steep low-pass; chorus near 4 Hz; reverb [practice] |
| **telephone, radio** | band-limited to about 300 Hz to 3.4 kHz [standard] | band-pass or high-pass plus low-pass; a little distortion |
| **lo-fi, vintage, dusty** | fewer bits, gentle low-pass, saturation, noise, wow and flutter | bit reduction, low-pass at 5 to 10 kHz, vinyl or tape noise, slow pitch drift ([effects](effects.md)) |
| **airy, breathy** | energy above about 10 kHz; noise in the sound | a shelf lift at 10 to 12 kHz; layer filtered noise |
| **glassy, shimmering** | bright, clean, with high inharmonic or octave-up partials | FM with high ratios; reverb with pitch shift up an octave |
| **aggressive, angry** | distortion, fast attacks, lots of 2 to 5 kHz | drive; upper-mid presence; mono and loud |
| **cold, clinical** | clean, bright, static, no drift | remove saturation and detune; the opposite of warm |

Sources for the [study] rows are listed below; where research found no consistent meaning, the row says [practice].

## When a sound is wrong

Change things in this order, and stop at the first that works. [practice]

1. **The note or octave.** A sound in the wrong register is masked or harsh whatever else is done.
2. **The filter.** Up an octave for dull, down an octave for harsh.
3. **The envelopes.** Too long blurs, too short clicks.
4. **The effects.** Too much reverb is the most common reason a sound seems far, washed out or weak.
5. **The level,** last. Louder only seems better for a moment: listeners prefer the louder of two versions even when it is
   worse. Compare at matched loudness ([mix workflow](../mixing/mix-workflow.md)).

| Said | Try |
|---|---|
| Harsh, busy on top | cutoff down an octave; halve the distortion's mix |
| Dull | cutoff up an octave before reaching for EQ |
| Lost in the mix | another octave, or off the others' beats, before louder |
| Thin | add an octave below, or energy at 100 to 300 Hz |
| Stands still | an LFO at 0.1 to 0.3 Hz on the cutoff, small |
| Comes in late | shorter attack, or start the note earlier |
| Cancels in mono | narrow the unison, or less stereo spread |

## Sources

- Schubert and Wolfe, on brightness and the spectral centroid, 2006. https://www.phys.unsw.edu.au/jw/reprints/SchubertWolfe06.pdf
- Zacharakis, Pastiadis and Reiss, "An interlanguage study of musical timbre semantic dimensions", Music Perception, 2014.
  https://joshreiss.github.io/documents/2014/Zacharakis%20Pastiadis%20Reiss%20-%20Music%20Perception.pdf
- Siemens on fluctuation strength and roughness.
  https://community.sw.siemens.com/articles/en_US/Knowledge/sound-modulation-metrics-fluctuation-strength-and-roughness
- Kolarik and others, "Auditory distance perception in humans", 2016. https://pmc.ncbi.nlm.nih.gov/articles/PMC4744263
- Paul White, on depth in the mix, Sound On Sound. https://www.soundonsound.com/techniques/creating-sense-depth-your-mix
