---
title: CygnusX2 documentation
description: The map of everything about using CygnusX2 and making music with it - what each section holds, how pages are labelled, and how to add one. Start here.
section: using
kind: overview
tags: [index, how-to-read, contributing]
status: current
updated: 2026-12-17
---

# CygnusX2 documentation

Everything about using CygnusX2 and making music with it. It is written for people and for agents alike: an agent that plays
with you reads the same pages you do. How to build CygnusX2 is in the [README](../README.md#building); how to work on its code
is for developers and lives elsewhere.

## Sections

| Section | What it holds | State |
|---|---|---|
| [hardware](hardware/README.md) | Working alone or with MIDI gear, describing your rig, and one page per device | started: five devices |
| [using](using/README.md) | The manual: each page and feature of the app | started: trying the early app |
| `theory` | Scales, chords, harmony, rhythm and meter | planned |
| `writing` | Composing, arranging, song forms, lyrics | planned |
| `sound-design` | Synthesis, sampling, building sounds | planned |
| `mixing` | Levels, EQ, dynamics, space, busses | planned |
| `mastering` | Loudness, finishing, delivering | planned |
| `genres` | What makes a style: tempo, rhythm, sound, structure | planned |
| `performance` | Playing live, building a set, improvising with the bandmate | planned |

A section gets its folder and its README when its first page is written. A new section is added here and to the check
(`SECTIONS` in `scripts/check_docs.py`).

## Every page starts like this

```yaml
---
title: Strymon TimeLine
description: One sentence - what the page covers, and when to read it.
section: hardware          # one of the sections above
kind: device               # overview, concept, guide, reference, device or rig
tags: [delay, midi-clock]  # a few lower-case words, for search
status: current            # current, draft or planned
updated: 2026-12-17        # when it was last checked
---
```

- **kind** says how to read a page: an *overview* maps a section; a *concept* explains an idea; a *guide* walks through doing
  something; a *reference* is for looking things up; a *device* and a *rig* describe equipment.
- **A device page** also has `maker`, `model`, `device_type` and `tried`. See [devices](hardware/devices/README.md).
- **No value holds ": "**. Write " - " instead, so every YAML reader agrees.

## How sure a fact is

Facts that come from outside, about equipment or about music, carry a label: **[manual]**, **[rig]**, **[dump]**,
**[community]** or **[inferred]**. What each means is under
[how sure each fact is](hardware/README.md#how-sure-each-fact-is). When you confirm or disprove a fact, change its label in the
same change.

## Writing a page

- One subject a page, in plain words and short sentences. Link to the page that explains the next thing rather than
  repeating it.
- Link the sources, never copy them: manuals and books belong to their authors.
- Every page is reachable from this one by following links.
- `python scripts/check_docs.py` checks the frontmatter and the links. It runs with every build's tests.
