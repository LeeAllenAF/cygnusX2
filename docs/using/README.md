---
title: Using CygnusX2
description: The manual's first page - what the early app does today, how to play it from the computer's keys or a MIDI keyboard, and how to choose the audio and MIDI devices. Read before trying a build.
section: using
kind: guide
tags: [getting-started, keys, audio-device, midi]
status: draft
updated: 2026-12-17
---

# Using CygnusX2

CygnusX2 is being rebuilt for v1.0-beta, and this manual grows with it. The interface is a stand-in until it is designed:
one window that shows what the engine is doing, and two test tracks to play.

## What it does today

- **Two test tracks:** a synth, and a kit of four drums (kick, snare, hat and clap). They are here to try the engine with,
  until the real instruments are brought over.
- **A transport** that plays and stops, in 4/4 at 120 beats a minute, with a click on every beat and a higher one on the
  first of each bar.
- **A log** of what happens, for agents and for finding problems: `%LOCALAPPDATA%\CygnusX2\logs`, one file a run. It stays
  on your computer.

## Playing it

| Key | Does |
|---|---|
| Space | Play, or stop. Stopping goes back to where play started |
| Home | Back to the start |
| C | The click, on or off |
| A, W, S, E, D, F, T, G, Y, H, U, J, K | The synth, like a piano's keys from middle C |
| 1, 2, 3, 4 | The kit: kick, snare, hat, clap |

A **MIDI keyboard** plays the synth once its input is turned on: see below. Any keyboard that sends MIDI notes works.

## Choosing the audio and MIDI devices

**Audio and MIDI settings**, at the top right of the window, chooses the audio interface (on Windows, ASIO gives the
lowest latency), its sample rate and buffer size, and which MIDI inputs to listen to. MIDI inputs start turned off: a
keyboard's port that another program holds can go silent if a second program opens it. Your choices are kept for the next
start.

The window shows the device, and how much of each audio block's time the engine needs ("load"). Over 100% means the
sound breaks up: choose a larger buffer.
