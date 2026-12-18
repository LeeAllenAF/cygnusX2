---
name: interface
description: The interface as designed and approved on 2026-12-17 - the frame, the views, the focus line and detail pane, the side panel, gestures and keys, how the bandmate shows, how it maps to the core, and how it is seen working. Read before building any part of the window, with interface-look.md and interface-screens.md.
context: development
status: decided
updated: 2026-12-17
---

# The interface

**Status: designed, and approved by the person on 2026-12-17; not built** (the window today is a stand-in). It answers the brief in
[the core proposal](core.md#the-interface). The drawings are on a canvas in Claude, private to the person:
<https://claude.ai/artifact/4wTSsuA5MxGGYmb9U8RK5g>. Its pages: *Wireframes* (the frame and the views, grey), *Visual
identity* (the three looks weighed), and the full-size screens in the chosen look. Four documents are the written spec:
this one (the shape and the behaviour), [the look](interface-look.md) (colours, type, parts),
[the screens](interface-screens.md) (every screen and its states) and [building it](interface-build.md) (how it maps to
the core, what it needs from the backend, how it is seen working, the order of work). Where a drawing and these
disagree, these win. They stay in `proposals/` until `src/ui` exists.

## Decided by the person, 2026-12-17

1. **Our own title bar.** The transport, a drag area and the window buttons share one row of 40 px.
2. **Scenes at the left** of the live view, so the side panel never pushes them away.
3. **The bandmate is a calm blue** that says nothing of danger, always with an A beside it.
4. **The computer keys** play notes through a toggle in the title bar ("Keys → Bass").
5. **No status line.** Its words go into the focus line.
6. **The Instrument look** ([the look](interface-look.md)), of three weighed.
7. **Back to song**, and a clip that has taken the song's place, are orange: attention.
8. Everything else in these documents: "I fully approve of your direction and trust you."

## Chosen while designing

The person left these to the designer; each can be overturned.

- **The project name's key drags the window too** (a click opens the menu), since the drag area is about 25 px at 1280.
- **Three transport keys moved** to fit the title bar: back to the start is Home, or Stop while stopped; Tap is in the tempo's
  menu; the count-in is in the click's menu, and the click is an icon.
- **The device and its load show only when they need a look**: a device lost, or load over 80%, in the focus line.
- **Settings are a window of their own** that stays open while playing.
- **Notes and values take the colour of who set them**: cyan for a hand, blue for the bandmate.
- **While Keys is on, letters play notes**, so shortcuts that are letters need Ctrl.
- **Instrument pages and grid blocks are drawn from the catalog**, not designed one by one
  ([how](interface-build.md#how-it-maps-to-the-core)).

## The frame

| Part | Size | Holds |
|---|---|---|
| Title bar | 40 | menu and project name, Live · Song · Mix, play, stop, record, loop, position, tempo, meter and key, click, Back to song, a drag area, Keys, undo, redo, the bandmate's chip, the side panel's key, the window's keys |
| View area | 604, or 384 with the pane open | Live, Song or Mix; track heads appear only here |
| Focus line | 28 | what is focused, the pane's tabs, one line of message, keys for the focus |
| Detail pane | 220 by default, dragged from 120 to 400; folds to the focus line | the focus's editor |
| Side panel | 300; 320 with the Bandmate tab; folds | Sounds, Samples, Docs, Bandmate |

The window sits above Windows' taskbar (48), so a maximized window at 1280×720 has 632 px between title bar and taskbar.
The frame takes 68 of them; Junk Synth's took 154. A 1920×1080 laptop at Windows' 150% gives the app the same 1280×720.

## The views

- **Live:** tracks are columns, scenes rows, the scene keys at the left. A head says whether the track follows the Song or
  a Clip took it over (orange CLIP); ↩ Song in a column's foot gives it back, Back to song gives all back.
- **Song:** row heads at the left; above the lanes, the loop strip (punch shares it while recording), the ruler, and one
  lane for tempo, meter and key changes. A click in the ruler moves the playhead, Shift-click sets the start marker; a drag
  in the loop strip sets the loop, a click switches it, a double-click clears it. One gesture never sets two things.
- **Mix:** strips of tracks, then busses, then the master. A group has no fader (it carries no sound): its bracket mutes and
  solos its members and folds to a narrow column. With the pane open, strips drop routing, sends and pan.
- **Performance (F11):** the live view alone, full screen, pads about 60 px high, the transport, stop and mute keys, Back
  to song and the bandmate's line. Esc leaves.

## The focus line and the detail pane

One focus at a time; a cyan ring or inset frame shows it, the focus line names it ("3 Bass › Clip “Walk A”"), and the pane
shows it. Esc clears the focus.

| Focus | Pane | Tabs |
|---|---|---|
| a clip or region of notes | the note editor | Clip, Instrument, Grid |
| a region or clip of audio | the audio editor | Region, Grid |
| a track | its instrument's page | Instrument, Grid |
| a bus or the master | its grid | Grid |
| a track while it records | the recording panel | Recording |

The focus line's message says what just happened, in one line: a hint (quiet), the result of the last action (text), a
refusal (REFUSED in orange, with the reason the core gave, and nothing changed), the bandmate's line (blue), or the
device (orange). It replaces Junk Synth's ticker and a status line.

## The side panel

Sounds (instruments and effects to drag in), Samples (the project's audio and the samples folder, previewed at the song's
tempo), Docs (the pages in `docs/`, the same ones the bandmate reads), Bandmate (its state, what was said, its asks, and the
activity list of turns). The title bar's panel key folds it.

## Gestures and keys

Click selects, double-click opens or renames, a drag moves, Shift adds to a selection, right-click opens a menu whose items
are also somewhere in sight, Esc clears. Every value can be typed after a double-click. The shortcuts are on the
*Keyboard* screen ([the screens](interface-screens.md)): Space, Home, R, L, C; F1 to F3 for the views, F11 performance; P
the pane, B the side panel, K the computer keys; hold T to talk to the bandmate.

## The bandmate in the window

Its chip in the title bar shows its state; hold T or the chip's Talk to speak. What it sets is blue with an A until a hand
moves it; a turn in progress shows what it is writing with a dashed blue edge, and Stop keeps what is done while Undo turn
takes the whole turn back. It asks before touching what the person armed or chose, in a blue card. The activity list holds
every turn, the person's steps between them, and an undo for each. Turns and their undo rest on `History`; asks, Stop
and Talk are new work for the backend ([what it needs](interface-build.md#what-it-still-needs-from-the-backend)).

## Open

Nothing blocks building the frame and the views. For the person, when it comes to it:

- Whether the drag area is enough, or the project name's key should stop dragging (chosen: it drags).
- The modules' panes are written in [the screens](interface-screens.md#the-modules-panes-written-not-drawn) but not
  drawn; draw them once their sounds are confirmed by ear.

Not designed yet, on purpose: macros, choosing between takes, a light theme, macOS's menu bar, and the export dialog.
Automation lanes are written, not drawn.
