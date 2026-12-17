---
title: Rigs
description: What a rig is in CygnusX2 - the devices around you, how they are connected, and what they do - what describing one will give you, and what devices have in common. Read before setting up equipment, or designing support for it.
section: hardware
kind: concept
tags: [rig, midi, clock, effects-loop, devices]
status: draft
updated: 2026-12-17
---

# Rigs

A **rig** is the equipment around CygnusX2 and how it is joined up: keyboards and controllers, outboard effects, amp
modellers, synths and drum machines, the audio interface, and the cables between them. Describing your rig is optional.
Without it, any MIDI device still plays notes and can be linked to any control.

**State:** this is the design. CygnusX2 cannot describe a rig yet. The earlier app, Junk Synth, supported one particular
rig, written into its code; it is kept as the [example studio rig](example-studio-rig.md).

## What a rig is made of

| Part | What it says | Example |
|---|---|---|
| **Device** | A piece of equipment, by maker and model, with its [device page](devices/README.md) if there is one | Strymon TimeLine |
| **MIDI connection** | Which port reaches it, on which channel, and whether it answers | TimeLine on channel 5, through the keyboard's MIDI OUT |
| **Audio connection** | Which interface inputs and outputs it uses, and how loud it may get | TimeLine on outputs and inputs 3+4, at most -10 dB |
| **Clock** | Who keeps time, and who follows | CygnusX2 sends clock; the TimeLine and the keyboard's arpeggiator follow |
| **Role** | What the device is for in this rig | delay on an effects loop; the keyboard that plays and controls |

## What describing it gives you

- **Context:** what each device can do, what CygnusX2 can send it and read back, and its known problems, from its device page.
  An agent that helps you reads the same.
- **Controls:** a panel for each device that can be controlled, such as the TimeLine's knobs and presets, and a picture of each
  controller with what each of its controls is linked to.
- **Safe defaults:** levels that cannot overload a device's inputs, clock sent only where it is wanted, and messages that store
  or overwrite never sent without asking.
- **Presets that travel with a sound:** a sound can choose the outboard preset it was made with, such as a TimeLine preset.

A device with no page yet still works as a plain MIDI or audio device. Later, an agent will research a new device and write its
page and its panel; until then, a page is written by hand from its manual.

## What devices have in common

Worth building once for every device, not once for each:

1. **Messages to outside gear.** Many devices choose presets with CC 0 and a program change. A small "external device"
   (name, port, channel, program), saved partly with the rig and partly with the sound, covers them.
2. **Clock to more than one port.** A keyboard's arpeggiator, a delay and an amp modeller can all want it.
3. **SysEx in and out, away from the audio thread.** Messages are long and slow: preset backups, device questions.
4. **A MIDI channel each.** Devices react to each other's numbers when they share one. The example rig keeps its keyboard on
   2, the TimeLine on 5 and the Axe-Fx II on 6.
5. **Reading back what a device says**, kept apart from what is played, so turning a knob on a pedal moves its panel without
   playing a note.
6. **Levels for every audio connection**, so a loop can never overload a device.
