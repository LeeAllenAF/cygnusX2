---
name: interface-build
description: Building the interface designed on 2026-12-17 - how it maps to the core, how a pane is drawn from the catalog's module contract (groups, choices, tapers, roles, modulation, repeats, tables, recordings, readings, pictures, the clip light), what it still needs from the backend, how it is seen working, and the order of work. Read before writing any code of the window.
context: development
status: decided
updated: 2026-12-17
---

# Building the interface

Part of [the interface](interface.md). Nothing of it is built. The window today is a stand-in, `src/app/MainWindow`, that
shows what the engine is doing and plays from the computer keys; the shell replaces it, and its keyboard playing becomes
the Keys toggle. `src/ui`, which [the core proposal](core.md#proposed-folders) names for the window, does not exist yet:
when it is made it gets a row in [code layout](../rules/code-layout.md), its log events go into the table of
[logging and telemetry](../rules/logging-and-telemetry.md#what-is-built), and what these proposals decide moves into a rule
document for it, as [the documents](../rules/agent-docs.md) ask.

## How it maps to the core

- **Every control applies an operation** through the project's `History`; a drag or a turned knob is one gesture, so one
  step of undo. The window keeps no state of the project of its own.
- **Refusals are shown, never hidden**: the core's code and message go into the focus line, and the control springs back.
- **Live, Song and Mix read the same model the agent port reads**, so what an agent changes appears as it happens.
- **The bandmate's turns** are `History::beginTurn` and `endTurn`; Undo turn is `takeBack` of the bandmate's latest turn.

## Panes drawn from the catalog

Every instrument's and effect's pane is drawn from its catalog entry (`src/core/Catalog.h`), so a new module needs no new
interface code. The contract for those entries is `.claude/rules/modules.md`, on the branch `v1` until it reaches main.

| In the catalog | In the pane |
|---|---|
| a setting: name, unit, range, standard, `about` | a knob labelled with its name, its value in its unit (cyan as set, blue if the bandmate set it); double-click to type; Alt-click for the standard; `about` is its hint |
| `group` | a panel per group, in the catalog's order, titled with the group's name; settings with none go in a panel named after the module |
| `taper` | the knob turns along the setting's travel (`travelOf`, `valueAtTravel`): logarithmic for Hz and ms; `centred` draws the arc from the top, both ways |
| `choices` | keys, one per word, when there are six or fewer; otherwise one key showing the word, which opens a list. Saved and shown as words |
| `sync` | the same, with the note values grouped (straight, D dotted, T triplet, bars); while it says Off, the module's own ms or Hz knob shows; otherwise that knob is faded |
| `role` | every effect gets the same handles in the same places: `on` as a small power key in its block's and its pane's title (off: the block fades and lets sound through, a tail rings out), `mix` as the last knob, `level` and `input` as small faders at the right; `time`, `rate`, `tone`, `amount` first in their panel |
| `modulates` | a modulation input point on the block in the grid, an orange ring; the cable into it carries its depth (−1 to 1) on a small orange handle at its middle; the knob shows the stretch it moves in orange |
| `repeats` | a picker for the repeated things (a kit's 16 pads as a 4×4 grid of keys that light green when they sound), and the chosen one's settings beside it |
| `tables` | an editor in the pane: rows of the table, and where a column is a position in a recording, markers on its waveform (a slicer's slices as cyan lines) |
| `recording` | a key with the recording's name that opens the Samples tab to choose another; a recording in use cannot be removed |
| `readings` | numbers in wells, in text colour (they are measured, not set), or a meter: gain reduction falls from the top in orange |
| `Block::picture` | a picture in a well beside the knobs, drawn from its numbers: a spectrum as a filled curve with the EQ's own curve in cyan; a waveform in quiet with the gain over it in orange; a gain-reduction trace scrolling in orange |
| instrument outputs | the OUTPUTS panel names them; each becomes a point of the track's grid |
| the note chain (arpeggiator, scale) | small panels at the left of the instrument's pane, before its own, joined by an arrow |
| presets | a key in the focus line with the preset's name, which opens a list; SAVE AS beside it |

The device output is held at 0 dBFS and counted (`Readout::clipped`): the master's meter has a **clip light** at its top,
red and lit while the count rises, cleared by a click.

## What it still needs from the backend

| Need | For | Suggested |
|---|---|---|
| Asks | the bandmate asking before it touches what the person armed or chose: Allow once, Always in this project, Not now | an `ask` from the port, an `answer` from the person, the remembered answer saved with the project; logged `agent/ask_shown`, `agent/ask_answered` |
| Stopping a turn | Stop keeps what the bandmate has done and ends its turn | a port action that ends another author's open turn |
| Talk | the chip's Talk and holding T | a typed line first, sent to the bandmate through the port's event stream; speech later. The bandmate itself comes back after the skeleton ([contexts](../rules/contexts.md)) |
| The window described | agents see what the person sees | a picture of any view, and the view, the focus and what is visible as data, as [the agent port proposal](agent-port.md#proposal) asks (item 3, how it sees) |

The Docs tab needs no backend: it shows the markdown in `docs/`, which agents read as files, with each fact's label
(**[manual]**, **[rig]** and the rest, from [the hardware pages](../../docs/hardware/README.md)) drawn as a chip, and "tried
on a real unit" from a device page's `tried: yes`.

## How it is seen working

- **Pictures without a screen**, as Junk Synth had: a test that opens no device builds the demo project "Night drive"
  through operations (eight tracks, two groups, two busses, nine scenes, the bandmate's turn 14, as on the canvas), draws
  every screen in [the screens](interface-screens.md) at 1280×720, at 100% and 150%, and writes PNG files to
  `build/pictures/`. They are not compared automatically at first: a person or an agent looks at them, and the first set
  is also checked through a colour-blindness simulation for the hand's cyan against the bandmate's blue. Each new screen,
  and each module's pane, adds its picture to the test.
- **The log** gains an area `ui`, each event with its fields: `view_changed` (view), `focus_changed` (kind, ref),
  `pane_folded` (folded, height), `side_panel` (tab or none), `refusal_shown` (code, label), `scale_changed` (from, to),
  `keys_toggled` (on, track), `learn_linked` (control, target), `dialog_answered` (dialog, answer), `clip_cleared`
  (count); and `ui/metrics` every 10 seconds with paints a second, the slowest paint in ms and frames over 16 ms.

## The order of work

This refines step 5 of [the core's order](core.md#the-order-of-work) and wins where they differ.

1. The frame and the look's parts, with their pictures: title bar, keys, wells, focus line, pane, side panel.
2. Live (clips and scenes are built), then Song (regions), then Mix.
3. The editors: notes, audio, grid, and every module's pane from the catalog as above; the recording panel.
4. The Bandmate tab and activity (with asks, Stop and Talk from the backend), the projects screen, dialogs, menus,
   settings.
5. Linking MIDI controls; the rig and device pages after rigs as data (step 7 of the core).
