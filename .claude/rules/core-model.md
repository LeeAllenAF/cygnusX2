---
name: core-model
description: The application core as built - ids, time maps, the project model with its regions, clips and scenes, operations, undo and agents' turns, the structured log, and projects on disk - with the rules for changing them. Read before changing anything in src/core or src/files, or any code that changes a project.
context: development
paths:
  - "src/core/**"
  - "src/files/**"
updated: 2026-12-17
---

# The core model

Step 1 of [the core proposal](../proposals/core.md), built on 2026-12-17. It makes no sound yet, and is tested without one.

## The parts

| File | What |
|---|---|
| `src/core/Id.h` | `Ref`: a kind and an id. Written as text, `"track:12"`, `"bus:3"`, `"scene:4"`, `"clip:9"`, `"master"`, `"project"`. One counter (`Project::nextId`) hands out ids for every kind; an id is never reused |
| `src/core/Time.h` | `Ticks`, 960 a quarter note. `MeterMap` (changes at bars), `TempoMap` and `KeyMap` (changes at ticks), each a `Changes` list that always has a change at 0. `BarBeat`, counted from 0. The 18 scales of Junk Synth, saved by id (`"dorian"`) |
| `src/core/Catalog.h` | The catalog: every instrument and grid block there is, as data. Its settings (name, unit, range, standard, whether whole, whether it shapes the outputs) and its ports. `instrumentOutputs` gives an instrument's outputs for its settings |
| `src/core/Project.h` | `Project`: tracks (`instrument` or `audio`, each naming its instrument by id, such as `"test-synth"`, with its `instrumentSettings`) in track-list order, groups (organising only), busses in mixer order, the master, the pool of `Recording`s, the live view's `Scene`s in row order, and `launchQuantize`. A track has `Region`s on its song lane, `Clip`s in the live view, and its recording settings (`input`, `inputChannels`, `armed`, `monitor`). Tracks, busses and the master each have a `GridLayout`. `Strip` and `Send` are what tracks and busses share in the mixer |
| `src/core/Audio.h` | `AudioData`, a recording's samples in memory, and `AudioLookup`, how the engine finds them |
| `src/core/Operation.h` | The 36 operations, and `applyTo(project, operation)`: it applies one, or refuses it and changes nothing. It returns the operation as done (new ids filled in) and the operations that undo it. `propertyRules()` lists what `Set` can change |
| `src/core/Clips.h` | To Song and To Clip: `clipToSong` and `regionToClip` return the operations to apply as one step, or why not |
| `src/core/History.h` | The one way a project changes: `apply` (several operations, all or nothing), gestures that join one step, `undo`, `redo`, an agent's `beginTurn`/`endTurn`, `takeBack` of one author's latest step or turn, and listeners told every `Change` |
| `src/core/Log.h` | The structured log: `log::info(area, event, fields)`, JSON lines, `MemorySink` for tests, `FileSink` that keeps its folder small |
| `src/files/ProjectFiles.h` | Projects on disk, with JUCE's JSON: `save` and `open` a project folder (`project.json`, `journal.jsonl`, `audio/`), and the `Journal` that writes every change as it happens |
| `src/files/AudioFiles.h` | The audio folder's 32-bit float WAV files: read, write whole, or write as a recording arrives |

## Regions

- **An audio region** on an audio track plays `frames` frames of a recording from `offset`, counted at the recording's own
  sample rate. It starts at a position in ticks, but lasts a length of time: its end in ticks moves with the tempo
  (`Project::endOf`). Gain, fades in frames, and playing backwards are its properties.
- **A region of notes** on an instrument track lasts `length` ticks; its notes are timed from its start, in order, each
  inside it.
- **Operations:** `add-region` (with a whole region; it also undoes `remove-region`), `remove-region`, `replace-region` (a
  trim, new notes), `move-region` (along the time line, or to a track of the same kind), `split-region` (the part after the
  cut becomes a new region; a reversed region's parts keep what each plays), `add-recording` and `remove-recording`
  (refused while a region plays it; the file stays on disk).

## Grids and settings

- **The catalog** (`src/core/Catalog.h`) is the one description of every instrument and block: the model checks edits
  against it, agents read it as their schema, and a test holds the engine's implementations to it. A new instrument or
  effect is an entry there and its sound in `src/engine`.
- **A grid** (`GridLayout`) is blocks (`GridBlock`: a project id, a kind from the catalog, the settings set) and cables
  (`GridCable`, from a `GridEnd` to another). Block 0 stands for the grid itself: as a cable's start, one of its input points
  (`Project::gridPoints`: an instrument's outputs, or one stereo point on an audio track, a bus or the master); as its end,
  the grid's one output. **A grid with no cables plays straight through**; once it has one, only cables carry sound.
- **Operations:** `add-block` (on the grid of a track, a bus or the master; it also undoes `remove-block`), `remove-block`
  (takes its cables too; undo puts both back), `connect` and `disconnect`. A cable must join ports that exist, carry the
  same signal (audio or modulation), not be there already, and not make sound come back round (`would-loop`).
- **Settings** are set one by one with `set`: `"<setting>"` on `block:N`, `"instrument.<setting>"` on a track. Each is
  checked against the catalog's range and refused outside it. Only settings that were set are saved; the rest are at their
  standard, and so is one read from a file outside its range (`valueOf`). A track keeps its instrument's settings when the instrument changes, and uses them again if it comes back.
- **Outputs cannot vanish under a cable**: a change of instrument, or of a setting that shapes the outputs (the kit's
  `outputs`), is refused with `in-use` while a cable takes sound from an output that would go.
- **An unknown instrument id is allowed** and plays nothing, as before, so a project made by a later version still opens.

## Clips and scenes

Built 2026-12-17, the model and the engine's side of the live view; the live view itself comes with the interface.

- **A scene** is a row of the live view: an id and a name, in `Project::scenes` in row order.
- **A clip** sits in a track's slot in one scene: `Track::clips`, at most one in each scene, kept in the order of their ids
  so undo puts one back exactly where it was. Its `content` is a `Region` that starts at 0 and has no id of its own, held to
  a region's rules: notes on an instrument track, which loop every `length` ticks; a stretch of a recording on an audio
  track, which loops by its length in time.
- **The launch quantize**, `Project::launchQuantize`, in ticks: a launch waits for the next multiple of it on the song's
  time line. One bar of 4/4 (3840) by default, 0 for at once. Counted from tick 0, not by the meter.
- **Operations:** `add-scene` (an empty name gives "Scene N"; it also undoes `remove-scene`), `remove-scene` (its clips go
  with it, and undo brings back every one), `move-scene`, `put-clip` (into its scene's slot, in place of what is there; its
  own id changes the clip in that slot, as `replace-region` does a region), `remove-clip`. `set` on a clip changes `name`,
  `gain`, `fade-in`, `fade-out` and `reversed`, as on a region; on a scene, `name`; on the project, `launch-quantize`. A
  step's `Outcome::created` names the scene or clip it made.
- **Moving material** is one step either way, made by the helpers in `Clips.h` rather than by operations of its own, so the
  journal and agents see plain `add-region` and `put-clip`: `clipToSong` (copies one after another from a position, 1 to
  1000 times) and `regionToClip` (into a scene's slot on the region's own track).
- A recording a clip plays cannot leave the pool. A track brought back by undo drops clips whose scene has gone since.

Saving lives in `src/files`, not in the core as the proposal had it: the core uses no JUCE and has no JSON reader of its own.

## Rules for changing it

- **A project changes only through operations, applied by a `History`.** Nothing else writes to a `Project`, except reading
  one from a file. That is what makes every change undoable, logged, journalled and visible to agents.
- **Refuse, never clamp.** A value out of range is refused with a reason, and nothing changes.
- **A new operation** goes at the end of the `Operation` variant and of `operationNames`, with a name that never changes:
  journals and agents use it. Its `Applier` case checks everything before changing anything, and returns what was done and
  how to undo it. Add it to the JSON writer and reader in `src/files/ProjectJson.cpp`, and to the round-trip test.
- **A new property** goes into `propertyRules()`, `property()` and `setProperty()`, with a test.
- **Error codes are stable words**, which programs and agents test for:
  - from `applyTo`: `not-found`, `exists`, `bad-value`, `out-of-range`, `unknown-property`, `would-loop`, `not-allowed`, `in-use`;
  - from `History`: `changed-since`, `turn-open`, `no-turn`, `nothing-to-undo`, `nothing-to-redo`, `nothing-to-take-back`,
    `empty`;
  - from `src/files`: `bad-file`, `newer`, `not-found`, `could-not-write`, `bad-journal`, `bad-audio`.
- **What is saved**: `project.json` says `"format": "cygnusx2-project"` and `"version": 1`. Ids and scales are saved as text.
  A change to what is saved raises the version, and the reader keeps reading every older one. A field added with a default
  that means "as before", such as a track's `instrument`, `regions`, `armed` or `clips`, a grid or `instrumentSettings`
  (missing means empty), or the project's `recordings`, `scenes` or `launchQuantize`, needs no new version: the reader
  takes it as optional. An audio region whose recording is missing from the pool is dropped on reading, rather than the
  project failing to open; so is a clip whose scene or recording is missing. Two clips of one track in one scene are
  refused.
- **The core uses no JUCE.** It does not link it, so an include fails. `src/files` may.
- **Never call `History` or the log from the audio thread.**
- **Not `apply`:** the free function is `applyTo`. An `Operation` is a `std::variant`, so a call to `apply` also finds
  `std::apply`, and can pick it.

## What it logs

| Area | Event | When | Fields |
|---|---|---|---|
| `edit` | `applied` | a change; at debug when it joins a gesture's step | author, label, operations, revision |
| `edit` | `refused` | a change refused | author, label, code, message |
| `edit` | `undone`, `redone` | | author, label, revision |
| `edit` | `taken_back` | an author's step or turn taken back | whose, asking, label, operations, kept, revision |
| `edit` | `turn_began`, `turn_ended` | | author, label, turn |
| `files` | `saved`, `opened`, `save_failed`, `open_failed`, `journal_stopped`, `journal_failed` | | folder, and counts or the reason |

## Not yet

- Instruments and effects beyond the test ones.
- Settings that move with the song (automation), and modulation from outside the grid.
- To Clip into the first free slot, and To Song at the loop region or the end: the live view's interface chooses the scene
  and the position, and the helpers take them.
- The app uses none of this yet: it installs no log sink, and opens no project. That comes with step 2.
- `takeBack` keeps properties others set since, but refuses when a later change of structure stands in its way.
- The journal writes one line a change, so a turned knob writes many. Buffering waits until telemetry shows it matters.
