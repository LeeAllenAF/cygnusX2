---
title: Performance
description: The map of the pages on playing live - improvising, playing with a person as an AI bandmate, live sets and looping, DJ craft - and what CygnusX2 can do of it today, including how precisely an agent can time notes. Read before playing live, jamming with a person, or building a set.
section: performance
kind: overview
tags: [performance, live, improvisation, index]
status: current
updated: 2026-12-18
---

# Performance

Music made in the moment, in front of or with someone. The other sections are about making a piece; these pages are about
playing it, changing it as it goes, and listening while you play.

| Page | For |
|---|---|
| [Improvising](improvising.md) | How improvisers think: vocabulary and patterns, motifs, space, listening, taking a risk and recovering |
| [Playing with a person](playing-with-a-person.md) | Being an AI bandmate: leading and following, offering without taking over, what research and musicians say they want |
| [Live sets and looping](live-sets-and-looping.md) | Clips and scenes, building and pacing a set, transitions, live looping |
| [DJ craft](dj-craft.md) | Phrasing, beatmatching, harmonic mixing, EQ and the bass swap, reading a room |

## In CygnusX2 today

- **Clips and scenes:** each track has a slot in each scene for a looping clip. Launching a scene takes its tracks over at the
  next bar; sending tracks back to the song happens at the next bar too ([using CygnusX2](../using/README.md#what-it-does-today)).
- **An agent can play:** `play_notes` plays notes on a track now, `transport` starts and stops, and `apply` changes the
  project ([working with AI agents](../using/agents.md)).
- **Timing is the limit.** Notes an agent sends play when they arrive, timed by the app's message thread, their ends to about
  10 ms; nothing an agent sends is stamped in bars and beats yet. Researchers building instruments put the limit for
  intimate control at about 10 ms of delay with no more than 1 ms of variation [study], so an agent cannot yet play tightly
  in time with a person note by note. It can change clips, scenes and settings, which take effect on the next bar, and it can
  write parts ahead of time. Say so when a person asks it to play along.
- **No bandmate yet.** The skills for playing, which will go in `play/`, are not written; these pages are their groundwork.

## How sure

Research on improvisation, ensembles and human-AI co-creation carries **[study]**; what performers commonly do
**[practice]**; our conclusions **[inferred]**. Most studies were small: a few dozen people, or one tradition. The labels are
on [the first page](../README.md#how-sure-a-fact-is).

## Sources

- Wessel and Wright, "Problems and Prospects for Intimate Musical Control of Computers", Computer Music Journal, 2002.
  https://arxiv.org/abs/2010.01570
