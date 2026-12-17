---
title: Novation Launchpad
description: The Launchpad grid controller models, how to recognise them, how to light pads and use programmer mode. Read before adding Launchpad support.
section: hardware
kind: device
tags: [pad-grid, midi, lights, programmer-mode, sysex]
status: current
updated: 2026-12-17
maker: Novation
model: Launchpad
device_type: pad-grid
tried: no
---

# Novation Launchpad

A grid of pads with lights, for playing the app. The [example studio rig](../example-studio-rig.md) has a Launchpad, but which model is not known. Nothing on this
page has been tried on it. The earlier app, Junk Synth, recognised the model by the name of its MIDI port and, where the model answered it, by the
device inquiry. Labels such as **[manual]** are explained in [the labels](../README.md#how-sure-each-fact-is).

"PRM" below means Novation's *Programmer's Reference Manual* for that model. The list of guides is under [Sources](#sources).

## At a glance

| Model | Lights | Port pairs | Programmer mode | Velocity | Device inquiry | SysEx header |
|---|---|---|---|---|---|---|
| Launchpad X | RGB, 128-colour palette | 2: DAW, MIDI **[manual]** | Yes | Yes, and aftertouch **[manual]** | Yes | `F0 00 20 29 02 0C` **[manual]** |
| Launchpad Mini MK3 | RGB, 128-colour palette | 2: DAW, MIDI **[manual]** | Yes | No **[inferred]** | Yes | `F0 00 20 29 02 0D` **[manual]** |
| Launchpad Pro MK3 | RGB, 128-colour palette | 3: MIDI, DIN, DAW **[manual]** | Yes | Yes, and aftertouch **[manual]** | Yes | `F0 00 20 29 02 0E` **[manual]** |
| Launchpad MK2 | RGB, 128-colour palette | 1 **[inferred]** | No. Its Session layout serves | No **[manual]** | Yes | `F0 00 20 29 02 18` **[manual]** |
| Launchpad Pro (MK1) | RGB, 128-colour palette | 3: Live, Standalone, DIN **[manual]** | Yes, a "layout" | Yes, and aftertouch **[manual]** | Yes | `F0 00 20 29 02 10` **[manual]** |
| Launchpad S | Red and green, 4 levels each | 1 **[manual]** | No | No | Yes | `F0 00 20 29 09` (text only) **[manual]** |
| Launchpad Mini MK1, MK2 | Red and green | 1 **[inferred]** | No | No | Not found | As Launchpad S **[inferred]** |
| Launchpad (original, 2009) | Red and green | 1 **[manual]** | No | No | **No** **[manual]** | None |

- All of them send note-on with velocity 0 for a release, and accept either note-off or note-on with velocity 0 **[manual]**.
- In every RGB model, a light can be set by the same note or CC that the pad sends: the number picks the pad, the velocity or
  value picks the colour from the palette **[manual]**.
- The red-green models speak a different, older language: see [the red-green models](#the-red-green-models).

## Recognising the model

### By the port's name

Windows names a device's first port after the device, and the others `MIDIIN2 (...)`, `MIDIOUT2 (...)` and so on. The example rig
shows such names (`MIDIIN2 (Akai MPK49)`, see the [MPK49](akai-mpk49.md#midi-ports-and-routing)). The newer Windows MIDI
Services can name ports differently **[community]**; match on parts of the name, not the whole of it **[inferred]**.

| Model | Port names on Windows | Port for programmer mode and lights |
|---|---|---|
| Launchpad X | `LPX MIDI` (DAW), `MIDIIN2 (LPX MIDI)` / `MIDIOUT2 (LPX MIDI)` (MIDI) | The **second**: `MIDIIN2` / `MIDIOUT2 (LPX MIDI)` |
| Launchpad Mini MK3 | `LPMiniMK3 MIDI` (DAW), `MIDIIN2` / `MIDIOUT2 (LPMiniMK3 MIDI)` (MIDI) | The **second** |
| Launchpad Pro MK3 | `LPProMK3 MIDI` (MIDI), `...2 (LPProMK3 MIDI)` (DIN), `...3 (LPProMK3 MIDI)` (DAW) | The **first**: `LPProMK3 MIDI` |
| Launchpad MK2 | `Launchpad MK2` | The only one |
| Launchpad Pro (MK1) | `Launchpad Pro` (Live), `...2 (Launchpad Pro)` (Standalone), `...3 (Launchpad Pro)` (DIN) | The **second**, for the Programmer layout |
| Launchpad S | `Launchpad S` | The only one |
| Launchpad Mini MK1, MK2 | `Launchpad Mini` | The only one |
| Launchpad (original) | `Launchpad`. Needs Novation's USB driver | The only one |

How sure: the order of the ports, which is DAW and which is MIDI, is **[manual]** for every model with more than one pair
(X and Mini MK3 PRM "MIDI on ..."; Pro MK3 PRM p. 6; Pro PRM p. 4). The short names `LPX`, `LPMiniMK3`, `LPProMK3` are
**[manual]** (each PRM names its interfaces "LPX DAW In / Out" and so on). The full Windows strings are **[community]**: a
project lists `MIDIIN2 (LPX MIDI)`, and an Ardour forum post lists `LPProMK3 MIDI`, `MIDIIN2 (LPProMK3 MIDI)`,
`MIDIOUT2` and `MIDIOUT3 (LPProMK3 MIDI)`. The names of the MK2, Pro, S, Mini and original are **[inferred]** from Linux
names in the same project ("Launchpad MK2 MIDI 1", "Launchpad Pro MIDI 1..3", "Launchpad Mini MIDI 1").

- Test the longer names first: `Launchpad Mini` and `Launchpad Pro` also contain `Launchpad` **[inferred]**.
- Two units of the same model: Windows puts a number in front, such as `2- Launchpad MK2` **[inferred]**.
- The Launchpad S needs Novation's driver to be shared between two programs; Windows' own driver gives the port to one
  program only (Launchpad S PRM p. 2) **[manual]**.

### By the device inquiry

Request, the same for every model that answers: `F0 7E 7F 06 01 F7` **[manual]**.

| Model | Reply | Bytes 8 and 9 | How sure |
|---|---|---|---|
| Launchpad X | `F0 7E 00 06 02 00 20 29 03 01 00 00 v1 v2 v3 v4 F7` | `03 01` | See below |
| Launchpad Mini MK3 | `F0 7E 00 06 02 00 20 29 13 01 00 00 v1 v2 v3 v4 F7` | `13 01` | **[manual]** and **[community]** |
| Launchpad Pro MK3 | `F0 7E 00 06 02 00 20 29 23 01 00 00 v1 v2 v3 v4 F7` | `23 01` | See below |
| Launchpad MK2 | `F0 7E id 06 02 00 20 29 69 00 00 00 v1 v2 v3 v4 F7` | `69 00` | **[manual]** MK2 PRM p. 10; Ableton's script agrees **[community]** |
| Launchpad Pro (MK1) | `F0 7E id 06 02 00 20 29 51 00 00 00 v1 v2 v3 v4 F7` | `51 00` | **[manual]** Pro PRM p. 19 |
| Launchpad S | Device code `20 00` after `00 20 29` | `20 00` | **[manual]** S PRM p. 21. The rest of the reply is not printed: by the pattern above **[inferred]** |
| Launchpad Mini MK1, MK2 | Not found | | |
| Launchpad (original) | Does not answer | | **[manual]** S PRM p. 21 |

- `v1..v4` is the firmware version, one decimal digit per byte **[manual]**. In the bootloader, byte 9 of the MK3 models is
  `11` instead of `01` **[manual]**.
- **The three MK3 guides all print `13 01`**, for the X, the Mini MK3 and the Pro MK3 alike. That is a copying slip in two of
  them. Ableton's own scripts for these models expect `03 01` for the X, `13 01` (19, 1) for the Mini MK3 and `23 01` (35, 1)
  for the Pro MK3 **[community]**. The same numbers are the low byte of each model's USB product id: `0103`, `0113`, `0123`,
  vendor `1235` **[community]**. Trust Ableton's numbers.
- The byte after the header also tells the MK3 models apart: `0C` X, `0D` Mini MK3, `0E` Pro MK3 **[manual]**.
- The MK2 and the Pro answer only if the device id in the request matches theirs (set in the bootloader, 1 at the factory)
  or is `7F` **[manual]**.

## The RGB models, in short

What follows holds for the X, Mini MK3 and Pro MK3. The MK2 and the Pro (MK1) differ, and have sections of their own.

### Programmer mode (X, Mini MK3, Pro MK3)

| | X | Mini MK3 | Pro MK3 |
|---|---|---|---|
| Enter | `F0 00 20 29 02 0C 0E 01 F7` | `F0 00 20 29 02 0D 0E 01 F7` | `F0 00 20 29 02 0E 0E 01 F7` |
| Leave, back to Live mode | `F0 00 20 29 02 0C 0E 00 F7` | `F0 00 20 29 02 0D 0E 00 F7` | `F0 00 20 29 02 0E 0E 00 F7` |
| Where it goes on leaving | Note mode, or Session if in DAW mode | Custom mode 2 (Keys), or Session if in DAW mode | Note mode, or Session if in DAW mode |

All **[manual]** ("Programmer / Live mode switch" in each PRM; Pro MK3 PRM p. 18).

- Send these to the MIDI port, the one used for lights **[inferred]**: Novation says programmer mode is driven from that port.
- While in programmer mode you cannot open the device's own settings (hold Session, or SETUP on the Pro MK3)
  **[manual]**. **Always leave it when the app closes or lets go of the device**: Novation asks for this **[manual]**.
- A Launchpad always powers on in Live mode **[manual]** (Pro MK3 PRM p. 19; Mini MK3 user guide p. 20).
- The older layout-select message also reaches programmer mode (`... 00 7F F7` on the X and Mini MK3, `... 00 11 00 00 F7`
  on the Pro MK3) **[manual]**. The toggle above is simpler.

### Pad layout in programmer mode

The same for the X, Mini MK3 and Pro MK3 **[manual]** (PRM "Programmer mode layout", read from the figures):

```
 CC 90*  CC 91  CC 92  CC 93  CC 94  CC 95  CC 96  CC 97  CC 98    CC 99 (logo, light only)
 CC 80*   81     82     83     84     85     86     87     88      CC 89
 CC 70*   71     72     73     74     75     76     77     78      CC 79
 CC 60*   61     62     63     64     65     66     67     68      CC 69
 CC 50*   51     52     53     54     55     56     57     58      CC 59
 CC 40*   41     42     43     44     45     46     47     48      CC 49
 CC 30*   31     32     33     34     35     36     37     38      CC 39
 CC 20*   21     22     23     24     25     26     27     28      CC 29
 CC 10*   11     12     13     14     15     16     17     18      CC 19
         CC 101 ... CC 108*   (row under the grid)
         CC 1   ... CC 8*     (bottom row)
                                       * Pro MK3 only
```

- **Grid:** notes 11–88, note = 10 × row + column, row 1 at the bottom, column 1 at the left **[manual]**.
- **Top row:** CC 91–98 left to right. On the X: Up, Down, Left, Right, Session, Note, Custom, Capture MIDI **[manual]**
  (the button names are **[inferred]** from the X's panel).
- **Right column:** CC 89, 79, ... 19 from top to bottom (the scene buttons) **[manual]**.
- **Pro MK3 only:** left column CC 80 ... 10, Shift CC 90, two rows under the grid CC 101–108 and CC 1–8 **[manual]**.
- Pads send notes on channel 1, buttons send CC, 127 on press and 0 on release **[manual]**. Every pad and button also
  accepts *either* a note or a CC to light it **[manual]**.
- **Velocity:** the X and Pro MK3 pads send velocity. The X sends polyphonic aftertouch, channel pressure or none, as set
  (`F0 00 20 29 02 0C 0B <type> <threshold> F7`, type 0 poly, 1 channel, 2 off) **[manual]**. The Mini MK3's guide has no
  velocity or aftertouch setting at all, so its pads are taken to send a fixed velocity **[inferred]**.
- Changing the aftertouch or velocity setting is the user's own setup, kept by the device **[inferred]**: ask first.

### Lighting a pad

**By MIDI** (programmer mode, on the MIDI port) **[manual]**:

| Message | Meaning |
|---|---|
| `90 <note> <colour>` or `B0 <cc> <colour>` (channel 1) | Static colour from the palette. Colour 0 is off |
| `91 ...` / `B1 ...` (channel 2) | Flash between the static colour and this one, one beat per period, 50% |
| `92 ...` / `B2 ...` (channel 3) | Pulse this colour, two beats per period |
| `80 <note> 00` | Off, as is velocity 0 on channel 1 |

Flashing and pulsing follow MIDI clock sent to the device, or 120 BPM, or the last clock heard **[manual]**. Junk Synth
already sent clock as master, so lights could flash in time **[inferred]**.

**By SysEx**, many lights in one message **[manual]**:

```
F0 00 20 29 02 <model> 03  <spec> <spec> ...  F7        model: 0C X, 0D Mini MK3, 0E Pro MK3

spec:  00 <led> <palette>                  static
       01 <led> <colour B> <colour A>      flashing
       02 <led> <palette>                  pulsing
       03 <led> <red> <green> <blue>       RGB, each 0–127
```

- `<led>` is always the programmer-mode number above, whatever layout is showing **[manual]**.
- Up to 81 specs in one message on the X and Mini MK3 (the whole surface), 106 on the Pro MK3 **[manual]**.
- Example from the guides: `F0 00 20 29 02 0C 03 00 0B 0D 01 0C 15 17 02 0D 25 F7` lights pad 11 yellow, flashes pad 12
  green, pulses pad 13 turquoise **[manual]**.

### Other useful messages (X and Mini MK3; header as above)

| Command | Bytes after the header | **[manual]** |
|---|---|---|
| Brightness 0–127 | `08 <level>` | Changes the user's setting **[inferred]** |
| Sleep (all lights off) / wake | `09 00` / `09 01` | |
| LED feedback (pads light themselves) | `0A <internal> <external>` | |
| Scroll text | `07 <loop> <speed> 00 <palette> <ASCII...>` | `07` alone stops it |

## The palette

The X, Mini MK3 and Pro MK3 guides print the same 128-colour table **[manual]**. Colours come in groups of four, from a
pale tint to a dark one: 4–7 red, 8–11 orange, 12–15 yellow, 20–23 green, 36–39 cyan, 44–47 blue, 52–55 magenta
**[inferred]**, read from the figure. The MK2 and the Pro (MK1) also have 128 colours **[manual]**; the colours in their
examples (5 red, 21 green, 45 blue, 53 pink, 124 yellow) match this table, so it is taken to be the same **[inferred]**.

| Index | Colour | Source |
|---|---|---|
| 0 | Off | **[manual]** |
| 1, 2 | Dark grey, grey | **[community]** Ableton's MK2 colours |
| 3 | White | **[community]** |
| 5 | Red | **[manual]** example |
| 7 | Dim red | **[community]** "RED_HALF" |
| 9 | Orange | **[community]** |
| 13 | Yellow | **[manual]** example "yellow" is 13 |
| 15 | Dim yellow | **[community]** |
| 21 | Green | **[manual]** example; **[community]** |
| 23 | Dim green | **[inferred]** from the figure |
| 37 | Cyan, light blue | **[manual]** "turquoise" example; **[community]** |
| 39 | Dim cyan | **[community]** |
| 45 | Blue | **[manual]** example |
| 49 | Violet | **[community]** "DARK_BLUE" in Ableton's names; looks violet in the figure |
| 53 | Purple, pink | **[manual]** Pro guide calls it pink; **[community]** "PURPLE" |
| 96 | Amber | **[community]** |

For exact colours, the RGB SysEx above is better than the palette **[inferred]**.

## Launchpad MK2

No programmer mode. Its **Session** layout does the same job **[manual]** (MK2 PRM, read through the manualslib copy).

| | |
|---|---|
| Choose Session layout | `F0 00 20 29 02 18 22 00 F7`. Others: 01 User 1 (drums), 02 User 2, 03 reserved for Live, 04 Volume faders, 05 Pan faders **[manual]** |
| Grid | Notes 11–88, + 1 to the right, + 10 up, on channel 1 **[manual]** |
| Right column | **Notes** 19, 29, ... 89 (not CC) **[manual]** for "notes"; the numbers **[community]** |
| Top row | CC 104–111 (`68`–`6F`), in every layout **[manual]** |
| Velocity | None: pads send 127 and 0 **[manual]** |
| Lights by MIDI | Note-on or CC, velocity = palette. Channel 1 static, 2 flash, 3 pulse **[manual]** |
| One light, palette | `F0 00 20 29 02 18 0A <led> <colour> F7`, pair repeated up to 80 times **[manual]** |
| One light, RGB | `F0 00 20 29 02 18 0B <led> <r> <g> <b> F7`, **each 0–63**, repeated up to 80 times **[manual]** |
| Column, row, all | `0C <column> <colours...>`, `0D <row> <colours...>`, `0E <colour>` **[manual]** |
| Flash, pulse by SysEx | `23 <led> <colour>`, `28 <led> <colour>` **[manual]** |
| Leaving | Nothing documented. Turn the lights off with `F0 00 20 29 02 18 0E 00 F7` **[inferred]**. Ableton's script sends `F0 00 20 29 02 18 40 F7` when it quits **[community]** |

- The MK2 guide prints the RGB command as `0Bh` but its decimal as 10. Use `0B` (11) **[inferred]**: 10 is the palette message.
- LED numbers in SysEx run 11–111, the top row being 104–111 **[manual]**.

## Launchpad Pro (MK1)

From the Pro PRM v1.01 **[manual]**. Use the **second** (Standalone) port.

| | |
|---|---|
| Standalone mode (default at power-on) | `F0 00 20 29 02 10 21 01 F7`; `21 00` is Ableton mode |
| Programmer layout | `F0 00 20 29 02 10 2C 03 F7`. Others: 00 Note, 01 Drum, 02 Fader |
| Leave | No message for it. Choose the Note layout, `... 2C 00 F7` **[inferred]** |
| Grid | Notes 11–88, as on the MK3 models (p. 17) |
| Buttons | CC: top 91–98, right 89 ... 19, left 80 ... 10, bottom 1–8 |
| Side LED | Index 99, SysEx only |
| Velocity | Yes, 1–127, and aftertouch, set on its setup page |
| Lights by MIDI | Note-on or CC, velocity = palette, on the layout's channel |
| Flash, pulse | **SysEx only** in Programmer layout: `23 <led> <colour>`, `28 <led> <colour>`. Channels 2 and 3 do not flash here |
| One light, palette | `F0 00 20 29 02 10 0A <led> <colour> F7`, up to 97 pairs |
| One light, RGB | `F0 00 20 29 02 10 0B <led> <r> <g> <b> F7`, **each 0–63**, up to 78 groups |
| Whole surface, RGB | `F0 00 20 29 02 10 0F <type> <r g b ...> F7`, type 0 = 10×10 from the bottom left, 1 = 8×8 |
| All one colour | `F0 00 20 29 02 10 0E <colour> F7` |

## The red-green models

The original Launchpad, the Launchpad S and the Launchpad Mini MK1 and MK2. All from the original Launchpad PRM and the
Launchpad S PRM **[manual]**, except where marked. The Mini MK1/MK2 is taken to speak as the S **[inferred]**: no guide
of its own was found.

Everything is on channel 1, three-byte messages **[manual]**.

### Layout

X-Y layout (the default): **note = 16 × row + column**, row 0 at the **top**, column 0 at the left. Column 8 is the round
scene button at the right. So the top-left pad is note 0, the bottom-left note 112, the scene buttons notes 8, 24 ... 120
**[manual]**.

```
   0   1   2   3   4   5   6   7  |  8
  16  17  18  19  20  21  22  23  | 24
  ...
 112 113 114 115 116 117 118 119  | 120
```

- Top row: **CC 104–111** (`68`–`6F`), left to right **[manual]**.
- Pads send velocity 127 on press and 0 on release. No velocity **[manual]**.
- `B0 00 01` chooses the X-Y layout, `B0 00 02` the drum-rack layout **[manual]**.

### Colour

```
velocity = 16 × green + red + flags        green, red: 0 off, 1 low, 2 medium, 3 full
flags    = 12 (0C) normal, 8 flashing (if flashing is on), 0 for double-buffering
```

| Velocity | Colour |
|---|---|
| `0C` (12) | Off |
| `0D` (13) / `0F` (15) | Red, low / full |
| `1C` (28) / `3C` (60) | Green, low / full |
| `1D` (29) / `3F` (63) | Amber, low / full |
| `3E` (62) | Yellow, full |
| `0B` `3B` `3A` `38` (11, 59, 58, 56) | Red, amber, yellow, green, **flashing** |

- Light the top row with the same values as a CC: `B0 68 3C` lights its first button green **[manual]**.
- The S shows yellow-green where the original shows yellow. For both, rely on red, amber and green only **[manual]**.

### Control messages

| Bytes | Effect |
|---|---|
| `B0 00 00` | **Reset**: all lights off, layout, buffers and brightness back to power-on values |
| `B0 00 7D` / `7E` / `7F` | All lights on, amber, low / medium / full (also resets) |
| `B0 00 28` / `B0 00 20` | Flashing on (the device's own rate, 280 ms on the S) / off |
| `B0 00 31`, then `B0 00 34`, and so on | Double-buffering: write unseen, swap with one message. `B0 00 30` ends it |
| `B0 1E <data>` | Brightness of low and medium lights (duty cycle). Default 1/5 = `B0 1E 02` |
| `92 <v1> <v2>` repeated | Rapid update: two lights per message, grid left to right and top to bottom, then scene buttons, then top row. Any channel-1 message ends it |

**Leaving:** send `B0 00 00` **[inferred]**: it is the reset, and the device has no other mode to return to.

### Speed

- **Original Launchpad: 400 messages a second at most**, so 200 ms to change all 80 lights **[manual]**. Rapid update and
  double-buffering exist to hide this.
- **Launchpad S: about forty times faster** than the original; heavy traffic is fine **[manual]**. Brightness above 1/3 may
  overload the USB host **[manual]**.
- Mini MK1/MK2: no figure found.
- RGB models: **no limit is stated** in any guide. The MK3 SysEx light message covers the whole surface in one message,
  which is the natural way to send a full update **[inferred]**.

## Not found

- The Launchpad Mini MK1/MK2's device inquiry reply, and whether it answers at all.
- Exact Windows port names from Novation for any model: only the short names in the guides.
- Any rate limit for the X, Mini MK3, Pro MK3, MK2 and Pro.
- The Mini MK3's lack of velocity is not stated outright.
- The Pro MK3 can send MIDI clock out; one project says to turn off "Transmit Clock" on it or it floods the computer
  **[community]**. An app that is the clock master should ignore clock from this port **[inferred]**.

## What the earlier app did

CygnusX2 has no support for this device yet. This is what Junk Synth did with it.

Junk Synth had this, built on 2026-12-16 from this page alone; **none of it was tried on a Launchpad** **[inferred]**.

- **Taking it over.** When a port whose name says Launchpad was plugged in, the app opened it and its output once, sent programmer
  mode (or the Session layout on the MK2, the X-Y layout on the red-green models) and the device inquiry, and lit every pad.
  If the answer named another model than the port's name did, the answer won. Closing the app sent it back to its own mode.
  The Launchpad's other ports (DAW, DIN) were *Not used*: what they sent went nowhere.
- **Its pads played nothing by themselves.** Only the Notes page turned a pad into a note, for the track in the window.
- **Pages**, chosen with the four keys at the right of the top row: Session, Notes, Gestures, Mixer. The first four keys were up,
  down, left and right; with the page's key held they moved by eight.

| Page | Grid | Right column |
|---|---|---|
| Session | Tracks across, scenes down: dim in the row's colour when a clip was there, green while it played, blinking green while it waited, red while it was recorded into. A press started it, as a click on LIVE | Started the scene of its row |
| Notes | A kit: 4x4 from the bottom left, C2 up. Otherwise a scale from C3 at the bottom left, each row a fourth above, the root cyan. Velocity on the X and the Pros. Up and down changed the octave, left and right the root | The scale: Major, Minor, Dorian, Mixolydian, the two pentatonics, Blues, Chromatic |
| Gestures | A pad started a gesture; let go, it was told so | |
| Mixer | Each track a column: five steps of level (0, -6, -12, -24 dB, off), then mute, solo, stop | The lowest stopped everything |

- Lights were sent only when they changed. The red-green models got at most 400 messages a second, the others 1000 **[inferred]**;
  blinking is the device's own.

### To be checked when it is plugged in

These checks were written for Junk Synth and were never done:

1. Settings > **Controllers**: was it listed, with its model as its profile and its lamp flashing when a pad was pressed? If the profile was
   wrong, choose the right one there; if nothing arrived, the port may be the DAW port: choose *Not used* for that one.
2. Did it light up when plugged in (programmer mode)? If not: which port names does Windows show, and does the inquiry answer
   (the agent port said the model)?
3. Session: a pad starts a clip; arrows move the window; a waiting clip blinks.
4. Notes: the lowest left pad plays C3 on the track in the window, and its light follows; a kit plays from the corner.
5. Mixer, then closing the app: does the Launchpad go back to its own mode?

## Sources

- [Launchpad X Programmer's Reference Manual](https://fael-downloads-prod.focusrite.com/customer/test/s3fs-public/downloads/Launchpad%20X%20-%20Programmers%20Reference%20Manual.pdf), Novation
- [Launchpad Mini MK3 Programmer's Reference Manual](https://static.frigolit.net/files/novation_launchpad_mk3_mini_-_programmers_reference_manual.pdf), Novation, a copy on another host. Novation links it from [downloads.novationmusic.com](https://downloads.novationmusic.com)
- [Launchpad Mini MK3 User Guide v2](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/launchpad_mini_user_guide_v2-pdf-en.pdf), Novation: Legacy, Live and Programmer modes
- [Launchpad Pro MK3 Programmer's Reference Manual](https://fael-downloads-prod.focusrite.com/customer/prod/s3fs-public/downloads/LPP3_prog_ref_guide_200415.pdf), Novation
- [Launchpad MK2 Programmer's Reference Manual v1.03](https://fael-downloads-prod.focusrite.com/customer/prod/s3fs-public/downloads/Launchpad%20MK2%20Programmers%20Reference%20Manual%20v1.03.pdf), Novation. Too large to read here; read through the [manualslib copy](https://www.manualslib.com/manual/3808347/Focusrite-Audio-Engineering-Launchpad-Mk2.html)
- [Launchpad Pro Programmer's Reference Guide v1.01](https://fael-downloads-prod.focusrite.com/customer/prod/s3fs-public/downloads/Launchpad%20Pro%20Programmers%20Reference%20Guide%201.01.pdf), Novation
- [Launchpad S Programmer's Reference Manual v1.02](https://fael-downloads-prod.focusrite.com/customer/prod/s3fs-public/novation/downloads/4700/launchpad-s-prm.pdf), Novation
- [Launchpad Programmer's Reference](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/launchpad-programmers-reference.pdf) (the original Launchpad), Novation
- [Launchpad MK2 downloads](https://downloads.novationmusic.com/novation/launchpad-mk2/launchpad-mk2), Novation
- Ableton's MIDI Remote Scripts, decompiled copy: [Launchpad X ids](https://github.com/gluon/AbletonLive11_MIDIRemoteScripts/blob/main/Launchpad_X/sysex_ids.py),
  [Mini MK3 ids](https://github.com/gluon/AbletonLive11_MIDIRemoteScripts/blob/main/Launchpad_Mini_MK3/sysex_ids.py),
  [Pro MK3 ids](https://github.com/gluon/AbletonLive11_MIDIRemoteScripts/blob/main/Launchpad_Pro_MK3/sysex_ids.py),
  [MK2 constants](https://github.com/gluon/AbletonLive11_MIDIRemoteScripts/blob/main/Launchpad_MK2/consts.py),
  [MK2 colour names](https://github.com/gluon/AbletonLive11_MIDIRemoteScripts/blob/main/Launchpad_MK2/Colors.py),
  [USB ids](https://github.com/gluon/AbletonLive11_MIDIRemoteScripts/blob/main/Launchpad_X/__init__.py)
- [launchpad.py](https://github.com/FMMT666/launchpad.py), a Python library for every model: port names, which port to open
- [Ardour forum: Launchpad Pro MK3 on Windows](https://discourse.ardour.org/t/launchpad-pro-mk3-for-clip-launching-works-with-linux-fails-on-windows/109845): its Windows port names
