---
name: engine
description: The engine as built - how a project becomes a plan the audio thread plays, the transport and click, launching clips and scenes, track and bus grids, instruments with typed outputs, the devices, and the rules that keep the audio thread from waiting. Read before changing anything in src/engine, src/io or src/app, or anything that runs while sound plays.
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
- **States outlast plans:** `TrackState` (the instrument, its output buffer, the fader's last value), `MixState` (a bus or
  the master) and `GridState` (a built grid and the structure it was built for) are kept by id. A change to the project
  reuses them, so a note that is sounding goes on. A new instrument, a change to its outputs, a sample rate or block size
  makes a new `TrackState`; a change to a grid's blocks or cables builds only the grid again, so notes go on.
- **Settings move without a rebuild.** Instruments and blocks keep their settings as atomics (`SettingValues` in
  `Settings.h`, in the catalog's order); `update` sets them on the states it keeps, and the audio thread reads them each
  block.
- **Commands** from the message thread (`play`, `stop`, `locate`, `setLoop`, `setClick`, `setRecording`, `note`,
  `launchClip`, `launchScene`, `stopClip`, `backToSong`) and notes from the MIDI thread (`midiNote`) go through lock-free
  queues, one for each thread that sends.

## Regions, recording and bouncing (step 3)

- **Audio regions** play from the recordings' samples in memory (`AudioData`, found through an `AudioLookup` that the app
  gives `update`). A region's start in seconds comes from the tempo map when the plan is made; each block finds where in the
  region it is from the time line, so a jump or a loop lands in the right place. A recording at another sample rate is
  played at the right speed, with linear interpolation. An audio track's grid has one stereo point: its regions and, while
  armed and monitoring, its input.
- **Regions of notes** become one sorted list of notes starting and ending (`SequenceEvent`). Each lands on the sample where
  it falls in the block. Notes the regions started end when the music jumps or stops.
- **Recording** captures the device's inputs, as they are, into a lock-free ring (`Capture`, ten seconds at 48 kHz for eight
  inputs, made once). `RecordEvent`s say where a take starts and ends, in ticks and in captured frames; notes played to
  armed instrument tracks while recording come out as `RecordedNote`s. The app (`Studio`) reads all three on its timer,
  writes each armed audio track's inputs to its own WAV file as they arrive, and when the take ends makes recordings and
  regions in one step of history, which undo takes back whole.
- **Bounce**: `soundingSpans` finds where a track's regions sound, joining stretches less than the tail apart, and
  `renderTrack` plays the track alone, soloed, through its grid and fader, faster than real time, into `AudioData` for each.
  The app writes each to a file and puts them as regions on one new audio track, so silence between them is not written.
  A bounce's engine is made `offline`, and keeps out of the log.
- **Listening**: `renderMix` (`Render.h`) plays the whole mix the same way, with nothing armed and no click, for the agent
  port's `listen`. Like `renderTrack` it makes an offline engine of its own, so it runs on any thread; each makes the
  engine's 15 MB capture ring, which a render never uses.

| Part | File | What |
|---|---|---|
| Queues | `Fifo.h` | one sender, one receiver, never waits or allocates |
| Buffers | `Buffer.h` | channels of samples, made off the audio thread at the largest block |
| Instruments | `Instrument.h`, `Instruments.cpp` | typed outputs and settings, as the catalog has them; `test-synth` (level, attack, release, octave; one stereo output) and `test-kit` (level; one to four outputs, the pads counted round them) |
| Settings | `Settings.h` | an instrument's or a block's settings as atomics, set on the message thread, read on the audio thread |
| The grid | `Grid.h`, `Grid.cpp` | blocks with audio and modulation ports, cables, built in play order from a project's `GridLayout`, loops refused. Blocks: `gain`, `delay`, `lfo`, with ports and settings from the catalog |
| Transport | `Transport.h`, `Transport.cpp` | playhead, where play started (stop returns there), the loop; splits a block at the loop's end |
| The engine | `Engine.h`, `Engine.cpp` | plans, mixing, the click, launching clips, metrics |
| Rendering | `Render.h`, `Render.cpp` | `renderMix`, the whole mix offline |
| Devices | `src/io/AudioHost.*` | any audio output, MIDI from the inputs turned on in the settings |
| No devices | `src/io/SilentClock.*` | a thread that calls `process()` in real time at 48 kHz and throws the sound away |
| The app's studio | `src/app/Studio.*` | the project in `Music/CygnusX2/Projects/Untitled`, or the folder it is given, with its journal, the recordings' audio, the engine and the devices or the silent clock; the demo tracks, scene 1 and the synth's clip in it; recording takes and bouncing; launching and To Song for the keys; metrics into the log |

## Clips and scenes: the live view (2026-12-17)

- **A track plays one of three things:** its song lane, a clip, or nothing. A launched clip takes the track over until it
  goes back to the song: its regions are not played meanwhile. `launchClip(track, clip)`, `launchScene(scene)` (every clip
  in the row; tracks with none there play on), `stopClip(track)` and `backToSong(track)` (0 for every track).
- **Each waits for its moment:** the next multiple of the project's `launchQuantize` on the song's time line, worked out on
  the audio thread when the command arrives. While stopped a launch starts the transport and happens at once; a stop or
  back to the song happens at once. A launch still waiting when the transport stops happens then. A jump of the playhead (a
  loop going round, a locate) makes a waiting launch happen at the jump, so a loop shorter than the quantize cannot hold it.
- **A clip plays in its own time** from the moment it launched, and loops: `Live::origin` is where its start falls on the
  time line, moved along with every jump, so a loop of the song does not cut it. Playing again after a stop starts each
  launched clip from its start. A clip of notes lands its notes on the samples a region's on the same bar would (tested).
  An audio clip loops by its length in time, so at another tempo it drifts against the bars: there is no warping yet.
- **Notes end** where what a track plays changes, and on a jump only for tracks playing the song.
- **The state** (`Live` in `TrackState`) is the audio thread's alone. It moves to a track's new state when the plan brings
  one (a new instrument), and a clip that has left the project sends its track back to the song.
- **What each track plays** is written to two atomics after every block; `Engine::plays(track)` reads them on the message
  thread as a `TrackPlay`: song, a clip, or stopped, and a launch waiting. `tidy()` logs each change.
- **Exact samples:** a position summed block after block carries rounding, so turning ticks or seconds into samples allows a
  `nudge` of a millionth of a sample, the same for regions and clips. Without it a note or a clip due exactly on a sample
  landed one early or late.

## Rules

- **The audio thread never allocates, frees, locks, waits, touches a file, or logs.** `process()` and everything it calls
  keep to this. The test "Nothing on the audio thread allocates" counts every allocation through 300 blocks of playing, with
  launches, stops and going back to the song; keep it passing and give it what you add. Asking for a launch logs, so the
  test stops counting while it asks.
- **Make things on the message thread**: buffers, grids, instruments, plans. Never free on the audio thread: hand back.
- **Trust nothing a file says** where the audio thread would pay for it: a setting outside its range plays as its standard
  (`valueOf` in the catalog), and a region or clip plays no further than the audio loaded for it (`framesHeld`, with a
  problem reported).
- **Numbers stay sound:** `process()` flushes denormals for its block (`NoDenormals`), and the delay line keeps no NaN or
  infinity. A new block that feeds back must do the same.
- **A note the new plan will never end is ended at the swap**: a note taken out of a region or a clip while it sounds.
- **A grid is for effects and modulation**; instruments are not grids (decided 2026-12-17). A track's grid has a point for
  each instrument output; a bus's and the master's have one stereo input. With no cables it plays straight through.
- **The engine follows the catalog.** An instrument's or block's ports and settings are those in `src/core/Catalog.h`; the
  tests "The engine's instruments/blocks are as the catalog describes them" hold them to it. A grid the project allowed but
  the engine cannot build plays straight through, and says why.
- **Mixing**: a balance pan (the far side turns down); faders move smoothly over a block; mute silences the strip and its
  sends; a soloed track silences tracks that are not; pre-fader sends leave before the fader.
- **Devices are generic.** No code knows a device by name. MIDI inputs stay closed until turned on in the settings: opening
  a keyboard's port that another program holds can leave it silent.
- **The smoke test and a silent copy open no device**: `Studio(false, folder)`, the folder empty for the smoke test. The
  engine then runs on the `SilentClock`, so the transport moves and notes play as they would aloud.

## What it logs

| Area | Event | When | Fields |
|---|---|---|---|
| `engine` | `prepared` | a device starts | sample_rate, max_block |
| `engine` | `plan_made` (debug) | the project changed | tracks, busses |
| `engine` | `unknown_instrument` | a track asks for an instrument that does not exist | track, instrument |
| `engine` | `grid_refused` | a grid the engine cannot build, which then plays straight through | owner, reason |
| `audio` | `device_started`, `device_stopped`, `device_error`, `device_failed`, `devices_changed` | | device, type, sample_rate, block, output_latency_ms, midi_inputs, message |
| `audio` | `metrics` | every 10 seconds while devices are open | load, peak_load, overloads, blocks, capture_overruns, playing, recording, and xruns when the device counts them |
| `app` | `started`, `stopped` | | version |
| `engine` | `audio_missing` | a region or a clip plays a recording whose audio is not loaded | region or clip, recording |
| `live` | `launch_asked` | a clip or scene launched, a track stopped or sent back to the song, when asked (the audio thread cannot log when it happens) | what (`clip`, `scene`, `stop`, `song`), track, clip, scene, ticks, quantize |
| `live` | `track_plays` | what a track plays changed, seen by `tidy()` on the message thread | track, plays (`song`, `stopped`, `clip:7`), ticks |
| `record` | `take_started`, `take_finished`, `bounced` | | ticks, audio_tracks, inputs, applied, track, regions, seconds |

## Not yet

- Recording into a clip slot, and recording a performance of launched clips into the song as regions: they come with the
  live view's interface. Recording stays to the song lane.
- Warping audio clips to the tempo; a launch quantize that follows the meter (it counts ticks from 0); launching from MIDI.
- Sample-accurate timing for notes played live (they land at the start of the next block; notes from regions and clips
  are exact); tempo changes inside a block (they wait for the next).
- Recording: no count-in, punch or takes in a loop yet; no compensation for the interface's latency, so a take lands a few
  milliseconds late; long recordings are held whole in memory to play; the files of undone takes stay in `audio/`.
- Bus solo; the click on an output of its own.
- The window is a stand-in: the demo tracks, scene 1 with the synth's clip, the computer keys (F5 to F8 for the live view),
  and JUCE's own device settings.
