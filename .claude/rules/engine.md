---
name: engine
description: The engine as built - how a project becomes a plan the audio thread plays, the transport and click, track and bus grids, instruments with typed outputs, the devices, and the rules that keep the audio thread from waiting. Read before changing anything in src/engine, src/io or src/app, or anything that runs while sound plays.
context: development
paths:
  - "src/engine/**"
  - "src/io/**"
  - "src/app/Studio.*"
updated: 2026-12-17
---

# The engine

Step 2 of [the core proposal](../proposals/core.md), built on 2026-12-17. The engine plays a project. It is plain C++20 like
the core, so it is tested with no audio device; `src/io` joins it to the devices through JUCE.

## How sound gets made

```
message thread                                    audio thread (process(), once a block)
--------------                                    --------------------------------------
History change -> Engine::update(project)
  makes a Plan: tracks, busses in feed order,     takes the newest Plan, hands the old one back
  gains, routes, tempo and meter maps             runs the commands and MIDI notes waiting
  keeps TrackState / MixState by id               transport -> stretches -> click positions
  next_ (atomic pointer) -------------------->    each track: instrument -> its grid -> fader -> bus or master, sends
Engine::tidy() <----- retired_ (queue) -------    each bus in order: grid -> fader -> onwards; master: grid -> fader
  frees old plans                                 the click beside the master; outputs
```

- **A Plan** is everything one block needs, made on the message thread and never touched there again once handed over.
- **States outlast plans:** `TrackState` (the instrument, its output buffer, its grid, the fader's last value) and
  `MixState` (a bus or the master) are kept by id. A change to the project reuses them, so a note that is sounding goes on.
  A new instrument, sample rate or block size makes a new state.
- **Commands** from the message thread (`play`, `stop`, `locate`, `setLoop`, `setClick`, `note`) and notes from the MIDI
  thread (`midiNote`) go through lock-free queues, one for each thread that sends.

| Part | File | What |
|---|---|---|
| Queues | `Fifo.h` | one sender, one receiver, never waits or allocates |
| Buffers | `Buffer.h` | channels of samples, made off the audio thread at the largest block |
| Instruments | `Instrument.h`, `Instruments.cpp` | typed outputs; `test-synth` (one stereo output) and `test-kit` (four, one a drum) |
| The grid | `Grid.h`, `Grid.cpp` | blocks with audio and modulation ports, cables, built in play order, loops refused. Blocks: `gain`, `delay`, `lfo` |
| Transport | `Transport.h`, `Transport.cpp` | playhead, where play started (stop returns there), the loop; splits a block at the loop's end |
| The engine | `Engine.h`, `Engine.cpp` | plans, mixing, the click, metrics |
| Devices | `src/io/AudioHost.*` | any audio output, MIDI from the inputs turned on in the settings |
| The app's studio | `src/app/Studio.*` | the project, its history, the engine and the devices; the demo tracks; metrics into the log |

## Rules

- **The audio thread never allocates, frees, locks, waits, touches a file, or logs.** `process()` and everything it calls
  keep to this. The test "Nothing on the audio thread allocates" counts every allocation through 300 blocks of playing; keep
  it passing and give it what you add.
- **Make things on the message thread**: buffers, grids, instruments, plans. Never free on the audio thread: hand back.
- **A grid is for effects and modulation**; instruments are not grids (decided 2026-12-17). A track's grid has a point for
  each instrument output; a bus's and the master's have one stereo input.
- **Mixing**: a balance pan (the far side turns down); faders move smoothly over a block; mute silences the strip and its
  sends; a soloed track silences tracks that are not; pre-fader sends leave before the fader.
- **Devices are generic.** No code knows a device by name. MIDI inputs stay closed until turned on in the settings: opening
  a keyboard's port that another program holds can leave it silent.
- **The smoke test opens no device**: `Studio(false)`.

## What it logs

| Area | Event | When | Fields |
|---|---|---|---|
| `engine` | `prepared` | a device starts | sample_rate, max_block |
| `engine` | `plan_made` (debug) | the project changed | tracks, busses |
| `engine` | `unknown_instrument` | a track asks for an instrument that does not exist | track, instrument |
| `audio` | `device_started`, `device_stopped`, `device_error`, `device_failed`, `devices_changed` | | device, type, sample_rate, block, output_latency_ms, midi_inputs, message |
| `audio` | `metrics` | every 10 seconds while devices are open | load, peak_load, overloads, blocks, xruns, playing |
| `app` | `started`, `stopped` | | version |

## Not yet

- Grids in the project, and operations to edit them: the grid runs, tested with blocks built in code, but every grid is
  "through" for now.
- Clips, regions and recording (step 3); sample-accurate MIDI timing (notes land at the start of the next block); tempo
  changes inside a block (they wait for the next).
- Bus solo; the click on an output of its own.
- The window is a stand-in: two demo tracks, the computer keys, and JUCE's own device settings.
