---
title: Fractal Audio Axe-Fx II
description: How the Axe-Fx II amp and effects processor can be connected and controlled by MIDI, including scenes, controller numbers and SysEx. Read before connecting it.
section: hardware
kind: device
tags: [amp-modeller, midi, sysex, presets, scenes]
status: current
updated: 2026-12-17
maker: Fractal Audio
model: Axe-Fx II
device_type: amp-modeller
tried: no
---

# Fractal Audio Axe-Fx II

A guitar amp and effects processor. The unit in the [example studio rig](../example-studio-rig.md) is an **Axe-Fx II Mark II** (as reported by the person who has it), **not connected yet**. Nothing on this page has been tried on that rig. Labels such
as **[manual]** are explained in [the labels](../README.md#how-sure-each-fact-is).

## Find out first

| Question | Why it matters |
|---|---|
| Which firmware? | The manual used here is marked "Q7.0". The SysEx notes were tested by others on an XL that reported firmware 32.00 |
| What is it for: processing the synth, or guitar? | Decides how to connect it, see [below](#ways-to-connect-it) |

## At a glance [manual]

| | Mark II | XL, XL+ |
|---|---|---|
| Presets | 384 (banks A–C) | 768 (banks A–F) |
| MIDI sockets | IN, shared OUT/THRU | IN, OUT, THRU |
| Pedal jacks | 1 | 2 |

| All models | |
|---|---|
| Scenes | 8 per preset. They switch bypass, X/Y and levels without loading a preset |
| Analog in | Front (guitar) +16 dBu max; rear +20 dBu max, 1 MΩ |
| Analog out | +20 dBu max, 600 Ω. XLR and jack for output 1 |
| Digital | S/PDIF and AES, one at a time, **48 kHz only** |
| USB audio | 2 channels in, 4 out, 24-bit, **48 kHz only** |
| MIDI IN | 7-pin socket that also takes an ordinary 5-pin plug. Pins 6 and 7 carry power for a foot controller |

**On the Mark II** the one OUT/THRU socket does both jobs: *MIDI thru* decides whether it also passes on what arrives at MIDI IN.
If other equipment is chained after it, its own SysEx answers go down the same cable.

## Ways to connect it

In the example rig the 68c's four analog inputs and outputs are all spoken for: 1+2 monitors and capture, 3+4 TimeLine.

| Way | How | Good | Catch |
|---|---|---|---|
| **A. Swap with the TimeLine** | Analog, 68c 3+4 | Worked with the earlier app, Junk Synth, as it was | One or the other |
| **B. Chain with the TimeLine** | 68c 3+4 → Axe-Fx → TimeLine → 68c 3+4 | Worked with Junk Synth as it was, two effects | Needs *Series*, or no dry sound anywhere. Axe-Fx out reaches +20 dBu and the TimeLine takes +8, so turn the output down |
| **C. TimeLine inside the Axe-Fx** | TimeLine on the Axe-Fx's OUTPUT 2 / INPUT 2, with an FX Loop block in each preset | The TimeLine can sit anywhere in the chain | Every preset needs the block; the same level warning |
| **D. Digital, S/PDIF** | 68c S/PDIF both ways | A second loop, no extra conversion | See below |
| **E. USB audio** | The Axe-Fx as its own sound device | No cables | Not advised: two devices with separate clocks, and the driver trouble below |

For A to C the levels are easy on the way in: the 68c's +18 dBu cannot overload the rear inputs (+20 dBu). On the way back
the Axe-Fx can be louder than the 68c expects, so start with its OUT 1 knob low.

**About D.** The manual asks for the Axe-Fx to be the clock master: the 68c would follow its S/PDIF clock, and the whole example rig would
run at 48 kHz. Its description of the WORD CLOCK setting suggests that the Axe-Fx can also follow the incoming clock. Settle this by
trying. MAIN INPUT SOURCE must be SPDIF/AES, and then the front guitar input is no longer the main input.
The 68c has S/PDIF on its breakout cable and can follow it as a clock, see [its page](presonus-studio-68c.md#other-connections).

For processing the synth, use a preset *without* amp and cab blocks, INPUT 1 LEFT SELECT on REAR and INPUT 1 MODE on STEREO
(the default is guitar: front jack, left only).

## USB on Windows 11

**Expect trouble [community].** Two related projects report that Windows 11 refuses Fractal's driver from 2014 (Device Manager code 52),
so the unit offers no USB MIDI or audio. [AxeTwoDriver](https://github.com/RamonWide/AxeTwoDriver) is an experimental replacement, tested by
its author on one unit. Fractal's manual lists Windows 8 as the newest system.

**A 5-pin cable avoids all of this.** Clock, program changes, CCs and SysEx all work over it. Two-way SysEx needs two cables:
computer OUT → Axe-Fx IN, and Axe-Fx OUT → computer IN. The 68c's own MIDI sockets are free.

## MIDI setup [manual]

I/O menu, MIDI page. Defaults first.

| Setting | Default | Notes |
|---|---|---|
| MIDI channel | 1 | or OMNI. Choose one that neither the MPK49 nor the TimeLine uses |
| Program change | on | |
| Mapping mode | none | *Custom* maps each of 128 programs to a preset and scene |
| Scene revert | off | Off keeps edits when changing scene |
| Ignore redundant PC | off | Off reloads the preset if it is chosen again. Turn on when programs choose scenes |
| Send realtime SysEx | all | Sends tempo and tuner messages from MIDI OUT |
| PC offset | 0 | Added to every incoming program number |
| USB adapter mode | off | On makes it a MIDI interface for the computer |
| MIDI thru | off | Not on XL, which has a THRU socket |

It receives CC, program change, SysEx and clock. It **ignores** notes, velocity, aftertouch and pitch bend, and
never sends clock.

### Clock and tempo

- The tempo follows MIDI clock on MIDI IN or USB by itself; there is no switch. Range 30–250 BPM, whole numbers.
  Expect a tempo such as 120.5 to be rounded.
- Each delay or modulation needs its own TEMPO setting (such as 1/4) to follow.
- A preset whose TEMPO TO USE is *PRESET* sets its own tempo when it loads. Use *GLOBAL* in presets that follow the app's clock.
- Tap tempo is CC 14, and **any value counts as a tap**: a button that sends 127 and 0 taps twice.

### Choosing presets

```
CC 0    = preset / 128       0..2 on the Mark II (0..5 on XL and XL+)
program = preset % 128
```

The bank stays until another is sent. If *Display offset* is on, the display shows one more than the number used here.

### Choosing scenes

| Way | Message |
|---|---|
| Directly | CC 34, value 0–7 for scenes 1–8. Higher values wrap around |
| Next / previous | CC 123 / CC 124, value 64 or more |
| By program | Mapping mode *Custom*, Ignore redundant PC on |

CC 123 is also the standard "all notes off". Any program that sends that on this channel would step the scene, so keep other traffic off it.
Junk Synth refused to learn CC 120 and up.

### Default controller numbers

All can be changed on the I/O menu's CTRL page. 0–63 is off and 64–127 is on, except for volumes, external controllers,
scene select and tempo.

| Function | CC | Function | CC |
|---|---|---|---|
| Input volume | 10 | Looper record | 28 |
| Output 1 volume | 11 | Looper play | 29 |
| Output 2 volume | 12 | Looper once | 30 |
| Bypass | 13 | Looper dub | 31 |
| Tempo tap | 14 | Looper reverse | 32 |
| Tuner | 15 | Looper bypass | 33 |
| **External controllers 1–12** | **16–27** | Looper half / undo | 120 / 121 |
| Scene select | 34 | Metronome | 122 |
| Scene + / - | 123 / 124 | Preset volume + / - | 35 / 36 |

**Preset volume + / - (35, 36) saves the preset** with every unsaved edit in it. Never send these by accident.

| Block bypass | CC | Block bypass | CC | Block bypass | CC |
|---|---|---|---|---|---|
| Amp 1, 2 | 37, 38 | Filter 1–4 | 52–55 | Phaser 1, 2 | 75, 76 |
| Cab 1, 2 | 39, 40 | Flanger 1, 2 | 56, 57 | Pitch 1, 2 | 77, 78 |
| Chorus 1, 2 | 41, 42 | Formant | 58 | Quad chorus 1, 2 | 79, 80 |
| Compressor 1, 2 | 43, 44 | FX loop | 59 | Resonator 1, 2 | 81, 82 |
| Crossover 1, 2 | 45, 46 | Gate 1, 2 | 60, 61 | Reverb 1, 2 | 83, 84 |
| Delay 1, 2 | 47, 48 | Graphic EQ 1–4 | 62–65 | Ring modulator | 85 |
| Drive 1, 2 | 49, 50 | Megatap delay | 66 | Rotary 1, 2 | 86, 87 |
| Enhancer | 51 | Multiband 1, 2 | 67, 68 | Synth 1, 2 | 88, 89 |
| Tone match | 99 | Multi-delay 1, 2 | 69, 70 | Tremolo 1, 2 | 90, 91 |
| Wah 1, 2 | 97, 98 | Parametric EQ 1–4 | 71–74 | Vocoder | 92 |
| | | | | Volume/pan 1–4 | 93–96 |

| X/Y switch (64–127 = X) | CC | | CC |
|---|---|---|---|
| Amp 1, 2 | 100, 101 | Flanger 1, 2 | 110, 111 |
| Cab 1, 2 | 102, 103 | Phaser 1, 2 | 112, 113 |
| Chorus 1, 2 | 104, 105 | Pitch 1, 2 | 114, 115 |
| Delay 1, 2 | 106, 107 | Reverb 1, 2 | 116, 117 |
| Drive 1, 2 | 108, 109 | Wah 1, 2 | 118, 119 |

The manual prints "Multi-Delay 2" for both 69 and 70; the first is surely Multi-Delay 1.

**External controllers** are the proper way to move sounds: in a preset, attach one to a parameter as a *modifier*, with its own
range, curve and damping. Then one CC from the app moves it smoothly, without any SysEx.

## SysEx

Fractal's manual documents only the manufacturer number. The rest is **[community]**: two independent open-source editors agree
on the basics, and one of them was checked against an XL on firmware 32.00. Fractal's wiki has a page on this, which could not be read by a program;
**read it in a browser before writing code**.

```
F0  00 01 74  <model>  <function>  <data ...>  <checksum>  F7
```

- **Model:** `03` Axe-Fx II, `06` XL, `07` XL+. The sources do not list the Mark II separately, so `03` is **[inferred]** for this unit.
  Confirm it first: send function `00` with model `7F`, which any model answers, and read the model byte in the reply.
- **Checksum:** XOR of every byte from `F0` to the last data byte, then AND `7F`.
- **Numbers** are split into 7-bit bytes, lowest first, **except preset numbers**, which go highest first.

| Function | What it does | Data |
|---|---|---|
| `00` | Find the unit | none, model `7F`; answered by `64` |
| `08` | Firmware version | none |
| `14` | Current preset number | none |
| `0F` | Current preset name | none |
| `3C` | Choose a preset | number, 2 bytes, highest first |
| `29` | Scene | 0–7 to choose, `7F` to ask |
| `02` | Read or set a parameter | block (2), parameter (2), value (3), then `00` read or `01` set |
| `2E` | Set a parameter in its own unit | block (2), parameter (2), 32-bit float in 5 bytes |
| `11` | X/Y of a block | block (2), 0 X or 1 Y, then 0 read or 1 set |
| `0E` | State of every block | none |
| `20` | Layout of the grid | none |
| `17` | MIDI channel | none |
| `42` | Say goodbye | none |
| `1D` | **Store a preset. Overwrites** | number, 2 bytes, highest first |

The unit also sends by itself: `10` on each beat, `0D` with tuner readings, `21` when something changes on its front panel, `64`
with a result, where 0 is success.

| Example, for model `03` | Bytes |
|---|---|
| Which scene? | `F0 00 01 74 03 29 7F 50 F7` |
| Choose scene 3 | `F0 00 01 74 03 29 02 2D F7` |
| Choose preset 200 | `F0 00 01 74 03 3C 01 48 73 F7` |
| Firmware version | `F0 00 01 74 03 08 0E F7` |

**Parameter values** run from 0 to 65,534 over the parameter's range; lists use the position. Bypass is parameter 255 of each block.

| Block | Number | Block | Number | Block | Number |
|---|---|---|---|---|---|
| Compressor 1, 2 | 100, 101 | Multi-delay 1, 2 | 114, 115 | Pitch 1, 2 | 130, 153 |
| Amp 1, 2 | 106, 107 | Chorus 1, 2 | 116, 117 | Filter 1, 2 | 131, 132 |
| Cab 1, 2 | 108, 109 | Flanger 1, 2 | 118, 119 | Drive 1, 2 | 133, 134 |
| Reverb 1, 2 | 110, 111 | Phaser 1, 2 | 122, 123 | FX loop | 136 |
| Delay 1, 2 | 112, 113 | Wah 1, 2 | 124, 125 | Synth 1, 2 | 144, 145 |

### Rules before sending SysEx [community]

1. **Reading is not always harmless.** One unit stopped answering until it was power-cycled after being asked for a field that does not exist.
   Never send a number outside the known range, and never scan ranges.
2. Do not send `1D` except on a direct request from the user, naming the slot.
3. Back up with *Fractal-Bot*, Fractal's own tool, before the first experiment. It needs a working MIDI connection both ways.
4. Wait for each answer before the next question. A plain 5-pin cable is slow.
5. Use CCs or external controllers for anything that moves. Keep SysEx for setting up and asking.

## Ideas for CygnusX2

1. **Clock.** It should just work: send clock to the port the unit is on. In Junk Synth the TimeLine already used the second clock port, so
   allow a list of ports, or chain the MIDI: TimeLine MIDI OUT (with its MIDI through on THRU) → Axe-Fx MIDI IN. The chain needs no code.
2. **Preset and scene per sound.** The same feature as [the one for the TimeLine](strymon-timeline.md#ideas-for-cygnusx2), which Junk Synth had. Build it once as
   "external devices": a name, port, channel and bank style, plus a program, and for this unit a scene.
3. **Modulation targets.** Send external controllers 1–4 (CC 16–19) from LFOs, envelopes or the mod wheel.
4. **A second effects loop.** Junk Synth had this: another **Effects loop** could be put on the grid with its channels chosen. That was all way D needed there.
5. **Capture through it.** The synth or a guitar through amp and cab, recorded into a wavetable. Worked in Junk Synth with way A.
6. **The other way round:** its Synth and Pitch blocks ignore notes, so the app cannot play them by MIDI notes.

## Sources

- [Owner's manual, "Q7.0"](https://www.fractalaudio.com/downloads/manuals/axe-fx-2/Axe-Fx-II-Owners-Manual.pdf) (February 2017), Fractal Audio.
  Covers II, Mark II, XL and XL+. MIDI settings p. 150, presets p. 192, CC defaults p. 195, implementation chart p. 197
- Fractal Audio wiki, to be opened in a browser: [MIDI SysEx](https://wiki.fractalaudio.com/wiki/index.php?title=MIDI_SysEx), [MIDI](https://wiki.fractalaudio.com/wiki/index.php?title=MIDI)
- [Axe-Grid](https://github.com/RamonWide/axe-grid) (MIT): an editor with typed messages, hardware notes and a list of unverified points.
  Its block and parameter numbers come from analysing Fractal's editor
- [AxeFx2VirtualPedalboard](https://github.com/laxu/AxeFx2VirtualPedalboard) (MIT): CC to SysEx, with parameter lists
- [AxeTwoDriver](https://github.com/RamonWide/AxeTwoDriver) (MIT): USB on current Windows
- Axe-Fx III projects do **not** apply: its SysEx is different
