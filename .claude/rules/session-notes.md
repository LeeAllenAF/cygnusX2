---
name: session-notes
description: The local session notes - a synopsis of each development session kept only on the developer's computer and linked into a knowledge graph - how they are asked for, written and read. Read when the session-start hook mentions them, when a note is due, or before continuing earlier work.
context: development
paths:
  - "scripts/notes.py"
  - ".claude/settings.json"
updated: 2026-12-17
---

# Session notes

Each development session can leave a synopsis behind: what was done, the decisions and their reasons, what was learned, and
what is still open. The notes are linked to the documents and files they are about, into a small knowledge graph that later
sessions read before continuing earlier work. They are written while the session is still whole in the context, before
compaction throws detail away.

**They stay on the developer's computer.** Everything lives in the main checkout's `.claude/.local/`, which git ignores:
`docs/sessions/*.md` (the notes), `docs/index.md` (newest first, and by topic), `docs/graph.json` (notes, topics and files,
and how they link), and `state/` (what has been asked for in each session).

## Asked once

Notes are off until the developer decides. At the start of a session, the hook tells Claude to ask, once, whether to allow
them. The answer is recorded with `python scripts/notes.py consent yes` (or `no`) as `"CYGNUS_SESSION_NOTES": "on"` (or
`"off"`) in the `env` of `.claude/settings.local.json`, which is not committed. Nobody is asked again; run the command again to
change the answer. Never record an answer the developer did not give.

## When a note is written

| When | Hook | Who writes it |
|---|---|---|
| The context has grown by about 80k tokens since the last note | `Stop` stops Claude from ending its turn, once, and asks for a note | Claude: `python scripts/notes.py draft` prints the path of a note with its frontmatter filled in; Claude writes the sections, then runs `python scripts/notes.py index` |
| The context is about to be compacted | `PreCompact` adds instructions to the compaction summary, so it keeps decisions, reasons, files and open threads | the compaction |
| It has been compacted | `PostCompact` keeps the summary as a note | the script |
| A session starts | `SessionStart` names the newest note and the index; after a compaction, the note it was kept as | the script |

A note's frontmatter says its session, branch and kind (`synopsis` or `compaction`), the files the session edited (read from
the session's transcript), its **topics** (the documents in `.claude/rules/` whose `paths` match those files) and the note it
`follows`. Those links make the graph.

## Writing a note when asked

Give it a title that says what this part of the session was about. Under each heading write a few plain sentences: what
was done; the decisions and why; what was learned that would save a later session time; what is open, and the next step.
Name files by their path from the repository root. Do not copy secrets, keys or anything private into a note. A lesson
worth keeping for everyone also goes into [lessons.md](../lessons.md), which is committed.

## Where it does not run

Claude Code cloud sessions do not run the hooks in `.claude/settings.json`, so they keep no notes. Neither does anyone who
answered no.
