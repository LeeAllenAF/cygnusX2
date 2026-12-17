---
title: Akai MPK49
description: What the MPK49 keyboard is, which MIDI it sends and accepts, its factory presets and SysEx format. Read when linking it to the app or writing presets.
section: hardware
kind: device
tags: [keyboard, midi, pads, presets, sysex, clock]
status: current
updated: 2026-12-17
maker: Akai
model: MPK49
device_type: keyboard
tried: yes
---

# Akai MPK49

A keyboard that plays and controls the app. Labels such as **[manual]** are explained in
[the labels](../README.md#how-sure-each-fact-is).

## At a glance

| | |
|---|---|
| Keys | 49, semi-weighted, velocity and channel aftertouch **[manual]** |
| Pads | 12, velocity and pressure, 4 banks (A–D) = 48 **[manual]** |
| Knobs, faders, buttons | 8 of each, 3 control banks (A–C) = 72 controls. Knobs turn endlessly **[manual]** |
| Other controls | Pitch wheel, mod wheel, 5 transport buttons, sustain/footswitch jack, expression jack **[manual]** |
| Built in | Arpeggiator, latch, note repeat, tap tempo, time division, Full Level, 12 Level **[manual]** |
| Memory | 30 presets, names up to 8 characters **[manual]** **[dump]** |
| Connections | USB, 5-pin MIDI in and out. Power from USB or 6 V DC, 1 A **[manual]** |
| USB identity | Vendor `09E8`, product `006B`. Uses Windows' own driver **[rig]** |

## MIDI ports and routing

| Windows port | Direction | What it is |
|---|---|---|
| `Akai MPK49` | in | Keys, pads, knobs, clock from the keyboard **[rig]** |
| `MIDIIN2 (Akai MPK49)`, `MIDIIN3 (Akai MPK49)` | in | Not identified on the unit in the example rig. The community project says the third is the 5-pin socket **[community]** |
| `Akai MPK49` | out | The keyboard itself. Answers identity requests; presets are sent here **[rig]** **[community]** |
| `MIDIOUT2 (Akai MPK49)` | out | The 5-pin MIDI OUT socket. The TimeLine follows clock sent here **[rig]** |

- **With USB connected, the MIDI OUT socket carries only what the computer sends.** The keyboard's own notes, knobs and
  clock do not reach it. Without USB, port A goes to MIDI OUT and MIDI IN is ignored. **[manual p. 5]**
- Every control can be set to port A or B and a channel 1–16, or to **Common**, which follows one global channel. **[manual]**
- Enable only one MPK49 input in the app. Two could count the same clock twice.

## What the computer can send and read

In short: clock and whole presets go in, and the playing controls come out. No way is known to switch its banks, lights or
display from the computer, or to read its "system" buttons directly.

### What it accepts

| Message | Effect |
|---|---|
| MIDI clock | Drives the arpeggiator on External, see [clock](#clock) **[rig]** |
| Identity request | It answers that it is an MPK49, see [SysEx](#sysex) **[rig]** |
| Preset dump | **Overwrites** one of the 30 presets, in Preset mode **[manual]** |
| Switch bank, choose a preset, set a light, write to the display, ask for a dump | No message found in the manual or the community specification |

### What each button sends

"None documented" means that neither the manual nor the community specification mentions a message. It has not been checked on
the keyboard.

| Control | Sends |
|---|---|
| Keys, wheels, pads, knobs, faders, 8 buttons, pedals | Yes, as set in the preset **[manual]** |
| Transport | Yes, see [below](#transport-buttons) **[manual]** |
| CONTROL BANK, PAD BANK | None documented. They change what the other controls send |
| OCTAVE, FULL LEVEL, 12 LEVEL, ARP, LATCH, NOTE REPEAT, TIME DIVISION, TAP TEMPO | None documented. Only the effect on notes or clock can be seen |
| PRESET, EDIT, GLOBAL, PREVIEW, `<` `>`, VALUE | None documented. Program Change mode is the exception: it sends programs and banks **[manual]** |

### Working out the bank

- **Control bank:** in *Generic* all 72 numbers differ, so the number that arrives gives the bank: CC 3 is knob 1 in bank A,
  CC 52 is knob 1 in bank B. It is known only **after a control has moved**, not when the button is pressed **[inferred]**.
- **Pad bank:** not reliable in *Generic*. Pads play notes 36–83 on the Common channel, and the keys can send the same notes.
  Pads on a channel of their own would fix it **[inferred]**.
- A footswitch set to **BANK CHANGE** cycles the three control banks **[manual]**. No message is documented for that either.

### Transport buttons

From Akai's transport document **[manual]**:

| Mode | `<<` | `>>` | STOP | PLAY | REC |
|---|---|---|---|---|---|
| `CTRL` | CC 115 | CC 116 | CC 117 | CC 118 | CC 119 |
| `MMC` | `F0 7F 7F 06 05 F7` | `F0 7F 7F 06 04 F7` | `F0 7F 7F 06 01 F7` | `F0 7F 7F 06 02 F7` | `F0 7F 7F 06 06 F7` |
| `MIDI` | Song position | Song position | Stop `FC`, or song position 0 if already stopped | Start `FA` or Continue `FB` | CC 119 on channel 1 |
| `MMC/MIDI` | Both | Both | Both | Both | Both |

- **PLAY also starts the keyboard's MIDI clock, in every mode**; STOP, `<<` and `>>` stop it. In the [example studio rig](../example-studio-rig.md) the app is the clock master, so test this before using PLAY. Whether it also happens on External is not stated.
- The document does not give the channel or the values of the `CTRL` messages. Read them before relying on them.

### To be checked

Press each "system" button while logging raw MIDI from all three inputs. Do it **inside the app**, which already has a
port open: a separate MIDI monitor can make the keyboard [go silent](#known-problems).

## The factory "Generic" layout, which the example rig appears to use

Presets 17–30 in Akai's list are called *Generic*. The 13 in the published dumps are identical, and the controller numbers
below were decoded from them **[dump]**.

| Control | Bank A | Bank B | Bank C |
|---|---|---|---|
| Knobs 1–8 | 3, 9, 14, 15, 16, 17, 18, 19 | 52, 53, 54, 55, 57, 58, 59, 60 | 83, 85, 86, 87, 88, 89, 90, 91 |
| Faders 1–8 | 20, 21, 22, 23, 24, 25, 26, 27 | 61, 62, 63, 70, 71, 72, 73, 74 | 92, 93, 94, 95, 102, 103, 104, 105 |
| Buttons 1–8 (**toggle**) | 28, 29, 30, 31, 35, 41, 46, 47 | 75, 76, 77, 78, 79, 80, 81, 82 | 106, 107, 108, 109, 110, 111, 112, 113 |

| Pads 1–12 | Bank A | Bank B | Bank C | Bank D |
|---|---|---|---|---|
| Note | 36–47 | 48–59 | 60–71 | 72–83 |

Everything is on the Common channel. Also: mod wheel CC 1, expression pedal CC 11, sustain CC 64, tempo 120.

**Why we think the example rig uses it [inferred]:** the links saved in the earlier app, Junk Synth, were CC 3 → Gain, CC 20–23 → Attack, Decay, Sustain and
Release, note 36 → Record, mostly on channel 2. In *Generic* those are knob 1, faders 1–4 and pad A1, with the Common
channel set to 2. Read the preset name off the display to confirm.

**What follows from it:**

- All 72 numbers are different, and none is one that Junk Synth refused to learn (0, 6, 32, 38, 96–101, 120 and up).
  **Every knob and fader could be linked in Junk Synth without editing the keyboard.**
- **The buttons need a change first.** They are toggles: 127 on one press, 0 on the next. Junk Synth fired a linked
  button when the value reached 64, so a toggle button worked only on *every second press*. Its switches understood both
  kinds: a track's mute, an effect's **On** and the reverb's **Hold**. For every other trigger set the button to **MOM** on
  the keyboard (below), or teach the app about toggles (see [ideas](#ideas-for-cygnusx2)).
- **The pads share their notes with the keys.** In *Generic* the pads play notes 36–83 on the Common channel, and so do the
  keys. In Junk Synth a note that was linked no longer played: link pad A1 (note 36) and the key C2 fired the link too. Put the pads on a
  channel of their own before linking them **[inferred]**.

### The suggested layout Junk Synth offered, one click away [inferred, untried]

None of this was tried on the keyboard. **CONTROLLERS** in Junk Synth's settings (the gear on the deck) had **Use the suggested layout** for a
device with the MPK49's profile. Its tooltip said which links it replaced, nothing changed before it was pressed, and
**Take it back** put every link back as it was. The links were global: they worked whichever track was chosen and whichever page was shown.

| On the MPK49 (Generic, bank A unless said) | Linked to | Channel |
|---|---|---|
| Knobs 1–8 (CC 3, 9, 14–19) | Gesture knobs 1–8 (`knob1.amount` …): each turns whatever its gesture moves | any |
| Faders 1–8 (CC 20–27) | Level of tracks 1–8 (half way up is -12 dB). A track that is not there yet gets it once it is | any |
| Buttons 1–8 (CC 28–31, 35, 41, 46, 47) | Mute tracks 1–8. They toggle on the keyboard, and the link toggles too, so every press counts | any |
| Pads 1–12, bank A (notes 36–47) | Scenes A–L | **10** |
| Pads 1–12, bank B (notes 48–59) | Gesture pads 1–12, in their order on the strip | **10** |
| Transport `CTRL`: PLAY, STOP, REC, `<<`, `>>` (CC 118, 117, 119, 115, 116) | Play, Stop, Record, Undo take, Tap | any |

- **The pads have to be on channel 10 first.** In *Generic* they play the same notes as the keys on the Common channel, and a note that is
  linked no longer plays: without channel 10 the keys C2 to B3 would start scenes. On the keyboard: EDIT, hit a pad, set its channel to 10,
  ENTER, for each of the 24 pads; then save the preset. Until then the pads' links wait and the keys play.
- The knobs, faders and buttons were linked on whatever channel the keyboard sent, so the Common channel does not matter.
- Set the transport to `CTRL`, and mind that PLAY also starts the keyboard's own clock (see [transport](#transport-buttons)).
- Anything else was linked by hand: **Link** on the deck, a click on the control in the window, then a move or a hit on the keyboard;
  or a right-click on the control. A track's own knob offered both: for whichever track is chosen (the usual one, so the knob for the
  filter of the bass is the knob for the filter of the lead once the lead is chosen) and for that track alone.
- **LINKS** in the settings listed every link: what it did, the control, its range (upside down too) and how it took over: *at once*, *pick up*
  (nothing happens until the knob passes the setting, so nothing jumps), *relative* (for endless knobs that send steps) or *toggle*.
- The mod wheel and the expression pedal suited **Move it with** in the matrix, or a link to a setting.

### The other factory presets

| # in Akai's list | Name | Made for | Control channels | Notes **[dump]** |
|---|---|---|---|---|
| 1 | LiveLite | Ableton Live Lite | 1, 2, 3 per bank | Knobs CC 22–29, faders 12–19, buttons 32–39, the same numbers in each bank |
| 2 | Reason | Reason, via Remote | 1, 2, 3 per bank | Knobs CC 2–9, faders 12–19, buttons 21–28 |
| 3 | Cubase | Cubase | 1–16 | One channel per strip: faders CC 7/8, knobs CC 10/12, buttons 64/65 |
| 4 | Sonar | Sonar | 1–16, port B | As Cubase, on port B |
| 5–14 | ApplidAc, Arturia, FxPanBFD, FxPanGUR, GMedia, RobPapen, SpectATM, SpectRMX, SpectTRL, Virsyn | Software instruments of the time | mostly 1 or Common | Each follows its instrument's CC list |
| 15 | GMDrums | General MIDI drums | Common | As Generic, with pads in GM drum order |
| 16 | ArkaosVJ | VJ software | Common | Knobs CC 1–8, 25–32, 49–56; pads send channel pressure |
| 17–30 | Generic | Starting point | Common | Above |

Slot numbers differ between units: the dumped keyboard has an extra preset, *PTEX*, in slot 1 and everything else one
slot later.

## What each control can be set to [manual]

Press **EDIT**, touch the control, choose a field with `<` `>`, turn **VALUE**, press **ENTER**. Save with the second
page of Preset mode, or the edit is lost when another preset is loaded.

| Control | Options |
|---|---|
| Keys | Channel, octave, aftertouch on/off, velocity on/off |
| Pads | **Note** (channel, note, momentary or toggle, pressure off / channel / per note) or **Program change** (program, bank MSB/LSB) |
| Knobs | **CC** (channel, number, minimum, maximum), **Aftertouch**, or **INC/DEC** by NRPN |
| Faders | **CC** or **Aftertouch**. A maximum below the minimum reverses the fader |
| Buttons | **CC** (MOM or TGL, 127/0) or **Program change** |
| Mod wheel | Channel, CC, minimum, maximum |
| Transport | `MMC`, `MMC/MIDI`, `MIDI` or `CTRL` |
| Footswitch | CC, a pad, note repeat, time division, tap tempo, bank change, play/stop, play/record, arpeggiator on/off, latch, sustain |
| Arpeggiator | Up, down, inclusive, exclusive, random, chord; range, gate, swing, latch |
| Note repeat | Gate, swing, momentary or toggle |
| Time division | 1/4 to 1/32 triplet. While its button is lit, the 8 buttons choose the division and send nothing |

- **Preview** lets a control be moved without sending, to see its value.
- **Program change** mode can also send programs and banks by hand.

### Global pages [manual]

| Page | Setting |
|---|---|
| 1 | Kill MIDI: all notes off, or reset controllers |
| 2 | MIDI Common channel |
| 3 | Display contrast |
| 4–6 | Pad sensitivity, velocity curve, threshold |
| 7 | Transposition |
| 8 | MIDI clock Internal / External. External turns Tap Tempo off |
| 9 | Taps averaged |
| 10 | Save the global settings |
| 11 | SysEx Tx: send a preset out |
| 12 | Firmware version |

## Clock

- On **Internal** the keyboard sends clock over USB **[rig]**.
- On **External** its arpeggiator follows the clock the app sends to the `Akai MPK49` output, without a Start message **[rig]**. In Junk Synth
  that port was chosen as **OUTPUT** in the settings (the gear on the deck), on **MIDI**; `MIDIOUT2`, as **Port** on **Gear**, was only the socket to the TimeLine.
  Clock has no channel, so the global channel does not matter for it.
- In the example rig the app is the clock master, so the keyboard should be on External, or its clock ignored.

## SysEx

### Identity [rig]

Sent to `Akai MPK49`, this is harmless and shows whether the keyboard is listening:

```
request   F0 7E 7F 06 01 F7
reply     F0 7E 01 06 02 47 6B 00 19 00 01 00 05 00 75 23 7C 3C 7F ... 7F F7
                         |  |
                         |  6B = MPK49
                         47 = Akai
```

### Preset dump: 1,033 bytes

**Getting one:** Global page 11, SysEx Tx. **Loading one:** put the keyboard in Preset mode and send the file. It
**overwrites the preset with the same number** **[manual]**. No message that *asks* the keyboard for a dump is known:
the community editor does not have one either. Someone must press the buttons.

The layout comes from the [mpk-revival specification](https://github.com/carlomontec/mpk-revival/blob/main/docs/AKAI_MPK49_SYSEX_SPECIFICATION.md)
**[community]**. We decoded the 30 dumps published there and compared; the last column says how they agree.

| Bytes | Content | Checked against the 30 dumps |
|---|---|---|
| 0–4 | `F0 47 00 6B 10` | Agrees |
| 5–6 | `08 01` | This is the length: 8 × 128 + 1 = 1,025 bytes from byte 7 to 1031 **[inferred]** |
| 7 | Preset number, 1–30 | Agrees |
| 8–15 | Name, 8 characters, padded with spaces | Agrees |
| 16–43 | Tempo, clock, arpeggiator, transport | Partly, see below |
| 44–555 | Pads: 4 banks × **16** records × 8 bytes. Only the first 12 per bank are used | Agrees; the specification's "12 pads" does not fill 512 bytes |
| 556–723 | Knobs: 3 banks × 8 × 7 bytes | Agrees |
| 724–843 | Faders: 3 banks × 8 × 5 bytes | Agrees |
| 844–1011 | Buttons: 3 banks × 8 × 7 bytes | Agrees |
| 1012–1031 | Mod wheel, expression, footswitch | Agrees for the defaults (CC 1, 11, 64) |
| 1032 | `F7` | Agrees. There is no checksum |

| Record | Byte 0 | 1 | 2 | 3 | 4 | Rest |
|---|---|---|---|---|---|---|
| Pad | Type (always 3 in the dumps) | Channel | Note | Pressure: 0 off, 1 channel, 2 per note | Always 1; must not be 0 **[community]** | 0 |
| Knob | Type | Channel | CC | Minimum | Maximum | `7F 7F`, apart from one knob in *Sonar* |
| Fader | Type | Channel | CC | Minimum | Maximum | |
| Button | Type | Channel | CC | **1 toggle, 0 momentary** | 0 | 0 |

**Channel:** 0 = Common, 1–16 = port A, 17–32 = port B.

**Where the specification and the dumps disagree.** Trust the dumps:

- It calls byte 16 the keyboard channel. It is 0 in every dump, and the tempo in byte 17 can reach 300, which does not fit
  in 7 bits. Byte 16 is more likely the tempo's upper part **[inferred]**.
- It says the last two bytes of a knob are always 0. They are `7F 7F`, apart from one knob in *Sonar*. Copy them as they are.
- It gives pad types 0 and 1. Every dumped pad has 3.
- It names transport modes 0–4 MMC, MMC/MIDI, CC, Live/Cubase, PTEX. The keyboard's own menu has MMC, MMC/MIDI, MIDI, CTRL, in
  that order, so 2 and 3 are more likely MIDI and CTRL **[inferred]**.

**Rules for writing presets**

1. Never build one from zeros. Take a dump from *this* keyboard and change only bytes whose meaning is known. Zeros in
   bytes 29–31 are reported to lock the ENTER button **[community]**. They are `03 01 01` in almost every dump.
2. Save a dump of the target slot first, and write to one spare slot, such as 30.
3. Sending a preset overwrites a slot, so ask the user each time.
4. mpk-revival is AGPL-3.0, like CygnusX2, so its code could be used with credit. Its facts are what matter here.

## Known problems

- **The keyboard goes silent after a program closes its port [rig].** Its display works, but nothing arrives. Junk Synth
  reconnected it by itself when the USB cable was replugged while it was open **[rig]**. If that failed, close the app, replug, and open the
  app before any other MIDI program. Not yet known whether a Windows restart cures it.
- Do not open the MPK49's ports from test tools while someone is playing, for the same reason.

## Ideas for CygnusX2

Roughly in order of value for effort.

1. **Understand toggle buttons for every action.** In Junk Synth a switch took both kinds (*toggle*); Play, a scene and the other
   actions fired only on 127. A per-link setting may be the honest answer.
2. **A ready-made link set for Generic.** One menu entry that links the whole surface. Suggested: faders A = envelope 1
   and envelope 2; knobs A = position, cutoff, resonance, drive, LFO rates; bank B = effects; bank C = oscillator 2, unison, loop.
   Links can be saved by name, so this is data, not new machinery: a second list beside the suggested layout above.
3. **Buttons for lists.** In Junk Synth a list could be linked to a knob or fader, which went through all its choices. A button that steps
   to the next choice with every press would suit the 24 buttons better, for filter type and drive type.
4. **Transport buttons.** Set to `CTRL` they send CC 115–119, which Junk Synth could learn. Junk Synth had this, untried: **Play**, **Record** and **Tap** on
   the deck and **Undo take** on LIVE took them, whichever track was shown (see the layout above, which linked them). STOP was linked from the Play key, under *Stop*. See [transport](#transport-buttons), also for the clock that PLAY starts. `MMC` sends
   SysEx, which Junk Synth ignored. Other uses: REC = capture, `<<` `>>` = presets.
5. **Program changes choose presets.** Pads and buttons can send them. Junk Synth ignored them, and its presets had
   no numbers, so a numbered list is needed first.
6. **Clock to the keyboard**, so its arpeggiator runs in time. Junk Synth had this and it worked, see [clock](#clock). Both of its ports were taken, so a third device needed a
   list of ports.
7. **Endless knobs without jumps.** Knobs that send INC/DEC (NRPN) do not jump when a preset changes the setting
   underneath. Needs NRPN support; Junk Synth's learner skipped CC 96–101, 6 and 38 on purpose. *Pick-up* behaviour
   for absolute knobs and faders is simpler and helps every controller.
8. **Expression pedal and sustain.** In Junk Synth CC 11 could be linked; it could also become a modulation source next to the mod wheel.
9. **Pressure per pad (polyphonic aftertouch)** as a modulation source for pads. The keys send channel pressure only.
10. **Preset backup.** Receive a dump (the user presses SysEx Tx) and store it as a file. Read-only, so it is safe, and it
    is the first step towards writing a preset made by the app into a spare slot.
11. **Show the control bank**, worked out from the last number that arrived. See [working out the bank](#working-out-the-bank).

## Sources

- [Reference manual v1.2](https://cdn.inmusicbrands.com/akai/mpk49/mpk49___reference_manual__v1.2__00.pdf_f24232c7bcf64f463c8f38621fc2d17e.pdf) and
  [quick start v1.2](https://cdn.inmusicbrands.com/akai/mpk49/mpk49___quickstart_guide__v1.2__00.pdf_52cdb19c1789589a9e72789afe03bb0c.pdf), Akai
- [Transport controls, MIDI details](https://cdn.inmusicbrands.com/akai/mpk88/mpd_and_mpk_series___transport_controls_midi_details.pdf_91534132b11c850eb966cbac6fd0a93b.pdf), Akai. Covers the MPK49 and MPD32
- [Factory preset document](https://www.manualsdir.com/manuals/35946/akai-factory-preset-mpk49.html?page=2), Akai. Names and purposes; it has no CC numbers
- [mpk-revival](https://github.com/carlomontec/mpk-revival): browser editor, preset format and 30 factory dumps (AGPL)
- Akai's own editor, *Vyzex MPK49*, is discontinued
