---
name: agent-port
description: The agent port as built - one interface for agents (operations, reads, events, listening) served as MCP and plain HTTP on 127.0.0.1 from one description, its threads, the silent copy, what it logs, and how to add an operation or a request. Read before changing anything in src/agent, or adding an operation.
context: development
paths:
  - "src/agent/**"
updated: 2026-12-17
---

# The agent port

Version 1, built on 2026-12-17 from [the port proposal](../proposals/agent-port.md#decided-2026-12-17). The app serves one
interface for agents on 127.0.0.1: MCP at `POST /mcp`, and the same actions as plain HTTP beside it, all made from one
description. 5865 for the app, 5866 for a silent copy. No tokens or scopes yet: loopback only.

## The parts

| File | What |
|---|---|
| `Schema.h/.cpp` | **The one description.** Each operation's fields, about and example (`operationSchemas()`, in the variant's order); JSON Schema from it; `check()`, which refuses unknown keys, missing fields and wrong types with a path such as `operations[2] (add-region).region.notes[0]`; `describeOperations()` |
| `Port.h/.cpp` | The actions (`makeActions()`), the `Host` the app gives, the snapshot reads see, `readOperation` and `authorOf` |
| `Mcp.h/.cpp` | JSON-RPC 2.0 for MCP: the tools are the port's actions |
| `Http.h/.cpp` | `Request`, `Response`, `readHead`, and the `Router`: the Origin and Host checks, routes, `GET /` help, the request log |
| `Server.h/.cpp` | HTTP/1.1 on `juce::StreamingSocket`: a thread a connection, up to 32, idle ones closed after 60 s |
| `Events.h/.cpp` | Server-sent events: followers' queues, and the last 256 changes for `?since=` |
| `Listen.h/.cpp` | Numbers from rendered sound: peak, RMS, loudness (BS.1770, gated), eight bands by FFT, where sound starts and ends |
| `Dispatch.h/.cpp` | Work carried to the message thread: JUCE's, and an inline one for tests |
| `Service.h/.cpp` | What the app makes: the port, router and server, and a 10 Hz timer for transport events |

The engine's `renderMix` (`src/engine/Render.h`) renders the whole mix for listening, beside `renderTrack`.

## Threads

- **Writes** (apply, undo, redo, take back, turns, transport, notes) run on the message thread through `Port::onMessageThread`,
  which waits 2 s. A call not started by then never runs, and the answer is `busy`: busy always means nothing changed.
- **Reads** never wait for the message thread. A History listener copies the project into a `Snapshot` after every change,
  with the recordings' samples (shared, never changed), behind a small mutex. The copy is whole, every change.
- **Listening** renders from the snapshot on the connection's own thread, at most two at once.
- **Events:** the History listener publishes each change; `Port::poll()`, on the message thread at 10 Hz, publishes the
  transport when it starts, stops, records or moves a beat. Publishing never waits on a follower; one more than 1024
  events behind is let go with an `event: lost`.
- The port must never reach the window or the audio thread. It uses core, engine, files and JUCE.

## MCP

Both eras of the protocol, per its specification of 2026-07-28:

- **Modern (2026-07-28):** no handshake; each request carries `io.modelcontextprotocol/protocolVersion` and
  `clientCapabilities` in `params._meta`, and the `MCP-Protocol-Version`, `Mcp-Method` and `Mcp-Name` headers must match the
  body (`-32020` if not, `-32022` for a version it does not speak). Results carry `resultType` and the server's info.
- **Legacy (2025-11-25, 2025-06-18, 2025-03-26):** `initialize` first; no session id is minted.
- `server/discover`, `ping`, `tools/list`, `tools/call`; notifications are answered 202. A refused action is a tool result
  with `isError` and the error object as text. `GET /mcp` is 405: events are at `GET /events`.
- Tools are typed: `apply`'s items are a `oneOf` of every operation's schema, written out in full. `tools/list` is 29 KB,
  22 KB of it `apply`'s schema, measured 2026-12-17; shared shapes in `$defs` could shorten it.

## Rules

- **Operations come from the core, through the files codec.** `readOperation` reads them with `files::operationFromJson`, and
  events and answers write them with `files::toJson`. A new region or recording may leave out its id; the port gives the
  reader a stand-in and the core the next free id.
- **A new operation** needs one entry in `operationSchemas()`, in the variant's place, with an example that applies to the
  project in `tests/agent_rig.h`. The tests fail until it has one. Help, describe and the tool schemas follow by themselves.
- **A new request** is an entry in `makeActions()` and a member of `Port` joined to it in the constructor. Give it a tool
  name, a path, or both, and a `Shape` for its arguments.
- **Names are stable.** Tool names, paths, fields and error codes are what agents use: add, never rename.
- **Refuse, never guess.** Unknown keys, wrong types and values out of range are refused with a code and a path; a request
  that changes nothing says `empty`.
- **Only this computer.** Any `Origin` header, or a `Host` other than `127.0.0.1` or `localhost` (any port), is 403.
- **Authors:** `"author": "bandmate"` becomes `agent:bandmate`; none is `agent:port`. An agent cannot write as the person.

## The silent copy

`CygnusX2.exe --silent [--project <folder>]` opens no audio device, MIDI port or window, and serves the port on 5866. A
`SilentClock` (`src/io`) runs the engine in real time and throws its sound away, so the transport moves. Without
`--project` it works in a fresh folder, `%TEMP%\CygnusX2\silent project` or a numbered one, removed when it quits cleanly. The
log's `app/started` names the folder. Its log goes to
`%TEMP%\CygnusX2\silent logs`, so its runs never push the app's own logs out.

It has no window to close: **stop it with `POST /quit`**, which only a silent copy answers (the app refuses it with
`not-allowed`); it quits cleanly and removes its fresh folder. If it no longer answers, `taskkill /F /PID <pid>`, then remove
its folder. A plain `taskkill` destroys JUCE's hidden message window, and the copy goes on reading but answers every change
`busy`.

## What it logs

| Area | Event | When | Fields |
|---|---|---|---|
| `port` | `started` | the port listens | port, mode, mcp |
| `port` | `port_taken` (warn) | another program has the port; the app carries on without one | port, message |
| `port` | `stopped` | the app quits | port |
| `port` | `refused` (warn) | an Origin, or a Host not this computer's | reason, value, path |
| `port` | `request` | every request: debug, or warn when refused | method, path, status, ms, what (tool or MCP method), author, code, message |
| `port` | `events_closed` (debug) | an event stream ends | events, seconds, reason |
| `port` | `too_many_connections` (warn) | a 33rd connection | connections |

Changes themselves are logged by the core (`edit/applied`, `edit/refused`), with the agent as author.

## Not yet

- Tokens and scopes; a named pipe in place of the network port.
- A musical-time channel: notes play when they arrive, timed by the message thread (their ends to about 10 ms); nothing is
  stamped in bars and beats.
- Long work as jobs; pictures (scopes, spectrograms) and audio in answers; MCP resources and `subscriptions/listen`.
- The loop's state is not read back: the engine does not report it.
- Chunked request bodies; `ifRevision` exists on apply only.
- The app's audio metrics through the port: `get_state` gives the engine's load alone.
