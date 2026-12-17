---
name: agent-port
description: A review of Junk Synth's agent port and a proposal for CygnusX2's - what to keep, what went wrong, and the options for the rebuild. For the person to discuss before the port is built.
context: development
status: partly-decided
updated: 2026-12-17
---

# The agent port: review and proposal

**Status: partly decided (see [decided](#decided-2026-12-17)); built 2026-12-17 as [the agent port](../rules/agent-port.md).** From a review of Junk Synth's `docs/AGENT.md`, `src/agent/`, the bandmate and
`scripts/synth.py`, on 2026-12-17. Paths are Junk Synth's. Read with [core.md](core.md): the port rests on its operations.

## What it was

- **HTTP on 127.0.0.1**: 5865 for the app, 5866 for a silent copy with no devices. A hand-written server answered one request at
  a time and closed each connection (`HttpServer.h:32-35`).
- **MCP** at `POST /mcp`, five general tools (help, look, change, listen, see_window) routed back through HTTP
  (`McpPort.cpp:50-63`).
- **The shape:** the path names a subject, the body's keys name what to do, and `?track=|bus=|master=` names the target. There
  were 46 paths and over 100 operations.
- **Threads:** edits waited for the message thread; listening read lock-free taps; `/play` reached the audio thread through a
  queue.
- **State:** read by GET, and changes found by polling `/changes?since=N`, a comparison of hashes made at each poll.
- **Sound:** every sample numbered. `/play` returned where it started, for `/analysis`, `/scope.png` and `/audio.wav`; `/render`
  ran faster than real time on the silent copy.
- **Security:** loopback only. An `Origin`, or a Host other than localhost, was refused. There was no token.

## Keep

One name a control (`track3.cutoff`) shared with lanes, gestures and links; values in their own units ("800 Hz");
all-or-nothing requests that suggest the nearest name; listening to exactly what was played, with pictures; turns that keep
the player's later changes; the silent copy; tests that run the port in-process; MCP that never lags HTTP.

## What went wrong

| Problem | Evidence |
|---|---|
| **Two words for one thing**, different names for reading and writing | `/parameters` and `/controls`; GET `levelDb`, POST `level` (`MixerPort.cpp:124,300`); "sequence" and "clip" for one page |
| **A contract in prose**, 16 KB of help text, so clients and documents drifted | `AgentPort.cpp:24-337`; the bandmate's sheet and AGENT.md disagree on a track's rows |
| **Positions, not ids**: tracks and scenes renumbered when one went; no target meant "the track on screen" | AGENT.md; `MachinePort.cpp:132`; the bandmate compares name lists to notice |
| **Five undo systems**; `/song` undo also took back the player's change; requests could half-apply | AGENT.md:416; `SourcePort.cpp:199`; `LivePort.cpp:334` |
| **Polling**: the bandmate every 150 ms; each poll serialised every effects grid on the message thread; a change undone between polls was never seen | `bandmate.ts:163`; `ChangesPort.cpp:46-51` |
| **No musical time**: `/play` timed in seconds after arrival, after waiting for the message thread; one slow request (a listen, Splice) held up everyone | `MachinePort.cpp:190`; `AgentPort.cpp:1451`; `SplicePort.cpp:183` |
| **Errors as prose**; unknown keys ignored; values clamped silently; no version | `AgentPort.cpp:920`; clients test features by trying |
| **No permissions**: any local process could play to the speakers, spend Splice credits, read files and delete sets | `/references`; permission regexes lived in the bandmate (`workbench.ts:15-73`) |
| **Tied to the window and to devices**: recording followed the window's track; TimeLine and Launchpad in the core surface | `LivePort.cpp:347` |

No audio-thread violation was found in the port itself. The risk was a busy message thread: samples were loaded there.

## Other ways than an HTTP port

The person asked on 2026-12-17 why the app needs an HTTP port at all, and whether another approach does the same or better.

**Why there is a port.** The app and the agent are two programs. The app holds the sound engine, which runs in real time; the
agent (Claude Code, the bandmate) runs elsewhere and can act only through its tools: shell commands, MCP tools, files and
pictures. Two programs share no memory, so something must carry requests and answers between them. HTTP on 127.0.0.1 is the
plainest such channel: it never leaves the computer, and every tool can use it (curl, Python, MCP, tests). That is why it
worked. Junk Synth's problems were in how the port was *shaped*, not in HTTP.

| Way | How an agent reaches it | Good | Costs |
|---|---|---|---|
| **HTTP API on localhost** (Junk Synth) | curl, any script, an MCP wrapper | universal; easy to try by hand and to test | question and answer only, so changes need a stream beside it; any program on the computer can reach it unless guarded |
| **MCP server inside the app** | the agent's own tools, typed, with no curl | typed tools with schemas; pictures in answers; resources the agent can subscribe to for changes | needs an MCP client; scripts need one too. Over "Streamable HTTP" it is still HTTP underneath |
| **Named pipe, with a small bridge** (an MCP server over stdio, or a CLI) | the agent starts the bridge; the bridge reaches the app through a pipe only this Windows account can open | no network port at all; the operating system checks who may connect | one more small program; harder to try by hand |
| **A command-line tool** (`cygnus play A2`) | the agent's shell | agents use CLIs fluently; `--help` explains itself; works in scripts | a front over one of the others |
| **WebSocket or OSC** | a client that keeps a connection open | events and timed notes as they happen; OSC is the music world's control standard | agents cannot speak them directly; OSC has no answers, so no questions |
| **The agent inside the app** | the app runs the agent loop itself, and its tools are direct calls | no port; fastest; permissions and activity shown in the window | the app holds API keys and depends on one provider; outside agents still need a way in |
| **Computer use** (screenshots and clicks) | the operating system | needs nothing from the app | slow, imprecise and costly; sees pixels, not meaning |

### What matters more than the channel

1. **What the agent says**: typed operations, reads and a stream of events, from one schema (see the proposal above). The
   channel only carries them.
2. **How it hears**: the exact audio of any moment, numbered by sample; measurements (loudness, peaks, spectrum, onsets,
   tempo, pitch and chords, stereo width, the low end, one track masking another); pictures (spectrograms, scopes); before and
   after an operation. Optionally, the audio sent to a model that listens and describes it in words, such as one in Foundry.
3. **How it sees**: the app draws any view to a picture itself, without a screenshot, and describes what is on screen as data:
   the view, what is selected, what is visible, what an agent changed.
4. **How it keeps up live**: a stream of everything that happens (the person's operations, the transport, meters, notes
   played) so it follows the music without polling, and a channel timed in bars and beats to play along.

### Recommended

One agent interface inside the app, made of operations, reads, events and the senses above, offered three ways:

- **MCP first, for agents**, served by the app on localhost: typed tools generated from the schema, resources with change
  notifications, and pictures in answers.
- **Plain HTTP and an event stream beside it**, from the same schema, for scripts, tests and curl.
- **In-process for the bandmate**, if it moves inside the app: the same operations, with no port in between.

A named pipe can replace the network port later, if a pipe's security is wanted, without changing anything above it. Agents in
the cloud cannot reach a port on the laptop; that would need a tunnel, and is not part of this.

## Proposal

1. **Operations underneath.** The port sends the same typed operations as the window and the controllers
   ([core.md](core.md#one-way-anything-changes)). A batch is atomic; a turn is a group; undo is per author.
2. **Stable ids** for every track, bus, clip, region, scene, module and device. A position may be given as a shorthand
   (`@3`). A request without a target is refused, never sent to the track on screen.
3. **One schema, many outputs.** The operations and reads are described once. From that come the HTTP routes, `GET /` help,
   an OpenAPI file, typed MCP tools by subject, the documents and contract tests. Nothing drifts because nothing is written twice.
4. **Events, not polling.** A stream (Server-Sent Events, or a WebSocket) carries every operation applied, the transport,
   meters and the bandmate's asks, each with a revision number. Writes may carry `ifRevision` and are refused if the state
   moved on.
5. **A musical-time channel.** Notes and edits stamped in bars and beats, or "at the next bar", scheduled on the audio thread
   with lookahead, with a clock sent back. This is what playing live with an agent needs.
6. **A server with more than one connection**, and long work (listening, rendering, downloads) as jobs with ids, so nothing
   holds anyone up.
7. **Reads from a snapshot**, so a read never waits for the window.
8. **Structured errors**, with a code and the path to the bad field. Unknown keys are refused, and `dryRun` is offered.
9. **A capability manifest**: version, app or silent copy, features and limits.
10. **Sessions with scopes**: compose, perform, mix, studio, gear, files, spend. The person grants them in the window; the
    token lives in a file only their account can read. Turns and undo go per session.
11. **Keep:** HTTP and MCP both on loopback, the silent copy, listening with pictures, one name a control, values in units.

## Decided, 2026-12-17

- **MCP first.** The app serves one agent interface (operations, reads, events and the senses) as an MCP server on
  localhost, with plain HTTP and an event stream beside it, all generated from one schema. The bandmate may use it
  in-process. A named pipe may replace the network port later.
- **No tokens or scopes in the first round.** Loopback only, with the Origin and Host checks Junk Synth had.

## Still open

1. **Live timing:** is "at the next bar" with lookahead precise enough for playing with the bandmate, or should agents send
   MIDI-like events to a timed queue too?
2. **What first:** the port came before the interface, on 2026-12-17, as part of finishing the core's backend; agents can
   test the core as it grows. Still for the person to confirm.
