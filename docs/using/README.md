---
title: Using CygnusX2
description: The manual's first page - what the early app does today, how to play it from the computer's keys or a MIDI keyboard, launching a clip and going back to the song, how to choose the audio and MIDI devices, and where agents connect. Read before trying a build.
section: using
kind: guide
tags: [getting-started, keys, audio-device, midi, clips, scenes, agents]
status: draft
updated: 2026-12-17
---

# Using CygnusX2

CygnusX2 is being rebuilt for v1.0-beta, and this manual grows with it. The interface is a stand-in until it is designed:
one window that shows what the engine is doing, and two test tracks to play.

## What it does today

- **Three demo tracks:** a synth with a short figure on its lane to hear and bounce, a kit of four drums (kick, snare, hat
  and clap), and an audio track to record onto. They stand in until the real instruments are brought over.
- **A transport** that plays and stops, in 4/4 at 120 beats a minute, with a click on every beat and a higher one on the
  first of each bar.
- **Recording:** arm a track, press R, play. An audio track records the interface's first two inputs; the synth records the
  notes you play to it. When you press R again, or stop, what you recorded becomes a region on the track's lane.
- **Clips and scenes,** the start of the live view: besides its lane in the song, each track has a slot in each scene for a
  clip, a loop it plays over and over. A new project has scene 1, with a two-bar riff on the synth. Launch it (F5) and it
  takes the synth over from the song at the next bar, from the riff's start; send every track back to the song (F6) and the
  synth plays its lane again, also at the next bar. While stopped, a launch starts playing and happens at once. F7 copies
  the riff into the song at the playhead as a region, and undo takes it out again. The synth's line in the window says what
  it plays, and what it plays next. A project made before this has no scenes yet, so F5 says so.
- **Bounce:** the synth's regions, played through its effects and fader, become audio on a new track: one region for each
  stretch where the synth sounds, so the silence between them is left out.
- **Undo** takes back any change, a whole recording included.
- **Your project** lives in `Music\CygnusX2\Projects\Untitled`: the project and the audio you record. Music rather than
  Documents, because Windows may move Documents into a OneDrive, which would sync your takes while they are written. It opens again
  next time as you left it, and is saved when the app closes. If the app stops without closing, a journal of every change
  brings your work back when it starts again. To begin afresh, close the app and move that folder away.
- **A log** of what happens, for agents and for finding problems: `%LOCALAPPDATA%\CygnusX2\logs`, one file a run. It stays
  on your computer.
- **A port for AI agents:** an agent such as Claude Code can read the project, change it, play it and listen to it, from
  your computer only. How to connect one: [working with AI agents](agents.md).

## Playing it

| Key | Does |
|---|---|
| Space | Play, or stop. Stopping goes back to where play started |
| Home | Back to the start |
| C | The click, on or off |
| R | Record, or stop recording. Starts playing if it was stopped |
| F1 | Arm the synth to record what you play |
| F2 | Arm the audio track to record the interface's inputs 1 and 2 |
| F3 | Hear the audio track's input through it while it is armed |
| F4 | An echo on the synth, or off again: a delay on the synth track's grid |
| F5 | Launch scene 1: its clips take their tracks over at the next bar. A project made before scenes gets scene 1, with the synth's riff, at the first press |
| F6 | Every track back to the song, at the next bar |
| F7 | The synth's clip in scene 1 into the song at the playhead, as a region |
| F8 | Stop the synth's clip: the synth is silent until F5 or F6 |
| B | Bounce the synth to a new audio track |
| Ctrl+Z, Ctrl+Y | Undo, redo |
| Ctrl+S | Save now |
| A, W, S, E, D, F, T, G, Y, H, U, J, K | The synth, like a piano's keys from middle C |
| 1, 2, 3, 4 | The kit: kick, snare, hat, clap |

A **MIDI keyboard** plays the synth once its input is turned on: see below. Any keyboard that sends MIDI notes works.

Recording is not yet corrected for the interface's own delay, so a take lands a few milliseconds late. Turn the monitoring
off (F3) when the input already reaches your speakers another way, or you will hear it twice.

## Choosing the audio and MIDI devices

**Audio and MIDI settings**, at the top right of the window, chooses the audio interface (on Windows, ASIO gives the
lowest latency), its inputs, its sample rate and buffer size, and which MIDI inputs to listen to. MIDI inputs start turned
off: a keyboard's port that another program holds can go silent if a second program opens it. Your choices are kept for the
next start.

The window shows the device, and how much of each audio block's time the engine needs ("load"). Over 100% means the
sound breaks up: choose a larger buffer.
