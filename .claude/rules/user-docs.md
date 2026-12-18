---
name: user-docs
description: How the documentation for people in docs/ is organized and written - sections, frontmatter, device pages, confidence labels - and how it differs from the documents for agents in .claude/. Read before writing or changing anything in docs/.
context: development
paths:
  - "docs/**"
updated: 2026-12-18
---

# The documentation for people

`docs/` holds everything about **using** CygnusX2 and making music with it: the manual, the hardware pages, and the knowledge
of music itself: theory, writing, sound design, mixing and mastering so far, genres and performance later. People read it,
and so do the agents that make music with them. How the code works belongs in `.claude/`, never in `docs/`.

Its own rules are on its first page, [docs/README.md](../../docs/README.md): the sections, the frontmatter every page starts
with, the kinds of page, and the labels for how sure a fact is. Device pages follow
[docs/hardware/devices/README.md](../../docs/hardware/devices/README.md).

## Pages about music

The sections on music describe the craft in general, for any instrument or tool, so they stay true as the app grows. Each
section's README says what CygnusX2 can do of it today: when the app gains an instrument, effect or meter that a section
describes, update that README in the same pull request. Facts there carry the labels for music on the first page
(`[standard]`, `[study]`, `[practice]`, `[inferred]`), and each page lists its sources at its foot, linked, never copied.
They are `status: current` although they describe tools the app lacks, because they describe music, not the app; the section
README's "In CygnusX2 today" says what is built. The rule below, on `draft` and `planned`, is for pages about the app.

They do not reach a playing agent yet: the app installs only `play/`, which may not link outside itself. How the music pages
go with it is an open item in [next](../next.md).

## When you change the app

A change that players see, hear or can do changes the page in `docs/` that describes it, in the same pull request, as the
README does today. A page that describes something not built says so in its first lines and with `status: draft` or
`planned`.

## Checked

`scripts/check_docs.py` checks every page in `docs/`:
- its frontmatter, with the allowed sections, kinds, statuses and device types;
- its links;
- that it can be reached from `docs/README.md`.

A page explains itself, so it needs no document in `.claude/rules/` to cover it.
