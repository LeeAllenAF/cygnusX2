---
title: Devices
description: The device pages, what each holds, and how a new device's page is laid out and researched. Read before adding a device, or to find what is known about one.
section: hardware
kind: overview
tags: [devices, midi, template]
status: current
updated: 2026-12-17
---

# Devices

One page per device, with what a computer can send it and read from it. A page is written once, from the maker's
documentation and from trying it, and serves people, agents and the app's support for the device alike.

| Page | Type | Tried on a real unit |
|---|---|---|
| [Akai MPK49](akai-mpk49.md) | keyboard | yes |
| [Strymon TimeLine](strymon-timeline.md) | effect | yes |
| [PreSonus Studio 68c](presonus-studio-68c.md) | audio interface | yes |
| [Fractal Audio Axe-Fx II](fractal-axe-fx-ii.md) | amp modeller | no |
| [Novation Launchpad](novation-launchpad.md) | pad grid | no |

## A device page

Its frontmatter has the keys every page has (see [the documentation](../../README.md#every-page-starts-like-this)), with
`kind: device`, and four more:

```yaml
maker: Strymon
model: TimeLine
device_type: effect   # keyboard, controller, pad-grid, effect, amp-modeller, audio-interface, synth or drum-machine
tried: yes            # yes if anything on the page was seen on a real unit
```

Its sections, in this order, leaving out what does not apply:

1. **At a glance:** what it is, in a table.
2. **Connections:** its MIDI ports and audio connections, and how they are named on a computer.
3. **What the computer can send and read:** what it accepts, and what it sends back.
4. **MIDI reference:** clock, choosing presets, controls, SysEx.
5. **Known problems.**
6. **Ideas for CygnusX2:** how the app could support it, and what the earlier app did.
7. **Sources:** links to the manuals and other references, never copies.

Every outside fact carries a label from [how sure each fact is](../README.md#how-sure-each-fact-is). Messages that store or
overwrite something on the device are marked, so nothing sends them without asking.
