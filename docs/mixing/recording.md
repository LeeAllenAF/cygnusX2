---
title: Recording
description: Getting sound in cleanly - input levels, bit depth and sample rate, buffer size and latency, monitoring, microphone types and placement, DI for instruments, the room, phase between microphones, and doing takes. Read before recording anything into CygnusX2, or when a recording is noisy, distorted, late or thin.
section: mixing
kind: guide
tags: [recording, input-level, latency, microphones, di, phase, monitoring]
status: current
updated: 2026-12-18
---

# Recording

A good recording of a good performance is worth more than any processing after it. How CygnusX2 records today is on
[using CygnusX2](../using/README.md#what-it-does-today).

## Levels

- **At 24 bits, record with peaks around -12 to -6 dBFS** and the average near -18 dBFS. There are more than 100 dB above the
  noise, so there is nothing to gain by recording hot, and a lot to lose to one loud note. [practice]
- **Set the level on the loudest part** of the performance, played as loud as it will be played in the take.
- **Clipping at the input cannot be undone.** If a take clips, record it again lower.
- **Set gain at the preamp,** not after: the interface's input gain is the gain stage that matters
  ([levels and gain staging](levels-and-gain-staging.md)).

## Bit depth and sample rate

| | Use | Why |
|---|---|---|
| **24-bit** | always, for recording | about 144 dB of range in theory, more than any converter delivers; 16-bit (96 dB) is for delivery only [standard] |
| **32-bit float** | inside the software, and for files that may go over 0 dBFS | cannot clip in the file; CygnusX2's engine and its `listen` files are float |
| **44.1 kHz** | music for streaming and CD | the CD rate [standard] |
| **48 kHz** | music and anything for video | the video and broadcast rate [standard] |
| **88.2 / 96 kHz** | optional | less aliasing in some processing, more disk and CPU; no audible gain for most listeners [practice] |

Pick one rate per project and keep it. A file at another rate is converted when imported.

## Latency and buffers

Latency is the delay from playing to hearing. Its main part is the **buffer**: buffer size divided by sample rate, once on the
way in and once on the way out, plus the converters and driver. [inferred]

| Buffer | At 48 kHz, one way | Feels |
|---|---|---|
| 32 samples | 0.7 ms | immediate; heavy on the computer |
| 64 | 1.3 ms | immediate |
| 128 | 2.7 ms | fine for playing |
| 256 | 5.3 ms | playable; some players notice |
| 512 | 10.7 ms | noticeable when playing; fine for mixing |
| 1024 | 21.3 ms | mixing only |

- **Small buffers to record and play,** large ones to mix. Under about 10 ms round trip most players feel no delay; sound
  travels about 3.4 m in 10 ms, the distance from an amp. [practice]
- **On Windows, ASIO** drivers give the lowest latency. CygnusX2 shows its **load**: how much of each block's time the engine
  needs. Over 100% the sound breaks up: choose a larger buffer.
- **Latency compensation:** the software should move a take earlier by the measured round trip. CygnusX2 does not yet, so
  takes land a few milliseconds late ([using CygnusX2](../using/README.md#playing-it)).

## Monitoring

- **Direct monitoring** on the interface sends the input straight to the headphones with no latency, without effects.
- **Software monitoring** (CygnusX2's F3) plays the input through the track, with its effects, after the buffer's delay.
- **Not both.** Hearing the direct sound and the software sound together is a short echo, or a comb-filtered thin sound.
- **Closed headphones** for singers and players near a microphone, so the click and backing do not leak into the take.

## Microphones

| Type | Sounds | Good for |
|---|---|---|
| **Dynamic** | robust, focused, rejects the room | loud sources: guitar amps, snares, toms, live vocals |
| **Large-diaphragm condenser** | detailed, full, flattering | vocals, acoustic instruments, voice-over; needs phantom power (48 V) |
| **Small-diaphragm condenser** | accurate, fast transients | acoustic guitar, overheads, piano, strings |
| **Ribbon** | smooth, dark, natural highs | guitar amps, brass, room sound; fragile, and some are damaged by phantom power |

**Polar patterns:** cardioid hears the front and rejects the back (the default); figure-8 hears front and back, rejects the
sides; omni hears everything, natural but roomy.

**Placement** changes the sound more than the choice of microphone. [practice]

- **Closer** is drier, bassier (the **proximity effect** of directional microphones), and louder against the room.
- **Off axis** is darker. A guitar amp sounds bright at the centre of the cone and darker toward its edge.
- **Vocals:** 15 to 30 cm away, a pop filter in front.
- **Acoustic guitar:** 15 to 30 cm from where the neck meets the body, not at the sound hole, which booms.

## DI

A **DI** (direct input) records an electric guitar, bass or synth straight into the interface's instrument input, with no
microphone and no room. Clean, quiet, and can be re-amped later. Record a DI beside a microphoned amp and choose, or blend,
in the mix.

## The room

An untreated room colours both recording and listening: reflections from walls comb-filter the sound, and bass builds up in
corners. [practice]

- **Record in the deadest space available:** a room full of soft furniture, a closet of clothes, a duvet behind the singer.
- **Avoid the middle of a small, bare room** and close parallel walls.
- **For mixing,** speakers in an equilateral triangle with the ears, away from the wall behind them, and absorption at the
  first reflection points on the side walls and ceiling.

## Phase between microphones

Two microphones on one source hear it at different times. Where their signals arrive out of step, frequencies cancel: the
sound goes thin.

- **The 3:1 rule:** the second microphone at least three times as far from the first as the first is from its source. [practice]
- **Check polarity:** flip one microphone's polarity and keep whichever sounds fuller. A snare miked top and bottom always
  needs one flipped.
- **Align:** move one track a fraction of a millisecond so the waves line up. Sound travels about 0.34 m in 1 ms.

## Takes

- **Record several takes** and choose, or **comp** the best phrases of each into one.
- **A click** or a guide track keeps takes in time, so they can be edited and comped. Some music breathes better without one.
- **Name and keep everything.** Disk is cheap; a lost take is not.

## Sources

- Sound On Sound, on microphones and recording. https://www.soundonsound.com/techniques
- Wikipedia, "Proximity effect (audio)". https://en.wikipedia.org/wiki/Proximity_effect_%28audio%29
- Produce Like A Pro, "Gain staging for modern recording". https://producelikeapro.com/blog/gain-staging-modern-recording/
