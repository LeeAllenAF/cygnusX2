---
title: CygnusX2 documentation
description: The map of everything about using CygnusX2 and making music with it - what each section holds, how pages are labelled, and how to add one. Start here.
section: using
kind: overview
tags: [index, how-to-read, contributing]
status: current
updated: 2026-12-18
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
| [theory](theory/README.md) | Notes, scales and keys, chords, rhythm and meter | started: three reference pages |
| [writing](writing/README.md) | Composing: melody, harmony, groove, song forms, arranging, lyrics, emotion, borrowing and the law | started: eight pages |
| [sound-design](sound-design/README.md) | Synthesis, shaping sounds, words for sounds, recipes, effects | started: five pages |
| [mixing](mixing/README.md) | Audio engineering: recording, levels, EQ, dynamics, space, the low end, drums, workflow, listening with numbers, machine listening | started: ten pages |
| [mastering](mastering/README.md) | Loudness, the master chain, delivering | started: three pages |
| [genres](genres/README.md) | What makes a style: electronic and dance, beats, songs and bands, chillstep and glitch | started: three pages |
| [performance](performance/README.md) | Improvising, playing with a person as a bandmate, live sets and looping, DJ craft | started: four pages |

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

Facts that come from outside, about equipment or about music, carry a label. When you confirm or disprove a fact, change its
label in the same change.

| Label | Meaning | Used for |
|---|---|---|
| **[manual]** | In the maker's or service's own documentation | equipment, streaming services |
| **[rig]** | Seen on a real unit, in the [example studio rig](hardware/example-studio-rig.md) | equipment |
| **[dump]** | Read from published factory preset files of another unit | equipment |
| **[community]** | From other people's projects. Good, but test before relying on it | equipment |
| **[standard]** | In a published standard or specification (ITU, EBU, AES, ISO, MIDI), or plain arithmetic of physics | music and sound |
| **[study]** | Found by research: a listening study, a count of songs. Its source is at the foot of the page | music and sound |
| **[practice]** | What engineers, producers and teachers commonly write and do. A place to begin, not a law | music and sound |
| **[law]** | A statute or court decision, as reported on the date given. Not legal advice | music and sound |
| **[inferred]** | Our conclusion or arithmetic. Test it | both |

More on the equipment labels under [how sure each fact is](hardware/README.md#how-sure-each-fact-is).

On the pages about music, label numbers and specific claims, not every sentence: general explanation of the craft needs no
label. A label at the end of a paragraph or a table's lead-in covers what it introduces.

## For agents that make music

The pages on [theory](theory/README.md), [writing](writing/README.md), [sound design](sound-design/README.md),
[mixing](mixing/README.md), [mastering](mastering/README.md), [genres](genres/README.md) and
[performance](performance/README.md) are written so an agent playing with a person can work as a
musician, producer and engineer would. Start with [playing with a person](performance/playing-with-a-person.md) for how to work with a
person, and [listening with numbers](mixing/listening-with-numbers.md) for how to check a result through the agent port. They
describe music in general; what CygnusX2 can do today is said in each section's first page. The app does not yet install
them in the player's folder with the rest of what a playing agent reads: until it does, point the agent at this folder.

## Writing a page

- One subject a page, in plain words and short sentences. Link to the page that explains the next thing rather than
  repeating it.
- Link the sources, never copy them: manuals and books belong to their authors.
- Every page is reachable from this one by following links.
- `python scripts/check_docs.py` checks the frontmatter and the links. It runs with every build's tests.
