---
name: improve
description: Review and improve the way CygnusX2 is made, or the app itself, from the lessons agents wrote, the build and worktree telemetry, and how current the documents are. Use when asked to review, optimize or improve the documents, tools, build, process or app.
---

# Review and improve

Agents leave evidence behind for this: [lessons.md](../../lessons.md), the telemetry in `build/telemetry/` of the main
checkout, and the documents' dates. Work from that evidence, not from impressions.

## Gather

1. **Lessons:** read every entry in `.claude/lessons.md`.
2. **Build telemetry:** read `build/telemetry/builds.jsonl`. Look for slow steps and how they changed over time, failures
   and the tests behind them, the slowest tests, and how often builds ran in worktrees.
3. **Worktree telemetry:** read `build/telemetry/worktrees.jsonl` and run `python scripts/worktree.py status`. Look for
   worktrees left behind, and how much disk they held.
4. **Documents:** run `python scripts/check_docs.py --report`. A document marked "changed since" may no longer be true; read
   it against its files.
5. **The app**, once it logs: its logs and metrics ([logging and telemetry](../../rules/logging-and-telemetry.md)).

## Propose

Write the findings for the person, most valuable first. For each: what the evidence shows, with numbers; the change you
propose; what it costs; and how a later review would tell whether it helped. Change nothing until the person picks what to
do.

## Then

When an improvement lands, fold the lessons it answers into the right document or tool, delete those entries from
`lessons.md`, and update the documents it touches ([the documents](../../rules/agent-docs.md)).
