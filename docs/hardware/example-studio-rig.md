---
title: The example studio rig
description: A real rig described as a worked example - an Akai MPK49, a PreSonus Studio 68c and a Strymon TimeLine on an effects loop, with its wiring, clock, levels and what the earlier app did with MIDI. Read to see what describing a rig involves.
section: hardware
kind: rig
tags: [rig, example, effects-loop, midi-clock, levels]
status: current
updated: 2026-12-17
---

# The example studio rig

The rig CygnusX2's earlier version, Junk Synth, was built and played on. Facts labelled **[rig]** on the device pages were seen
here. It shows what a [rig](rigs.md) description has to hold.

| Device | Role | State |
|---|---|---|
| [PreSonus Studio 68c](devices/presonus-studio-68c.md) | Audio interface | In use |
| [Akai MPK49](devices/akai-mpk49.md) | Keyboard and controller | In use |
| [Strymon TimeLine](devices/strymon-timeline.md) | Delay, on an effects loop | In use |
| [Fractal Axe-Fx II](devices/fractal-axe-fx-ii.md) | Amp and effects processor | Planned |
| [Novation Launchpad](devices/novation-launchpad.md) | Pads with lights, for playing live | Owned; model unknown, never tried |

## How it is connected

```
                    USB                              USB
  MPK49  <----------------------->  Computer  <------------------>  Studio 68c
    |                              the app                           |  |  |
    | MIDI OUT (see below)                               outs 1+2 ---+  |  |
    v                                                    to monitors    |  |
  TimeLine  <---------------- outs 3+4 (loop send) ---------------------+  |
    |                                                                      |
    +------------------------ ins 3+4 (loop return) ----------------------+

  Studio 68c inputs 1 and 2: capture
```

| Signal | Path |
|---|---|
| Notes, knobs, pads | MPK49 → its `Akai MPK49` input → the app |
| Clock for the keyboard's arpeggiator | the app → the `Akai MPK49` output → MPK49, with its MIDI CLK on External |
| Clock, TimeLine presets and knobs | the app → `MIDIOUT2 (Akai MPK49)` → the MPK49's MIDI OUT socket → TimeLine |
| Sound | the app → 68c outputs 1+2 → monitors |
| Effects loop | the app → 68c outputs 3+4 → TimeLine → 68c inputs 3+4 → the app |

The app is the clock master. The keyboard doubles as a MIDI interface: its second port leaves by its 5-pin MIDI OUT socket,
which reaches the TimeLine.

## Levels

| Device | Highest level | Loop output that can never overload it |
|---|---|---|
| Studio 68c line outputs | +18 dBu out | |
| Studio 68c line inputs | +22 dBu in, at lowest gain | |
| TimeLine inputs | +8 dBu in | **-10 dB** |
| Axe-Fx II rear inputs | +20 dBu in | 0 dB |

## What the earlier app did with MIDI

| | |
|---|---|
| Received | Notes, pitch bend, sustain, channel aftertouch, mod wheel (CC 1), any linked CC or note, clock and start/stop |
| Could not link | CC 0, 6, 32, 38, 96–101, 120 and up |
| Ignored | Program change, SysEx, NRPN, MMC |
| Sent to its MIDI output | Clock, start, stop and continue only |
| Sent to the port for outside gear | Its own clock, TimeLine presets, and the TimeLine's knobs when they were turned |

## Can each device be controlled, and read?

| Device | From the computer | Back to the computer |
|---|---|---|
| [MPK49](devices/akai-mpk49.md#what-the-computer-can-send-and-read) | Clock and whole presets. No banks, lights or display | Playing controls and transport. Bank buttons: nothing documented; the control bank can be worked out |
| [TimeLine](devices/strymon-timeline.md#what-the-computer-can-send-and-read) | Presets, every knob and parameter, bypass, looper, footswitches | Its settings, but only with its MIDI OUT connected, which it is not here |

## Known problems

- Do not open the MPK49's ports from test tools while someone is playing: it can
  [go silent](devices/akai-mpk49.md#known-problems).
