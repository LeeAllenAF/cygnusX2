---
name: pull-requests
description: What a change needs before it becomes a pull request - the checks, the documents, the logs, the clean-up - and the files GitHub shows contributors. Read before you finish any change.
context: development
paths:
  - ".github/**"
  - "LICENSE"
  - ".claude/skills/finish-change/**"
  - ".claude/skills/improve/**"
  - ".claude/agents/**"
updated: 2026-12-17
---

# Finishing a change

A pull request is accepted only when all of this is true. The [finish-change skill](../skills/finish-change/SKILL.md) walks
through it.

1. **It builds and the tests pass**, in both presets: `python scripts/build.py` and `python scripts/build.py release`. No
   warnings.
2. **It can be seen working.** New behaviour logs and measures what it does ([logging and telemetry](logging-and-telemetry.md)).
3. **The documents for agents are true.** Every document whose `paths` match a changed file has been checked and its
   `updated` set to today; `python scripts/check_docs.py --base main` passes; the
   [docs-reviewer](../agents/docs-reviewer.md) agent found nothing left out ([how](agent-docs.md)).
4. **The documents for people are true:** the README when players see, hear or can do something new; CONTRIBUTING when a
   rule changes.
5. **What cost time is written down** in [lessons.md](../lessons.md).
6. **Nothing is left behind:** your build deleted, your worktree removed or reported ([worktrees](worktrees.md)).
7. **The person said so.** Commit, merge and push only on their word. Commits are attributed to the person you work with;
   say in the pull request when an agent wrote much of it.

The description follows `.github/pull_request_template.md`: what the machine can now do, how it was checked, and what could
not be tried.

## Reviewing the way CygnusX2 is made

The [improve skill](../skills/improve/SKILL.md) is for agents asked to review and improve the documents, the tools, the
build or the app. It works from the lessons, the telemetry in `build/telemetry/`, and `python scripts/check_docs.py --report`.

## Files GitHub shows

| File | For |
|---|---|
| `README.md` | players: what CygnusX2 is, how to build it, and the way into the manual in `docs/using/` |

These explain themselves, like the pages in `docs/`: changing one asks no change of this document.
| `CONTRIBUTING.md` | every contributor: the rules that always hold, working with agents |
| `SECURITY.md`, `CODE_OF_CONDUCT.md` | reporting problems privately, and how people treat each other |
| `LICENSE` | AGPL-3.0, which every contribution is under |
| `.github/` | issue forms, the pull request template, `CODEOWNERS` |
