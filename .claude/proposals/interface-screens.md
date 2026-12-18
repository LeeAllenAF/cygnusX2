---
name: interface-screens
description: Every screen of CygnusX2's interface as designed on 2026-12-17, by the canvas page and board it is drawn on - the four views, the editors, recording and linking, the side panel and the bandmate, settings and the rig, projects, dialogs, menus, the keyboard and the states for an empty project and a lost device. Read before building a screen.
context: development
status: decided
updated: 2026-12-17
---

# The screens

**Status: designed and approved on 2026-12-17; not built** ([building it](interface-build.md)). Part of
[the interface](interface.md), in
[the Instrument look](interface-look.md). Each screen is a 1280×720 board on the canvas
(<https://claude.ai/artifact/4wTSsuA5MxGGYmb9U8RK5g>), named here in *italics*. Every screen shares the title bar, and all
but performance mode and the start screen share the focus line and the frame. The demo project on every board is "Night
drive": eight tracks, two groups, two busses, nine scenes, the bandmate's turn 14.

## The views (page *Instrument, full size*)

- *Live*: 8 tracks by 9 scenes with the note editor open on clip "Walk A". Shows every slot state: empty (recessed),
  clip, playing (green, triangle, progress), waiting (dashed green, NEXT), recording (red), the bandmate's (blue, A), and the
  focus (cyan ring). Perc is muted (orange M, faded). Bass and Drums play clips over the song (orange CLIP, ↩ Song).
- *Song*: the loop strip, ruler and the tempo, meter and key lane; Bass dimmed under "Clip “Walk A” has this track";
  the drum kit's grid in the pane, with its four outputs as inputs, an LFO moving the delay's time, a send from the snare;
  a refusal in the focus line; the Sounds tab open.
- *Mix*: strips with grid keys, sends, pan, faders whose caps carry their setter's colour (the Drum bus blue, raised by the
  bandmate), meters; the Harmony group folded; the Bandmate tab open with its ask and the activity list.
- *Performance mode*: the chorus playing, the break waiting for bar 13, the bandmate's line with Undo turn.

## The editors, recording and linking (page *Editors, recording and links*)

- *Audio region editor*: the waveform in a well with trim grips at the edges, fade handles at the top corners and a gain
  line, each handle labelled with its value in cyan; a selection at 15% cyan. Fades are drawn to scale, so a short fade is
  only a sliver and its label carries it. The details column: length, gain, fades, the source, and the takes as keys.
- *Bass's instrument page*: section panels (oscillator, filter, envelope, output) of knobs and keys drawn from the
  catalog; the filter's curve and the envelope's shape in wells beside the knobs; a stretch the LFO moves in orange; a value
  the bandmate set in blue with the A; an OUTPUTS panel naming the instrument's typed outputs. Settings nobody set show no
  arc and a quiet value. The catalog's `test-synth` has only level, attack, release and octave; the board shows a fuller
  synth, so the sections and pictures can be judged.
- *The master's grid*: with the pane open, Mix strips keep the name, the grid key, the fader, meters and M S. The grid: a
  stereo input point, a key input from another strip's point (here the kick) feeding a compressor's key port by a quiet
  cable, the blocks, and the output with its loudness in a well.
- *Recording takes*: the loop and, beneath it in the same strip, the punch region in red; the armed track's lane opens
  into take lanes, the pass being recorded in red up to a red playhead, earlier takes dimmed. The playhead is red while
  recording. The pane: the input meter, monitor, count-in, punch in and out, and the takes.
- *Linking a MIDI control*: LEARN lit purple; every linkable control gets a faint purple edge; the one waiting has a purple
  ring and a card saying what was last heard, with a key to use it; linked controls carry a tag naming their control.

## The side panel and the bandmate (page *Side panel and the bandmate*)

- *Samples tab*: look in the project's audio or the samples folder; rows with a waveform, length, tempo and key; Tempo sync
  lit; a sample being dragged shows a dashed cyan ghost where it would land, and + Track takes it as a new audio track.
- *Docs tab*: the pages in `docs/`, read in the panel, facts carrying their labels ([rig], [manual]); "tried on a real unit"
  is green; a key in blue asks the bandmate about the page. Live narrows to the columns that fit, with a key for the rest.
- *The bandmate at work*: what it is writing has a dashed blue edge and a progress bar; the focus line counts its changes
  with Stop and Undo turn; its ask to record on a track the person armed is a blue card with Allow once, Always in this
  project, Not now. The view is 960 wide beside the 320 panel.

## Settings and the rig (page *Settings and the rig*)

The settings window is 1040×600 over the dimmed app, with sections at the left: Audio & MIDI, Controllers & links, Rig,
Devices, Interface, Agent port, Files & logs, About. It stays open while playing.

- *Audio and MIDI*: device, sample rate and buffer as keys, the latency in wells, outputs and inputs by pair, the load, a
  striped test tone. MIDI inputs start off, with the reason in sight; clock out to the keyboard and the pedal; "Nothing that
  stores settings in your gear is sent unless you ask."
- *Controllers and links*: one table of links (control in purple, what it does, range, how it takes over, a striped
  remove). Pads and buttons say "on press" instead of a range.
- *The rig*: the gear drawn as wired (USB, sound, MIDI dashed, clock dotted), the loop's level limit on its line; the
  chosen device's details: role, port, channel, level, clock, whether it reads back.
- *A device's page*: the TimeLine's knobs, types and presets in our look, the last message sent, LOAD, BYPASS, TAP, and a
  striped STORE that asks first.
- *Interface, port and about*: scale 80% to 150%, the computer keys, animation; the agent port's state with OFF/ON and Copy
  address, and its recent requests; where projects and logs live; the version and the licence.

## Projects, dialogs, menus and states (page *Projects, dialogs and states*)

- *The start screen*: when no project is open. A banner when the journal kept changes a project closed without saving;
  the projects in `Music\CygnusX2\Projects`; New project; and what is ready (audio, MIDI, the bandmate, the rig).
- *A new, empty project*: three ways in (add a track, drop a sound, ask the bandmate) and, in the focus line, an orange
  note when no audio output is chosen yet.
- *Removing a track*: says what goes with it and that undo brings it back; Cancel is the default, Remove is striped.
- *The menus*: the app menu, and a track's menu opened from a small ▾ key beside the track's name (shown on the focused
  head and under the mouse), so it is never only behind a right-click. Its colour row holds the twelve track colours.
- *Keyboard shortcuts*: opened with ?, in groups; keys drawn as caps.
- *Audio device lost*: play stops and nothing is lost; meters go dark and measurements read "—"; the focus line says so in
  orange with Retry and Choose another. Load over 80% uses the same place, with a Buffer… key.

## The modules' panes (written, not drawn)

The instruments and effects of version 1 (`.claude/proposals/modules.md` on the branch `v1`) get their panes from the
catalog as [building it](interface-build.md#panes-drawn-from-the-catalog) says. What each adds:

- **Synth:** groups as panels (oscillators, filter, envelopes, routes); the filter's curve and the amp envelope's shape as
  pictures; routes are repeated settings, drawn as rows (source, destination, amount) with a + key for the next.
- **Sampler and slicer:** the sample's waveform across the pane with its start, loop points and end in cyan; a slicer's
  slices as cyan lines from its table, each with gain and pan below; CHOP TO NOTES makes a clip of notes in one step.
- **Kit:** the 16 pads as a 4×4 grid of keys at the left (green when one sounds, the chosen one cyan), the chosen pad's
  drum or sample, envelope, filter, choke group and output beside it.
- **Delay and reverb:** time with sync keys, feedback, the filters in the feedback, ping-pong; the taps as a picture; a
  THROW key that opens `input` for as long as it is held; trails when switched off.
- **Movement:** an LFO's or step sequencer's shape as its picture, a dot riding it in orange; the follower's level as a
  meter; filter, drive, chorus, phaser, tremolo, auto-pan and width as panels with their curves where they have one.
- **Dynamics:** the transient shaper's waveform with its gain over it; the compressor's gain-reduction trace and meter;
  the EQ's spectrum under its curve, with a handle per band in cyan; the limiter's ceiling in dBTP; the ducker's key or
  beat; the clipper's and gate's thresholds as lines on the level.
- **Utility and tuner:** the tuner as a large readout and a needle-like bar centred on the note.
- **The note chain:** arpeggiator and scale as small panels before the instrument's, joined by an arrow.
- **Automation lanes:** a fold-out under a track's row in Song, 34 px, one lane per setting, its points and line in cyan as
  a hand drew them (blue if the bandmate did); in a clip, below the note editor's velocity. While a lane plays, the setting
  it moves is orange in its pane.
