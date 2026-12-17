---
title: Strymon TimeLine
description: What the TimeLine delay pedal accepts and sends over MIDI, how to level and clock it as an effects loop, and its preset and SysEx details. Read when connecting it or sending it presets.
section: hardware
kind: device
tags: [delay, effects-loop, midi-clock, presets, sysex]
status: current
updated: 2026-12-17
maker: Strymon
model: TimeLine
device_type: effect
tried: yes
---

# Strymon TimeLine

A stereo delay pedal. In the [example studio rig](../example-studio-rig.md) it is an external effects loop and follows the MIDI clock of the app. Labels such as
**[manual]** are explained in [the labels](../README.md#how-sure-each-fact-is). Unless marked otherwise, everything here
is from the manual, revision H.

## At a glance

| | |
|---|---|
| Delay types | 12: dTape, dBucket, Digital, Dual, Pattern, Reverse, Ice, Duck, Swell, Trem, Filter, Lo-Fi |
| Presets | 200: banks 00–99, A and B in each |
| Looper | 30 seconds, before or after the delay |
| Audio | Stereo in and out, 24-bit / 96 kHz, dry sound stays analog |
| **Highest input level** | **+8 dBu** |
| Impedance | Input 1 MΩ, output 100 Ω |
| MIDI | 5-pin in and out. No USB |
| Power | 9 V DC, centre negative, at least 300 mA. Never more than 9 V |
| Latest firmware | 1.88, April 2020 |

## How it is connected in the example rig

| From | To | Notes |
|---|---|---|
| 68c outputs 3+4 | TimeLine inputs L, R | The loop's send |
| TimeLine outputs L, R | 68c inputs 3+4 | The loop's return |
| MPK49 MIDI OUT | TimeLine MIDI IN | Carries what the app sends to `MIDIOUT2 (Akai MPK49)`: clock and preset changes |

In the earlier app, Junk Synth, the setup was an effects loop on EFFECTS with **Outputs** and **Inputs** on 3+4 and **Parallel**, **ALSO TO** (the gear on the deck, MIDI) set to `MIDIOUT2 (Akai MPK49)`. On the TimeLine: **DRY SIGNAL** on KILL.
The rear **LOOP SWITCH** must be on stereo: in the other position the right jacks become a feedback send and return.

### Level: keep Output at about -10 dB or below

The 68c's line outputs reach about +18 dBu, and the TimeLine accepts at most +8 dBu. In Junk Synth the loop's **Max output** was the
loudest the app would ever send, so **-10 dB could never overload the pedal**. A balanced output into the pedal's
unbalanced input may lose up to 6 dB, so up to about -4 dB can turn out to be clean; go there only by ear.
If the return is quiet, raise **gain knobs 3 and 4 on the 68c**, not Max output; see [its page](presonus-studio-68c.md#levels-of-the-effects-loop-measured-rig).
Junk Synth's **Return** and the TimeLine's Boost (±3 dB) were for the balance.

## Global settings

Hold **VALUE** to open the menu. These apply to every preset.

| Setting | Choices | Recommended in the example rig |
|---|---|---|
| MIDI channel | 1–16 | Any channel the keyboard does not use |
| MIDI CC | on / off | On. Presets 64A and up need CC 0, which this may block **[inferred]** |
| MIDI patch change | on / off | On, for a preset per sound |
| MIDI through | THRU, MERGE, OFF | THRU, if more gear follows. **OFF** to read the pedal, see [below](#what-it-sends) |
| **Dry signal** | NORMAL, KILL | **KILL** with Parallel, NORMAL with Series |
| Bypass | true, buffered | Buffered, so repeats can ring out |
| Spillover | on / off | Lets repeats carry into the next preset, once the current one has been active for 5 seconds |
| MIDI clock sweep | on / off | Whether a tempo change bends the pitch of the repeats |
| MIDI clock reset | on / off | Whether it returns to the clock after someone taps or turns Time |
| MIDI send state | on / off | Sends the preset's CC values out when it loads |
| Preset dump | one, all | Sends presets as SysEx |
| Time display | ms, BPM | |
| Looper | pre / post, level, stop or play on exit | |
| Expression jack | pedal, tap, MultiSwitch modes | |

## What the computer can send and read

In short: nearly everything on the pedal can be set from the computer. Reading it back should work too, but needs a cable that
the example rig does not have.

### What it accepts

| Message | Effect |
|---|---|
| Program change, CC 0 | Chooses a preset, see [choosing presets](#choosing-presets) **[rig]** |
| CC | Knobs, parameters, bypass, infinite repeats, tap and looper, see the [MIDI reference](#midi-reference) |
| Notes | Looper |
| MIDI clock | Delay time **[rig]** |
| Footswitch CCs | Press A, B or TAP from outside, also together, see [footswitches](#footswitches-and-banks) |
| SysEx | Presets; a request for a preset **[community]**; the time in milliseconds **[community]**. See [SysEx](#sysex) |
| VALUE encoder, global menu, lights, display text | No message found. Strymon said in 2021 that VALUE cannot be controlled over MIDI **[community]** |

**Danger: a program change that arrives while the pedal is in its save screen saves to that preset** (firmware 1.23 notes).
Do not choose sounds from the app while saving on the pedal.

### What it sends

All of this leaves by the pedal's **MIDI OUT**, which is not connected in the example rig. None of it has been seen on that rig.

| Event | Sent |
|---|---|
| Loading a preset, with **MIDI send state** on | The CC values of the preset's active parameters |
| Using the controls | MIDI messages "generated by the controls". The manual does not list them; probably the CCs of the [reference](#midi-reference) **[inferred]** |
| Tap | A remote tap message; the 1.84 notes fix a fault in it. Probably CC 93 **[inferred]** |
| **PRESET DUMP** in the global menu | One preset or all, as SysEx |
| Stepping through banks, VALUE, entering a menu | Not documented |

**MIDI through decides what comes out:**

| Setting | Sends its own messages | Passes on what arrives |
|---|---|---|
| THRU | **No** | Yes |
| MERGE | Yes | Yes |
| **OFF** | **Yes** | No |

To read the pedal choose **OFF**: MERGE would also return the app's own clock to it.

### Connecting it for reading

1. Pedal MIDI OUT to a MIDI input of the computer. The 5-pin input on the [68c](presonus-studio-68c.md)'s breakout cable is the natural
   one. The MPK49's MIDI IN should also work, as `MIDIIN3` **[community]**.
2. **MIDI through** on OFF, **MIDI CC** and **MIDI send state** on.
3. Keep the pedal on a **different MIDI channel from the keyboard**. Its knobs use the same numbers as the keyboard's knobs, so on the same
   channel they would move whatever is linked in the app.
4. Junk Synth treated every input as something to play. Showing the pedal's state needs new code that keeps these messages apart.

## Clock

- It follows MIDI clock at its MIDI IN and sets the delay time from it. Confirmed with clock from Junk Synth **[rig]**.
- **MIDI clock is switched on per preset** (VALUE, then PARAMS) since firmware 1.84. A preset that ignores the tempo probably has it off.
- The **Tap division** of the preset turns the beat into a delay time.

| Type | Delay time |
|---|---|
| Most | 60–2,500 ms |
| Lo-Fi | 2–2,500 ms |
| dBucket, single / double range | 40–400 / 80–800 ms |
| dTape, normal / fast | 60–2,500 / 30–1,250 ms |

A quarter note is 60,000 / BPM milliseconds, so dBucket on single can hold it only at 150 BPM and above.

## MIDI reference

### Choosing presets

Presets are numbered in order: 00A, 00B, 01A, 01B ...

```
n       = bank * 2 + (B ? 1 : 0)         0..199
CC 0    = n / 128                        0 for 00A-63B, 1 for 64A-99B
program = n % 128
```

Send CC 0 before every program change. The TimeLine starts in bank 0 and then remembers the last one. Example, preset
70B on channel 5: n = 141, so `B4 00 01` then `C4 0D`.

### Knobs

| Control | CC | Values |
|---|---|---|
| Type | 19 | 0–11 |
| Time | 3 | 0–127 |
| Repeats | 9 | 0–127 |
| Mix | 14 | 0–127 |
| Filter | 15 | 0–127 |
| Grit | 16 | 0–127 |
| Mod speed | 17 | 0–127 |
| Mod depth | 18 | 0–127 |

The manual does not say which Type value is which delay. Find out on the pedal before relying on it.

### Settings for every type

| Setting | CC | Values |
|---|---|---|
| Tap division | 21 | 0–4 |
| Persist | 22 | 0–1 |
| Boost | 23 | 0–60 (-3 to +3 dB, so 30 should be 0 dB **[inferred]**) |
| Smear | 38 | 0–18 |
| High pass | 47 | 0–20 |
| Expression on | 60 | 0–1 |
| MIDI clock on | 63 | 0–1 |

### Settings for one type

| Type | Setting | CC | Values |
|---|---|---|---|
| dTape | Tape speed | 58 | 0–1 |
| dTape | Low end | 59 | 0–20 |
| dBucket | Range | 45 | 0–1 |
| Digital | Repeat dynamics | 56 | 0–1 |
| Dual | Time 2 | 32 | 0–26 |
| Dual | Mix 2 | 33 | 0–18 |
| Dual | Repeats 2 | 34 | 0–18 |
| Dual | Config | 36 | 0–1 |
| Pattern | Pattern | 39 | 0–15 |
| Ice | Blend | 25 | 0–20 |
| Ice | Interval | 30 | 0–29 |
| Ice | Slice | 46 | 0–2 |
| Duck | Sensitivity | 37 | 0–17 |
| Duck | Feedback | 54 | 0–1 |
| Duck | Release | 55 | 0–20 |
| Swell | Rise time | 44 | 0–27 |
| Trem | LFO | 29 | 0–4 |
| Trem | Depth | 57 | 0–18 |
| Trem | Speed | 61 | 0–34 |
| Filter | LFO | 28 | 0–10 |
| Filter | Q | 40 | 0–11 |
| Filter | Depth | 41 | 0–18 |
| Filter | Speed | 42 | 0–34 |
| Filter | Location | 43 | 0–1 |
| Lo-Fi | Sample rate | 49 | 0–20 |
| Lo-Fi | Bit depth | 50 | 0–20 |
| Lo-Fi | Mix | 51 | 0–20 |
| Lo-Fi | Vinyl | 52 | 0–18 |
| Lo-Fi | Filter | 53 | 0–8 |

### Performing

| Action | CC | Values |
|---|---|---|
| Bypass | 102 | 0 bypass, 127 engage |
| Infinite repeats | 97 | 0 off, 127 on |
| Expression pedal | 100 | 0–127 |
| Tap, remote | 93 | any |
| Footswitch A / B | 80 / 82 | 0 down, 127 up |
| Footswitch TAP | 81 | 0 off, 127 on |
| Phase reset | 125 | any |

### Footswitches and banks

From Strymon's [MIDI article](https://www.strymon.net/using-midi-control-pedals-2/):

| Action | Send, value 0 to press and 127 to release |
|---|---|
| Bank down (A + B) | CC 80 and CC 82 together |
| Bank up (B + TAP) | CC 82 and CC 81 together |

- These imitate feet on the switches: after a bank step the pedal still waits for A or B. To reach a preset, a program change is better.
- The article warns that reversed values put the pedal in looper mode. It uses 0 = pressed for TAP too, while the manual's
  table says "off=0 on=127" for CC 81. Check on the pedal.

### Looper

| Action | CC (any value) | Note (velocity above 0) |
|---|---|---|
| Record | 87 | 0 |
| Play | 86 | 2 |
| Stop | 85 | 4 |
| Reverse, toggle | 94 | 14 |
| Full / half speed, toggle | 95 | 16 |
| Before / after the delay, toggle | 96 | 17 |
| Undo, to the first loop | 89 | 7 |
| Redo | 90 | 9 |
| Level | 98 (0–127) | |

Toggles drift out of step with the sender. These notes set a state outright: reverse 21 (velocity 127), forward 19
(velocity 0), half speed 24 (velocity 127), full speed 23 (velocity 0). The firmware notes also mention CC 103 for reverse and
CC 104 for half speed, which the manual leaves out.

The velocity-0 notes are unusual: most software treats them as note-off. Send them as raw `9n` messages and check on the pedal.

### SysEx

**PRESET DUMP** in the global menu sends one preset or all, and the pedal accepts them back as `.syx` files. Strymon
publishes no format. These messages come from other people and are **not tested in the example rig**:

| Purpose | Message |
|---|---|
| Request a preset **[community]** | `F0 00 01 55 12 01 63 XX YY F7`, where preset n (0–199) is XX = n / 128 and YY = n % 128 |
| Request what is being edited now **[community]** | The same with n = 200: `F0 00 01 55 12 01 63 01 48 F7` |
| Set the time in milliseconds **[community]** | `F0 00 01 55 12 01 6F` + five bytes + `F7`. The bytes are t in groups of 7 bits, highest first: 130 ms is `00 00 00 01 02` |
| Answer to the time message **[community]** | `F0 00 01 55 12 01 45 F7` for good, `46` instead of `45` for bad |

- `00 01 55` is Strymon, and the `01` after `12` is the TimeLine (Mobius 02, BigSky 03).
- The requests come from a list quoted on a BigSky forum thread; whoever posted it tested a BigSky. The time message comes from Strymon support in 2016, for beta firmware
  shipped with Nixie. The release notes never mention it.
- They only help with the pedal's MIDI OUT connected. The layout of the answer is unknown. On the BigSky the place of some settings depends on
  the type of effect, so expect the same here **[inferred]**.
- **A preset sent to the pedal may overwrite a stored one.** Ask the user first. No message that writes only to the edit buffer was found.

Strymon's own program *Nixie* reads and edits presets over a
MIDI interface connected to the pedal both ways. In the example rig only the pedal's MIDI IN is in use, so the MIDI OUT would have to be
connected to a computer input too.

## Take care: shared numbers

Junk Synth never passed the keyboard on to the TimeLine: it sent clock, preset changes (CC 0 and program), and since 2026-12-16 the CC of a
setting that somebody turned on the pedal's panel, one message at a time. Passing the MPK49 through would change the delay with every move,
because the numbers overlap with the keyboard's [Generic layout](akai-mpk49.md#the-factory-generic-layout-which-the-example-rig-appears-to-use):

| MPK49 control | CC | On the TimeLine |
|---|---|---|
| Knob 1 | 3 | Time |
| Knob 2 | 9 | Repeats |
| Knobs 3–8 | 14–19 | Mix, Filter, Grit, Speed, Depth, **Type** |
| Faders 2–4 | 21–23 | Tap division, Persist, Boost |
| Lowest notes 0–24 | | Looper |

The knobs line up so well that, *if wanted*, knobs 1–8 could play the TimeLine directly. Use a separate MIDI channel and send each
message deliberately.

## Ideas for CygnusX2

1. **A TimeLine preset per sound.** Junk Synth had this, and it worked in the example rig. `timelinePreset` belonged to the sound and `timelineChannel` to
   the studio; the app decided when to send and made the messages.
   The 5-second rule for spillover applies. If one ever comes up wrong, check 00A, 63B, 64A and 99B, the ends of both MIDI banks.
2. **Bypass with the loop.** CC 102 when the loop is switched off and on.
3. **Delay settings as modulation targets.** Repeats (9), Filter (15) and Mix (14) from an LFO or the mod wheel. Send only
   changes, at most about 100 messages a second, because 5-pin MIDI carries about 1,000 three-byte messages a second and the clock shares the cable.
4. **A small TimeLine panel** with the eight knobs, infinite repeats and the looper. Junk Synth had this (settings > Gear, and on
   its agent port), untried on the pedal: a value went out when it was changed, at most 25 times a second for each CC, never when a set opened. Without a connection from the pedal's MIDI OUT it could only send, so it could not
   show what was set on the pedal. With one, *MIDI send state* reports the values whenever a preset loads; see
   [connecting it for reading](#connecting-it-for-reading).
5. **Freeze pad.** CC 97 from a pad, held for endless repeats.
6. **Looper from the transport buttons**, using the notes that set a state rather than the toggles.

## Sources

- [User manual, revision H](https://www.strymon.net/manuals/TimeLine_UserManual_Mobile_RevH.pdf) (September 2021), Strymon.
  The CC table was compared with [revision F](https://www.strymon.net/manuals/TimeLine_UserManual_REVF.pdf) and is the same
- [Firmware release notes](https://www.strymon.net/faq/timeline-firmware-revision-release-notes/) and [support page](https://www.strymon.net/support/timeline/), Strymon
- [Using MIDI to control the pedals, part 2](https://www.strymon.net/using-midi-control-pedals-2/) (2016), Strymon. Footswitch messages; the SysEx
  for the time is in the comments
- [SysEx requests for Strymon pedals](https://forum.electra.one/t/handling-dynamic-parameter-offsets-in-strymon-bigsky-sysex-dumps/3952), Electra One forum
- [Nixie](https://www.strymon.net/nixie-public-beta/), Strymon's preset editor
