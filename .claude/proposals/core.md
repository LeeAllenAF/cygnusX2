---
name: core
description: A proposal for CygnusX2's application core - the model, time, tracks, groups, busses, the grid, audio, the song and clips, the rig, the interface - drawn from the person's goals and what Junk Synth taught. For the person to confirm or change before any of it is built.
context: development
status: partly-decided
updated: 2026-12-17
---

# The application core: a proposal

**Status: partly decided; steps 1 to 4 built.** Written 2026-12-17 from the person's goals for the rebuild, and from three
surveys of Junk Synth (its model, its interface, its agent port). The person answered its questions the same day; see
[decided](#decided-2026-12-17). Steps 1, 2 and 3 of the order of work were built the same day, then grids in the project
with a catalog of instruments and blocks, clips and scenes, and step 4, the agent port: see
[the core model](../rules/core-model.md), [the engine](../rules/engine.md) and [the agent port](../rules/agent-port.md),
which also say where they differ from this. Choices made while building, which the person has not yet confirmed, are
[below](#chosen-while-building-2026-12-17). Next come the interface shell (step 5) and the modules (step 6). The agent port
has its own proposal: [agent-port.md](agent-port.md).

## What the core is

The core is the glue: it owns the project, time, the tracks and busses, the grid, recording and playback, and the one way
anything changes. Instruments and effects are **modules** that plug into it; they come after the core works. Nothing in the
core knows a particular device: MIDI devices are generic until a rig describes them.

## What Junk Synth taught (from the surveys)

| Junk Synth | Evidence | The rebuild |
|---|---|---|
| 4/4 is a constant, used in about 50 places; no meter or tempo map | `dsp/song.h` `kBeatsPerBar`, `Launcher.cpp` `kBar = 4.0` | a meter map, a tempo map and a key map from day one |
| The playhead and the start flag are one variable; the loop can never be cleared | `Transport.h` `startFrom_`; `SongRuler.cpp:111-119` | playhead, start marker and loop region are separate, each with standard gestures |
| Groups are busses: one table, one output a strip | `Mixer.h` `Bus { effect, group }` | groups organise only; busses route audio, and have their own grid |
| Busses and the master are whole synths that play no notes | ARCHITECTURE "The machine" | a bus is a bus |
| The grid is effects only, a closed set of 16 kinds, and only on a track's chain | `dsp/effect_grid.h`; ARCHITECTURE "Effects" | the grid stays for effects, but open, on every track, bus and the master; instruments feed it through typed outputs |
| Undo covers the song only; five separate undo systems | `Arranger.h`, `ClipWork`, `Turns` | every change is an operation; one undo for all of it |
| Tracks addressed by position, renumbered when one goes | AGENT.md | stable ids for everything |
| MPK49, TimeLine and Launchpad written into the code | `Controllers.cpp:20-35`, `Controls.h` `kPedal` | a rig, described as data, with device pages behind it |
| Kept: one name for every control, layers of movement over a hand's value, decisions only at block start, bit-exact results on any thread count, saved settings that never change id | WORKSTATION.md, `Controls.h`, `BlockPlan` | carried over |

## The model

| Part | What it is |
|---|---|
| **Project** | One piece of music, saved as a folder: the model as a versioned JSON file, an `audio/` pool of the recordings it uses, and a journal of the operations since the last save, so a crash loses nothing |
| **Track** | The unit of everything. An **instrument track** plays notes on its instrument, whose typed outputs feed the track's grid; an **audio track** records and plays audio into its grid. Each has an id, a name, a colour, an input, an instrument or a recording, a grid, an output and sends |
| **Instrument** | Turns notes into sound. It says what outputs it has: a synth one stereo pair, a drum kit as many as it is set to (a pair per pad, or per group of pads). Not built on the grid |
| **Group** | A folder of tracks and other groups, for organising only: fold, colour, select, and mute or solo its members at once. It carries no audio |
| **Bus** | An audio path. Tracks and busses send or output to it; it has its own grid with a stereo input and output, and an output to another bus or the master. Made from the mixer or the track list. Busses form a graph with no loops |
| **Master** | The last bus, with its own grid, stereo in and out |
| **Grid** | Effects joined by cables: the flexible way to route, chain and modulate them. On every track, bus and the master. Later, outside modulation sources join it |
| **Clip** | A loop or phrase in a track's slot in the live view: notes or audio |
| **Region** | A piece of a track's song lane: notes or audio. Separate from clips |
| **Scene** | A row of clips, launched together |
| **Rig** | The equipment on this computer: devices, connections, clock, roles. Saved with the computer, not the project; a project names devices by role, so it travels between rigs |

### Song and clips, separate but one click apart

Every track has slots in the live view and a lane in the song. The song plays the regions; launching a clip takes that track
over until "back to the song". Moving between them is one action either way:

- **To Song** (a clip's menu, a pad's menu): put the clip into the song at the playhead, the loop region or the end, as a region.
- **To Clip** (a region's or a range's menu): put it into the first free slot.
- **Record the performance**: launching clips and scenes while recording writes them into the song as regions.

### Audio is first class

- **Record** onto audio tracks from any interface input, mono or stereo, with monitoring, count-in, punch in and out, and loop
  recording into takes. The audio thread never touches a file: recordings stream through a ring buffer to a disk thread.
- **Edit** regions: move, split, trim, fade, gain, reverse; later stretch to tempo and comp takes.
- **Bounce**: render an instrument clip, region or range to audio on an audio track, faster than real time, with or without its
  effects.

## Time

- **Positions** are stored in ticks of a quarter note (960 a quarter); bars and beats are computed through the maps.
- **Meter map**: any time signature (n/d), changing at the start of a bar.
- **Tempo map**: tempo changes; ramps later.
- **Key map**: a root and scale, changing where the song changes key. Editors, quantising to the scale, chords and agents use it.
  Junk Synth's 18 scales carry over.
- **The transport** keeps four things apart:

| Thing | Set by | Cleared by |
|---|---|---|
| **Playhead** | a click in the ruler; while playing, it jumps there | never; it is always somewhere |
| **Start marker** (where play starts again on Stop, if "return on stop" is on) | Shift-click in the ruler, or a menu | turning "return on stop" off |
| **Loop region** | a drag in the loop strip above the ruler; a selection's menu | a double-click on it, Delete with it selected, or its menu. A click on it switches looping on and off |
| **Punch region** | the same, in record mode | the same |

Standard behaviour everywhere: Esc clears the selection, a click on empty space deselects, a drag selects a range, and one
gesture never sets two things.

## One way anything changes

Every change, from a hand, a controller, an agent or the song, is an **operation**: typed, with its target's id, its arguments
and its author. One dispatcher applies operations on the message thread and turns them into atomic swaps for the audio thread.

- **Undo** is one stack of inverse operations, with the author kept, so "undo the agent's last turn" and "undo mine" both work.
- A knob drag merges into one operation; an agent's **turn** is a group of operations, shown in an activity list.
- The agent port, the window, controller links and tests all use the same operations; see [agent-port.md](agent-port.md).

## The grid

The grid is for effects: a more flexible way to route, chain and modulate them than a fixed chain. Instruments are not built
on it; they feed it (decided 2026-12-17).

- **Blocks** are effects, with typed ports: audio, mono or stereo, and modulation. Each has named settings in their own
  units, one name each as today, and a realtime process that never allocates or locks.
- **Inputs:** a track's grid has a point for each output of its instrument, so a drum kit set to eight outputs gives eight
  points to chain and route from. An audio track's grid has its recording's channels. A bus's grid and the master's have a
  stereo input.
- **Outputs:** the grid's stereo output is the strip's. Sends can leave from any point.
- **Modulation:** LFOs and envelope followers are blocks whose outputs move other blocks' settings. Later, outside sources
  join them: a controller, a device of the rig, an agent.
- **Keys:** a grid can take another strip's signal as a sidechain input.
- A grid is checked for loops, compiled off the audio thread into a plan, and swapped in whole.

## The interface

**Designed and approved on 2026-12-17:** [the interface](interface.md). The brief it answers:

To be designed from scratch, around the workflow, with these principles:

1. **Content first.** One compact transport bar; the rest of the screen is the music.
2. **Track heads only where tracks are listed:** the song's lanes, the live view's column tops, the mixer's strips. Never
   repeated on every page.
3. **One focus.** What is selected (a track, clip, region or module) decides what the detail pane below shows: the clip editor,
   the grid, the instrument. The pane folds away.
4. **Three main views:** Live (clips and scenes), Song (the arrangement) and Mix (strips and busses). A browser for sounds,
   samples, the docs and the agent opens at the side.
5. **Small screens first:** usable at 1280×720 and 1366×768, with an interface scale from 80% to 150%, panes that fold, and
   everything reachable from the keyboard. A performance mode shows the live view alone, with large pads.
6. **Agents visible:** an activity list of turns with per-turn undo, a colour for values an agent set, and the bandmate docked,
   never in the way of playing.
7. **One grammar of gestures:** click selects, double-click opens, right-click offers more, and nothing important is only behind
   a right-click. Kept from Junk Synth: the colour grammar (a hand's value, movement, links, recording, playing), editing a
   clip in place, and pictures tested headless.

## Proposed folders

| Folder | What | Uses |
|---|---|---|
| `src/core` | the model, ids, time maps, operations, undo, saving | the standard library |
| `src/graph` | the grid: blocks, cables, modulation, compiling plans | core |
| `src/engine` | transport, scheduling, playing, recording, bouncing | core, graph, JUCE's audio formats |
| `src/io` | audio interface, MIDI ports, the rig | engine, JUCE |
| `src/agent` | the port | core, engine |
| `src/ui` | the window | everything below |
| `src/app` | the program | everything |
| `modules/` | instruments (with typed outputs) and effects (grid blocks), ported one by one | graph |

## The order of work

1. **Model and time:** ids, the project, tracks, groups, busses, the three maps, operations and undo, saving and loading. Tested
   without sound.
2. **Engine:** transport, the grid with a few test blocks, a test instrument with typed outputs, audio and MIDI from any
   device, with logs and metrics from the start.
3. **Audio:** recording, playing and editing regions; bouncing.
4. **The agent port**, on operations and events.
5. **The interface shell:** Live, Song and Mix, the detail pane, the transport.
6. **Modules:** instruments and effects from Junk Synth, one at a time.
7. **Rigs:** devices as data, the device pages behind them.

## Decided, 2026-12-17

The person's answers to this proposal's questions:

1. **Song and clips:** yes. A track has a song lane and clip slots, and a launched clip takes the track over until "back to
   the song".
2. **The grid is for effects**, and later outside modulation sources: a more flexible way to route, chain and modulate them.
   Instruments are not grids. They have typed outputs, and a track's grid gives each output a point; a drum kit decides how many
   outputs it has. A bus's and the master's grids have stereo inputs and outputs.
3. **No plugin hosting.** The grid does not host VST3 instruments or effects.
4. **A project is a folder** of JSON and audio. Junk Synth's sets and sounds need not load. The journal of operations was
   added as a proposal at the same time.
5. **The smallest screen is 1280×720.**
6. **The agent port:** MCP first, with plain HTTP and an event stream beside it, from one schema; no tokens or scopes in
   the first round. The alternatives weighed are in [agent-port.md](agent-port.md#other-ways-than-an-http-port).
7. **The interface** was designed and approved the same day: [the interface](interface.md) and its companions.
   Where they differ from "The interface" above, they win: one 40 px title bar holds the transport and the window's keys,
   the smallest screen is 1280×720, and a track's menu also opens from a key beside its name.

## Chosen while building, 2026-12-17

The person asked for the rest of the core's backend to be finished, with any open question decided and reported. These are
those decisions, for the person to confirm or change:

- **One catalog** (`src/core/Catalog.h`) describes every instrument and block: settings with units, ranges and standards,
  and ports. The model checks edits against it, `describe` gives it to agents, and tests hold the engine to it.
- **A grid with no cables plays straight through**, so a new track or an old project needs nothing; once a grid has a
  cable, only cables carry its sound.
- **Settings are set one by one**: `"<setting>"` on a block, `"instrument.<setting>"` on a track, refused outside their
  range. Only those set are saved.
- **A track keeps its instrument's settings** when its instrument changes, and uses them again if it comes back.
- **An output cannot vanish under a cable**: changing the instrument, or a kit's number of outputs, is refused (`in-use`)
  while a cable uses an output that would go.
- **An unknown instrument id is allowed** and plays nothing, so a project from a later version still opens.
- **Turning a knob rebuilds nothing** (settings are atomics), and changing a grid's cables rebuilds only that grid, so
  notes that sound go on.
- **Clips:** a clip's content starts at 0; the launch quantize counts ticks from 0 and ignores the meter; a clip keeps its
  own time through loops and jumps; stopping carries out waiting launches; a removed clip sends its track back to the
  song; a recording a clip plays cannot leave the pool.
- **Timing:** a position due exactly on a sample now lands on it (a millionth of a sample's allowance); before, it could
  land one early. This changes region notes at exact boundaries too.
- **The agent port:** it speaks MCP's current version (2026-07-28, no `initialize`) and the 2025 ones; `apply`'s tool
  schema names the operations and `describe` spells them out, which keeps the tool list near 9 KB; a silent copy runs a
  real-time clock with no devices, shows no window, and quits on `POST /quit`.
- **Left for later, on purpose:** automation lanes (settings that move with the song) wait for the talk about instruments
  and effects, as they shape both; rigs as data come after the modules (step 7); recording polish (latency compensation,
  count-in, punch, takes in a loop); sample-accurate timing for notes played live; the CI and a Linux build.
