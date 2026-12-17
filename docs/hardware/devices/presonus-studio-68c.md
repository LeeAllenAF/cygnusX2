---
title: PreSonus Studio 68c
description: Inputs, outputs, levels and extra connections of the Studio 68c audio interface, with measured levels of an effects loop through it. Read when wiring it up or setting levels.
section: hardware
kind: device
tags: [audio-interface, levels, effects-loop, midi, spdif]
status: current
updated: 2026-12-17
maker: PreSonus
model: Studio 68c
device_type: audio-interface
tried: yes
---

# PreSonus Studio 68c

The audio interface. Labels such as **[manual]** are explained in [the labels](../README.md#how-sure-each-fact-is). Page numbers are the ones
printed in the manual for the Studio 26c and 68c.

## Inputs and outputs [manual p. 4–6, 27–28]

| | Inputs 1, 2 (front) | Inputs 3, 4 (back) |
|---|---|---|
| XLR | Microphone | Microphone |
| 1/4-inch | Line or instrument, chosen with the **Input Source** button | **Always line level.** There is no switch, and none is needed |

| | Highest level | Gain range |
|---|---|---|
| Line in | +22 dBu at lowest gain | 40 dB |
| Microphone in | +16 dBu at lowest gain | 80 dB |
| Instrument in | +15 dBu at lowest gain | 80 dB |
| Line out 1–4 | +18 dBu | |

- Line inputs: 10 kΩ, balanced TRS. Clip light at -0.5 dBFS.
- The gain knobs are the only level control for the inputs. Nothing in the manual sets a level for the inputs or for outputs 3+4 in software.
- The **Main** knob turns down outputs 1+2 only. Outputs 3+4 always run at full level, so the level you allow on the loop send is what the
  pedal gets. (In the earlier app, Junk Synth, that was the loop's **Max output**.)
- **Direct Monitor** mixes the inputs into the main outputs. Leave it off with the effects loop, or the return is heard twice.

## Other connections

- A breakout cable carries 5-pin MIDI in and out, and S/PDIF in and out: 2 channels, up to 24-bit / 96 kHz. **[manual p. 7]**
- It can follow an outside clock: **Clocksource** in Universal Control is Internal or External S/PDIF. **[manual p. 11]**
- Loopback of other programs' sound arrives on driver inputs 7+8 or is mixed into 1+2. **[manual p. 12]**

## Levels of the effects loop, measured [rig]

A 1 kHz tone at -40 dBFS on outputs 3+4, through the [TimeLine](strymon-timeline.md) and back to inputs 3+4, read through Windows audio without Junk Synth running:

| TimeLine | Gain knobs at minimum | At maximum |
|---|---|---|
| Dry signal only (NORMAL, MIX at zero) | -71 / -69 dBFS | |
| Echoes, MIX all the way up | about -83 dBFS | about -44 dBFS |

- So the path loses about 30 dB at minimum gain, and the echoes about 43 dB. From the specifications we expected 10 dB or so; the rest is **unexplained**,
  but clean: no hum, both sides alike, and the same tone on outputs 1+2 does not come back at all.
- The knobs add about 40 dB and no hiss that mattered. **For echoes they belong near maximum.**
- A very low Return figure is therefore normal at low gain. It does not mean that something is disconnected.

Starting point: TimeLine on KILL with MIX up, loop **Max output** -4 dB, gain knobs near maximum, **Return** 0 dB (these loop settings are Junk Synth's). In the
[example studio rig](../example-studio-rig.md) the Return figure then read -54 dB on a chord, and the TimeLine was heard well at normal volume, with all other effects off **[rig]**. The measurements above
had suggested about -15 dB, and the knobs were at maximum, so some 40 dB are **unexplained**. Go by ear, not by this figure. If it ever needs
solving, start with what differed: the measurements went through Windows audio, Junk Synth used ASIO. Send the same tone through ASIO and compare.
In Junk Synth, the loop's **Gain** came last and turned the return down too, so check the gain in your app first if everything is quiet.

**Never press Direct Monitor (Mon) with the gain knobs up.** It feeds back through the pedal at once **[rig]**.

## Source

- [Studio 26c and Studio 68c owner's manual](https://img.audiomania.ru/data/presonus_studio_26c.pdf), PreSonus, as hosted by a shop
