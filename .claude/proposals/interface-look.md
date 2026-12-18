---
name: interface-look
description: The Instrument look chosen for CygnusX2's interface on 2026-12-17 - the colours and what each one means, the surfaces, the track colours, the type, every part with its sizes, light and motion, and the checks for contrast. Read before drawing any part of the window.
context: development
status: decided
updated: 2026-12-17
---

# The look: Instrument

**Status: chosen by the person on 2026-12-17, of three weighed on the canvas's *Visual identity* page.** Part of
[the interface](interface.md). Junk Synth's heir without the rust: a well-made piece of studio hardware. Matte panels, keys
lit from within, labels in capitals, readouts in dark wells. Dark first, for a dim studio; a light theme can follow.

## What each colour says

A colour means one thing everywhere, and a lit thing glows softly in it (`0 0 6px` at 35%). Nothing is said by colour
alone: a badge, a triangle, a dot, a dashed edge or stripes say it too.

| Colour | Hex | Fill | Says | Also shown by |
|---|---|---|---|---|
| Hand | `#39d0e0` | `#2e4a50` | what a hand set or chose: a value, the chosen key or tab, the loop, the focus ring | a ring or frame for the focus |
| Bandmate | `#6a8fe6` | `#2d364c` | what the bandmate did or set, its asks and its state, until a hand moves it | the A badge |
| Playing | `#4bd77c` | `#254232` | sound passing, playing, it worked | a triangle, a progress bar |
| Attention | `#ff9a3c` | `#514133` | moving by itself (modulation, lanes), needs a look, refused, a clip has the song's place, muted | REFUSED, CLIP, dashed cables |
| Recording | `#ff4a4a` | `#4e2729` | recording, armed, too loud | a dot |
| Linked | `#a97ef4` | `#423c54` | linked to a MIDI control, or learning a link | a tag naming the control |
| Removes | `#f2c230` | black stripes | deletes, or could hurt the ears; only on the key that does it | stripes |

The hand's cyan and the bandmate's blue sit near each other; the A badge and blue's lower lightness keep them apart, and a
check for colour blindness belongs to the first pictures.

## Surfaces

| Name | Hex | For |
|---|---|---|
| Ground | `#0f1011` | behind everything |
| Deep | `#0b0c0d` | wells: readouts, editors, inputs, the grid; and the dark lines between panels |
| Panel | `#1c1d20`, as a gradient `#222327` to `#1c1d20` | panels, the side panel, the focus line (`#25262a` to `#1e1f22`) |
| Raised | `#2a2b2f` to `#232427`, a highlight `inset 0 1px 0` white at 5% | track heads, keys, grid blocks |
| Line | `#3b3d42`; quiet `#2a2c30`; rows `#1d1e21` | edges |
| Text | `#ece8e0` | names, and what must be read |
| Quiet | `#a39e95` | labels and hints; 5.2:1 or better on every surface |

**Track colours** are faded paint (mostly saturation 36%, lightness 55%) and say nothing. Twelve, with no cyan and no blue
so they never pass for a hand's or the bandmate's: red `#b66363`, orange `#b68563`, amber `#b69d63`, yellow `#b6ac63`, lime
`#93b663`, green `#63b678`, teal `#63b6a8`, violet `#8563b6`, magenta `#b663a8`, rose `#b6637e`, brown `#937153`, grey
`#8c8c8c`; busses and groups `#6b6d72`. (The *Visual identity* page shows an earlier twelve with a cyan and a blue; these
replace them.) Only ever a thin edge (3 or 4 px), never a fill and never a glow.

## Type

- **Bahnschrift**, the condensed DIN every Windows 10 and 11 has. macOS and Linux get **Barlow Semi Condensed** (SIL Open
  Font Licence), shipped with the app.
- **Labels:** 10.5 px, 600, capitals, letter-spaced 0.1 em, quiet. **Keys:** 12 px, 600, capitals, 0.07 em; a key holding a
  name the person typed keeps its case.
- **Names** of tracks, clips, projects: 13 to 15 px, 600. **Text:** 12 to 13 px. **Readouts:** bold, tabular figures; the
  position 19 px, the tempo 16 px.
- Nothing under 9 px; what is read while playing is 13 px or more; performance mode starts at 15 px.

## Parts

| Part | Size | Look |
|---|---|---|
| Key | 28 high (22 in tight rows) | raised, 1 px line, radius 4; lit: its colour's border, fill and glow |
| Square key, small key | 28×28, 20×20 | the same; icons are 1.5 px strokes |
| Well | to fit | deep, inset shadow, 1 px quiet line; its figures may glow in their colour |
| Clip key | the slot less 2 px all round, 27 high | raised, the track's colour as a 3 px left edge; an empty slot is a recessed hole |
| Region | the lane less 3 px top and bottom | as a clip key; audio shows its waveform; dimmed to 35% when a clip has the track |
| Note | 11 high in 13 px rows | filled in the colour of who wrote it, with a glow; the selected one has a text-coloured outline |
| Knob | 44 to 56 across | an arc from −135° to +135°: the track in line colour, the value in its setter's colour, a moved stretch in orange; a raised cap with a pointer. A centred setting's arc starts at the top and goes either way |
| Power key | 16×16, round | in a block's and a pane's title: lit cyan while the effect is on; off, the block fades to 50% |
| Fader | slot 6 wide; cap 32×16 | a metal cap with a 2 px line in its setter's colour; meters 5 wide beside it, green, then orange near the top, red when too loud |
| Grid block | to fit, radius 4 | raised, its name as a label, values in cyan; ports as dots, modulation ports as orange rings |
| Cable | 2 px | sound in `#8a8d93`; a send in `#5a5c61`; modulation dashed orange, with its depth on a small orange handle at its middle |
| Picture | a well beside the knobs | drawn from a block's numbers: what was set in cyan (or blue), what moves by itself in orange, what is measured in text colour or quiet |
| Clip light | 8×8 at the top of the master's meter | red and glowing while the device output is held at 0 dBFS; a click clears it |
| Menu | rows 28 | panel, 1 px line, radius 6, shadow; shortcuts at the right in quiet |
| Dialog, window | to fit | panel, 1 px line, radius 8, shadow `0 12px 40px` at 60%; the app behind dims |

## Light and motion

- Only lights move. A waiting launch is dashed and blinks on the beat; something playing shows a progress bar; the
  bandmate's work in progress has a moving dashed edge.
- **Animation: full or reduced**, in settings, and reduced follows the system's setting at first. Reduced keeps every
  state, without blinking or moving edges.

## Scale and checks

- Every size here is a logical pixel at 100%. The interface scale runs from 80% to 150%; above 110% at 1280×720 the side
  panel lies over the view instead of beside it.
- Text is 4.5:1 or better against what it sits on, lights and lines 3:1, measured when chosen (2026-12-17): text on panel
  13.8:1, quiet on raised 5.2:1, cyan on its fill 5.1:1, green on its fill 5.9:1, orange on its fill 4.6:1.
