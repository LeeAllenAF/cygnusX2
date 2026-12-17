---
name: code-layout
description: Where the code is, which part may use which, how a change to the code is made, and how the version reaches the window. Read before changing or adding code.
context: development
paths:
  - "src/**"
  - "tests/**"
updated: 2026-12-17
---

# Where the code is

| Folder | What | May use |
|---|---|---|
| `src/core` | plain C++20: the project model, time, operations and undo, To Song and To Clip, the catalog of instruments and blocks, the log, the version. See [the core model](core-model.md) | the standard library only. It does not link JUCE, so a JUCE include there does not compile |
| `src/files` | projects on disk: JSON, the project folder, the journal, and the audio folder's WAV files | core and JUCE |
| `src/engine` | plays a project: plans, the transport and click, grids, instruments, mixing, clips. See [the engine](engine.md) | core; no JUCE |
| `src/io` | the audio interface and MIDI inputs, and the silent clock that stands in for them | engine and JUCE |
| `src/agent` | the agent port: MCP and plain HTTP on 127.0.0.1, events, listening. See [the agent port](agent-port.md) | core, engine, files and JUCE; never the app |
| `src/app` | the JUCE app: `Main.cpp`, the `Studio` (the project in its folder, recording, bouncing, launching clips), and `MainWindow` | everything above |
| `tests` | Catch2 tests of the core, the engine, projects on disk and the agent port, one file a part (`test_grid_operations.cpp` for editing grids, `test_catalog.cpp` for the engine against the catalog, `test_clips.cpp` for clips and scenes, `test_agent_*.cpp` for the port) | core, engine, files, agent and Catch2 |

More layers come as the design settles. Each gets a row here, and a check if the line between them matters.

## Adding code

- List a new `.cpp` in its folder's `CMakeLists.txt`. There is no globbing: the list says what is built.
- Call `cygnus_strict(<target>)` on every new target of ours.
- Say how it is seen working: what it logs and measures ([logging and telemetry](logging-and-telemetry.md)).
- Test what you can in the core. A test opens no audio device, MIDI port or window, and writes only to temporary files. The
  agent port's tests run it in-process; one listens on 127.0.0.1 at a port the system picks.
- The rules in [CONTRIBUTING.md](../../CONTRIBUTING.md) hold for every change: saved work keeps loading, the audio thread never waits.

## The version

`project(CygnusX2 VERSION ...)` and `CYGNUS_VERSION_LABEL` in `CMakeLists.txt` are the only place it is set.
`cmake/BuildInfo.cmake` writes `BuildInfo.h` at every build with the commit and whether there were uncommitted changes.
`cygnus::version()` and `cygnus::describe()` in `src/core/Version.h` give it to the window, as "0.1.0 (c25ee94, uncommitted
changes)". Windows' file properties get the number alone.

## The app

- **One copy at a time** (`moreThanOneInstanceAllowed`): later the app holds the audio interface and the MIDI ports. Starting
  it again brings the open copy forward.
- **`--smoke-test`** opens the window, checks it shows, and quits with 0. It may run beside an open copy, so it must never
  open an audio device or a MIDI port.
- **`--silent [--project <folder>]`** opens no device and no window, and serves the agent port on 5866 instead of 5865: a copy
  for agents to try things on. It may run beside an open copy too. See [the agent port](agent-port.md#the-silent-copy).
- **The agent port** starts with the app. If 5865 is taken, the app logs `port/port_taken` and goes on without one.
- **Permanent names**, in `src/app/CMakeLists.txt`: product `CygnusX2`, company `AlienFish`, bundle id
  `tech.alienfish.cygnusx2`. Windows, macOS and DAWs find the app and its saved work by them; never change them.
