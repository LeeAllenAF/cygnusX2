---
name: lessons
description: Short notes from agents about what cost them time or surprised them, for later agents to fold into the documents and tools. Add to it before you finish a change; read it when reviewing the way CygnusX2 is made.
context: development
updated: 2026-12-17
---

# Lessons

Add an entry when something cost you time that a document or a tool could have saved, newest first. Say what happened and
what would have saved the time. Reviewers fold each entry into the right document or tool and then delete it, so this
stays short.

### 2026-12-17: A design canvas in Claude is private, and its editor rewrites its index

The interface was drawn on a Design canvas in Claude, which only the person can open, so agents building it need the
written spec in `.claude/proposals/interface*.md`, with every colour and size in words. The canvas's own editor
rewrites `project/canvas.json` (keys sorted, `"v"` first, note sizes as numbers), and a publish that changes any line it
rewrote is refused as undoing the person's edits: write the index in that same form, and read it again before each
publish. Helpers that build boards from shared templates must build only their own, by name. Fold this into the rule
document for `src/ui` when it is made, or drop it if the canvas is retired.

### 2026-12-17: `check_docs.py` checks that a link's file exists, not its #anchor

A link to `agent-port.md#what-matters-more-than-the-channel` passed the check, though no such heading exists; the
docs-reviewer agent found it. A check that each `#anchor` matches a heading of the linked file would have saved a review
round.

### 2026-12-17: A note due exactly on a sample landed one early

The transport sums its position block after block, so tick 3840 or 1920 arrives as 3839.9999999 or 3840.0000001, and a
note or an audio clip due exactly on a sample landed one sample early or late. The region tests did not catch it: the test
synth's first sample of a note is 0, so a check that the samples before the note are silent passes either way. Turning
ticks or seconds into samples now allows a `nudge` (`src/engine/Engine.cpp`). To test a sample exactly, check the one after
the note too, or use an audio click.

### 2026-12-17: A windowless JUCE app cannot be asked to quit

A plain `taskkill /PID` on the silent copy, which has no window, sent WM_CLOSE to JUCE's hidden message window, which
destroyed it. The copy went on serving reads, but every change waited for a message thread that no longer ran, and answered
`busy`. A silent copy now quits on `POST /quit`, which the app refuses; `taskkill /F` is for one that no longer answers.

### 2026-12-17: MCP changed era on 2026-07-28

The proposal and the brief assumed MCP's `initialize` handshake. The current specification (2026-07-28) has none: each request
carries its version and capabilities in `params._meta`, mirrored in headers that must match. Clients of 2025 still send
`initialize`, so the port serves both. Read the specification's current version before designing against a protocol.

### 2026-12-17: JUCE writes -17.3 as -17.300000000000001

`juce::JSON::toString` keeps 15 decimal places by default, which prints noise digits. Pass 0 to `withMaxDecimalPlaces` for
the shortest text that reads back the same (`src/agent/Json.cpp`). `project.json` is still written with the default.

### 2026-12-17: The codec cannot write a new region's id

`refFromText` refuses id 0, so an `add-region` or `add-recording` read from JSON must name a free id, and one written before
it is applied does not read back. The port gives the reader a stand-in id and resets it, so agents may leave it out
(`readOperation` in `src/agent/Port.cpp`). Idea: let the reader itself take a missing id as "new" for those two.

### 2026-12-17: Documents was a company OneDrive

JUCE's `userDocumentsDirectory` follows Windows' redirection; on the person's laptop Documents is their employer's OneDrive,
so the first test project, and a 30 MB bounce, synced there. Projects now go in Music. Before writing anything a person
makes, look at where the folder really is, and say where it went.

### 2026-12-17: A rule covering the README made every change to it touch the rule

`pull-requests.md` listed `README.md` in its `paths`, so every change to what players read also asked for a change to that
rule, with nothing true to change in it. Documents for people at the root now explain themselves, like `docs/`. When a
document's `paths` keep asking for edits that say nothing, narrow them.

### 2026-12-17: `apply(project, operation)` called `std::apply`

An `Operation` is a `std::variant`, so argument-dependent lookup also finds `std::apply`, which won overload resolution
whenever the argument was not exactly `const Operation&`. The errors pointed deep into `<tuple>`. The function is now
`applyTo`. Any free function taking a standard type should avoid the names of standard algorithms.

### 2026-12-17: Raw strings inside Catch2 checks do not compile with MSVC

`CHECK(x == R"(...)")` failed with "illegal escape sequence": MSVC's preprocessor mangles a raw string when a macro turns its
argument into text. Put the raw string in a variable first.

### 2026-12-17: A Debug build folder is 821 MB

Most of it is JUCE's debug information. A worktree with a Debug build costs about 1 GB of a disk that had 24 GB free.
Ideas: compile `cygnus_juce_modules` without debug information in Debug, or let a worktree link the main checkout's
compiled JUCE as junk-synth did.

### 2026-12-17: GitHub's archives crawled

JUCE 9.0.7 as GitHub's generated `.tar.gz` came at a few KB/s and stalled, and a fresh shallow clone was as slow. Fetching
only the difference into a local copy of JUCE 8 took 9 seconds. So `cmake/Dependencies.cmake` fetches by git tag rather than
by archive and hash. Idea: pin by hash once there is a fast source to compute it from, and see how CI fares.

### 2026-12-17: A cloud session dates its work in UTC

The music pages came from a cloud session, where it was already 2026-12-18. It set `updated` to that date, and
`check_docs.py` on this machine refused it as in the future, so the pull request could not pass here. Idea: let the check
allow a day ahead, or have it compare dates in UTC.
