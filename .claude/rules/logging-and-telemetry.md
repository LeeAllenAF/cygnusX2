---
name: logging-and-telemetry
description: Why every change must log and measure what it does, how logs and measurements are shaped and kept, what stays on the machine, and what is built so far. Read before writing any code, and before reviewing the app or the way it is made.
context: development
paths:
  - "src/**"
  - "scripts/build.py"
  - "scripts/repo.py"
  - "scripts/worktree.py"
updated: 2026-12-17
---

# Logging and telemetry

**A change is not done until an agent can tell, without a person watching, that it works and when it stops working.** Agents
review, tune and repair CygnusX2 from what it records about itself: its logs and its measurements. Something that records
nothing cannot be improved by them. So a pull request that adds behaviour also says how that behaviour is seen.

The question every change answers: *if this broke tomorrow, what would an agent read to find out, and where?*

## Logs: what happened

- **One JSON object per line**, so agents and tests can search them without guessing at formats:
  `{"time": "2026-12-17T16:02:11.482Z", "level": "info", "area": "midi", "event": "port_opened", "port": "MPK49"}`
- **`event` names are stable** and written in snake_case. Agents, tests and dashboards search by them, so renaming one is like
  renaming a saved setting: add a new one rather than change an old one.
- **Levels:** `error`, something the player lost or heard; `warn`, something went wrong and was recovered; `info`, the
  boundaries: start and stop, a device opened or lost, work saved or loaded, a setting changed; `debug`, detail, off unless
  asked for.
- **Errors carry their cause:** what was tried, with what, and what the system answered.

## Telemetry: how well it is going

Measurements over time, written as log lines with `"event": "metrics"` at a fixed rate, and served by the agent port when it
returns. For the app: how long each audio callback took against its budget, dropouts, latency, MIDI events in and out and how
late they were, CPU, memory, how long it took to start. For the way it is made: how long builds and tests take, and how much
disk they use.

## The audio thread

The audio thread never logs (see [CONTRIBUTING.md](../../CONTRIBUTING.md)): writing a line can wait on a lock or a file. It
counts and stamps into memory set aside before it starts, without locks. A thread that is allowed to wait reads those
counts and writes the logs and measurements.

## Where they are kept

- **The app:** one file per run under `%LOCALAPPDATA%\CygnusX2\logs\`. It keeps the newest ten runs and 50 MB at most.
  The laptop's disk is small.
- **Tests:** a log in memory or in a temporary folder, which a test can read to check what was logged.
- **The way CygnusX2 is made:** `build/telemetry/*.jsonl` in the main checkout, each file kept to its newest 2000 lines.
  Worktrees write there too, so nothing is lost when one is removed.

## What stays on the machine

Everything. Nothing is sent anywhere unless the player turns it on, for that destination, and can read what is sent. Logs
may hold what debugging needs, such as a note number or a device name. They never hold keys, tokens, passwords or anything
the player said to the bandmate.

## What is built

| Part | State |
|---|---|
| Build telemetry: `build/telemetry/builds.jsonl`, one line per run of `scripts/build.py`: preset, seconds per step, the result, which tests failed, the commit, whether in a worktree | built |
| Worktree telemetry: `build/telemetry/worktrees.jsonl`, one line per worktree made or removed, with the disk it freed | built |
| The log itself, `src/core/Log.h`: JSON lines, a sink in memory that tests read, and a file sink that keeps its folder to the limits above | built |
| What the core logs: every change, refusal, undo and turn, and saving and opening (see [the core model](core-model.md#what-it-logs)) | built |
| The app's log in `%LOCALAPPDATA%\CygnusX2\logs`, one file a run, with the devices, the engine and every change, a grid's settings and cables included (see [the engine](engine.md#what-it-logs)) | built |
| Audio metrics every 10 seconds: load, peak, overloads, xruns, recording and captured blocks lost | built |
| Recording takes and bounces in the log | built |
| The live view in the log: each launch when asked (`live/launch_asked`), and what each track plays when it changes (`live/track_plays`), since the audio thread cannot log the moment itself | built |
| A test that playing allocates nothing on the audio thread | built |
| The agent port's log: every request, refusal and event stream (see [the agent port](agent-port.md#what-it-logs)) | built |
| A silent copy's log, in `%TEMP%\CygnusX2\silent logs`, apart from the app's | built |
| Metrics through the agent port | partly: `get_state` gives the engine's load; the audio metrics are not served |
| A log that the window shows | not built: it comes with the interface |
