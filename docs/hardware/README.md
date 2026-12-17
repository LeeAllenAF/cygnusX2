---
title: Hardware
description: How CygnusX2 works with no hardware, with any MIDI device, or with a rig you describe - and what is known about each device so far. Read before connecting equipment, or adding support for a device.
section: hardware
kind: overview
tags: [midi, rig, devices, clock]
status: current
updated: 2026-12-17
---

# Hardware

CygnusX2 needs no particular equipment. It works three ways, and you can move between them at any time:

1. **On its own:** a computer and its speakers or headphones. Everything can be played with the mouse, the computer keyboard
   and the agent.
2. **With any MIDI device:** a keyboard, pads or knobs that send standard MIDI play notes and can be linked to any control.
   Nothing needs to be known about the device beforehand.
3. **With a rig:** you describe the equipment around you, how it is connected and what it does, and CygnusX2 gives each
   device the context and controls it deserves. See [rigs](rigs.md).

**State:** CygnusX2 does not talk to hardware yet. The pages below hold what was learned while building the earlier app,
Junk Synth, for when it does.

## Pages

| Page | What |
|---|---|
| [Rigs](rigs.md) | What a rig is, what describing one gives you, and what devices have in common |
| [The example studio rig](example-studio-rig.md) | A real rig, described as a worked example: wiring, clock and levels |
| [Devices](devices/README.md) | One page per device: its MIDI reference, what a computer can send and read, known problems |

## How sure each fact is

| Label | Meaning |
|---|---|
| **[manual]** | In the maker's own documentation |
| **[rig]** | Seen on a real unit, in the [example studio rig](example-studio-rig.md) |
| **[dump]** | Read from published factory preset files of another unit |
| **[community]** | From other people's projects. Good, but test before relying on it |
| **[inferred]** | Our conclusion. Test it |

When you confirm or disprove a fact on real equipment, change its label in the same change.

## Rules for working with equipment

- **Ask before sending anything that stores or overwrites** on a device: preset dumps, saving a preset, changing its own
  settings. Each device page says which messages do that.
- **Start with levels down** when a cable moves or a new device joins a loop.
- **The manuals are linked, not copied here**, because they belong to their makers.
