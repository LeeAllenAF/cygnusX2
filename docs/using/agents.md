---
title: Working with AI agents
description: How an AI agent such as Claude Code connects to CygnusX2 and what it can do there - read the project, change it, play and listen - and why it all stays on your computer. Read before asking an agent to work in the app.
section: using
kind: guide
tags: [agents, mcp, claude-code, privacy]
status: current
updated: 2026-12-18
---

# Working with AI agents

CygnusX2 has a door for AI agents, its **agent port**. Through it an agent reads your project, changes it the way you would,
plays it, and listens to what it made. It speaks MCP, the protocol agents such as Claude Code use for their tools, so an agent
needs nothing more than the address.

## It stays on your computer

- The port answers only programs on this computer, at `127.0.0.1`. Nothing from the network reaches it, and it turns away
  web pages, even ones open in your own browser.
- Nothing is sent anywhere. Your project, its sound and what the agent does stay on your computer.
- There is no password or key yet, so any program you run can use it. Run only agents you trust.
- What agents do is written to the app's log, in `%LOCALAPPDATA%\CygnusX2\logs`, with the name each agent gives itself.

## Connecting Claude Code

Start CygnusX2 first, then, in a terminal:

```powershell
claude mcp add --transport http cygnusx2 http://127.0.0.1:5865/mcp
```

Claude Code then has CygnusX2's tools in every session. Ask it, for example, to add a bass line under the synth's figure, or
to tell you how loud the mix is.

If another program already uses port 5865 (the older Junk Synth does), CygnusX2 runs without its port, and its log says
`port_taken`. Close the other program and start CygnusX2 again.

## What an agent can do

| Tool | Does |
|---|---|
| `get_state` | reads the whole project, what is playing, and where the playhead is |
| `apply` | changes the project: adds tracks, regions of notes, busses, sends, tempo, key and more, all at once or not at all |
| `undo`, `redo` | the same as Ctrl+Z and Ctrl+Y |
| `take_back` | takes back the agent's own last change, or its whole turn, and keeps what you changed since |
| `begin_turn`, `end_turn` | groups an agent's changes into one piece of work, taken back together |
| `transport` | plays, stops, moves the playhead, loops, turns the click and recording on or off |
| `play_notes` | plays notes on a track now |
| `listen` | renders the music silently and measures it: how loud, how bright or bassy, where sound starts and ends |
| `describe` | lists every change an agent can make, with an example of each |

**Knowing music:** an agent that makes music with you can read the pages on [theory](../theory/README.md),
[writing](../writing/README.md), [sound design](../sound-design/README.md), [mixing](../mixing/README.md) and
[mastering](../mastering/README.md), and [listening with numbers](../mixing/listening-with-numbers.md) says how it judges what
`listen` measures.

**What you hear:** `transport` and `play_notes` play through your speakers, as if you pressed play or a key. `listen` never
plays aloud: it works out the sound in the background.

**Taking it back:** every change an agent makes is one step of undo, like yours. Ctrl+Z takes back the newest step, whoever
made it. An agent's `take_back` takes back only its own work.

## A silent copy for trying things

An agent can try ideas on a copy of CygnusX2 that makes no sound and opens no window:

```powershell
CygnusX2.exe --silent
```

It opens no audio interface or MIDI port, so it runs beside the copy you are playing without disturbing it. Its port is
`http://127.0.0.1:5866/mcp`, and it works on a fresh project in your temp folder; `--project <folder>` gives it another.
Stop it by sending it `POST http://127.0.0.1:5866/quit`: it quits and removes its fresh project folder. The copy you play
refuses that request. If the silent copy no longer answers, `taskkill /F /PID <its process id>`, and delete its project
folder if it was a fresh one.

## For scripts

The same requests work as plain HTTP with JSON, for scripts and `curl`. Open `http://127.0.0.1:5865/` for the list of every
request, and `GET /events` follows every change as it happens.
