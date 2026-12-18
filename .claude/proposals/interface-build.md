---
name: interface-build
description: Building the interface designed on 2026-12-17 - how it maps to the core and the catalog, what it still needs from the backend (asks, stopping a turn, talking, catalog sections and readings), how it is seen working (pictures, the demo project, log events), and the order of work. Read before writing any code of the window.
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
- **The catalog draws instruments and blocks** (`src/core/Catalog.h`). From each `SettingInfo` it takes the name, the unit,
  the range (`low`, `high`), the `standard` (Alt-click restores it), `whole` and `about` (the hint): enough for a knob with
  its label, its value in its unit, typing after a double-click, and a hint. Ports (`PortInfo`) become the grid's points.
- **Live, Song and Mix read the same model the agent port reads**, so what an agent changes appears as it happens.
- **The bandmate's turns** are `History::beginTurn` and `endTurn`; Undo turn is `takeBack` of the bandmate's latest turn.

## What it needs from the backend

None of these exists yet; each is new work, with its operation or port action, its test and its log events.

| Need | For | Suggested |
|---|---|---|
| Sections or groups in `SettingInfo` | an instrument page in panels (oscillator, filter, envelope) | a `group` word per setting |
| Labels for whole values | keys instead of a knob for a whole setting with six values or fewer (a wave's shapes) | a list of value names |
| Readings a block publishes | the pictures: a filter's curve, an envelope's or LFO's shape, gain reduction, a delay's taps | defined per block in `proposals/modules.md` (on the branch `v1`) |
| Asks | the bandmate asking before it touches what the person armed or chose: Allow once, Always in this project, Not now | an `ask` from the port, an `answer` from the person, the remembered answer saved with the project; logged `agent/ask_shown`, `agent/ask_answered` |
| Stopping a turn | Stop keeps what the bandmate has done and ends its turn | a port action that ends another author's open turn |
| Talk | the chip's Talk and holding T | a typed line first, sent to the bandmate through the port's event stream; speech later. The bandmate itself comes back after the skeleton ([contexts](../rules/contexts.md)) |
| The window described | agents see what the person sees | a picture of any view, and the view, the focus and what is visible as data, as [the agent port proposal](agent-port.md#proposal) asks (item 3, how it sees) |

Until sections and value labels exist, an instrument's page is one panel of knobs in the catalog's order; until readings
exist, a block shows its knobs alone. The Docs tab needs no backend: it shows the markdown in `docs/`, which agents read as
files, with each fact's label (**[manual]**, **[rig]** and the rest, from [the hardware pages](../../docs/hardware/README.md))
drawn as a chip, and "tried on a real unit" from a device page's `tried: yes`.

## How it is seen working

- **Pictures without a screen**, as Junk Synth had: a test that opens no device builds the demo project "Night drive"
  through operations (eight tracks, two groups, two busses, nine scenes, the bandmate's turn 14, as on the canvas), draws
  every screen in [the screens](interface-screens.md) at 1280×720, at 100% and 150%, and writes PNG files to
  `build/pictures/`. They are not compared automatically at first: a person or an agent looks at them, and the first set
  is also checked through a colour-blindness simulation for the hand's cyan against the bandmate's blue. Each new screen
  adds its picture to the test.
- **The log** gains an area `ui`, each event with its fields: `view_changed` (view), `focus_changed` (kind, ref),
  `pane_folded` (folded, height), `side_panel` (tab or none), `refusal_shown` (code, label), `scale_changed` (from, to),
  `keys_toggled` (on, track), `learn_linked` (control, target), `dialog_answered` (dialog, answer); and `ui/metrics` every
  10 seconds with paints a second, the slowest paint in ms and frames over 16 ms.

## The order of work

This refines step 5 of [the core's order](core.md#the-order-of-work) and wins where they differ.

1. The frame and the look's parts, with their pictures: title bar, keys, wells, focus line, pane, side panel.
2. Live (clips and scenes are built), then Song (regions), then Mix.
3. The editors: notes, audio, grid, and instrument pages from the catalog; the recording panel.
4. The Bandmate tab and activity (with asks, Stop and Talk from the backend), the projects screen, dialogs, menus,
   settings.
5. Linking MIDI controls; the rig and device pages after rigs as data (step 7 of the core).
