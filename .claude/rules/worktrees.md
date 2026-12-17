---
name: worktrees
description: How to work in a git worktree on a local machine, share what is downloaded, stay within a small disk, and remove everything you made before you finish. Read before you build outside the main checkout, and before you end any task.
context: development
paths:
  - "scripts/worktree.py"
  - ".claude/skills/worktree/**"
  - ".claude/settings.json"
updated: 2026-12-17
---

# Worktrees, and cleaning up after yourself

The person's laptop has a small disk: 24 GB free on 2026-12-17. One forgotten worktree with a Debug build costs about 1 GB.
**Leaving nothing behind is part of the task, not something done if there is time.**

## When to use one

- Use a worktree when you build or test while other work goes on: another agent, or the person in the main checkout. Two
  agents never write in the same checkout.
- A question, a read, or an edit to documents needs none. Work in the main checkout only when the person asks you to.

## Making one

| How | Where | Branch | From |
|---|---|---|---|
| `python scripts/worktree.py new <name>` | `.claude/worktrees/<name>` | `<name>` | local `main`, or `--from <ref>` |
| `claude --worktree <name>`, or a subagent with `isolation: worktree` | `.claude/worktrees/<name>` | `worktree-<name>` | `origin/main`, unless the setting `worktree.baseRef` is `"head"` |
| The Claude desktop app, for a session | `.claude/worktrees/<name>` | its own name | what the person chose |

Until main is pushed, `origin/main` holds only the licence: make worktrees with the script.

`.claude/worktrees/` is ignored by git. Do not copy `build/deps` into a worktree, and do not add a `.worktreeinclude` for it:
`scripts/build.py` already points a worktree's build at the main checkout's JUCE and Catch2.

## What it costs

Measured 2026-12-17:

| | Disk |
|---|---|
| A worktree's files, without a build | a few MB |
| Its Debug build | 821 MB |
| Its Release build | 265 MB |

**Build Release in a worktree** unless you need the debugger. Build one preset, not both. A worktree compiles JUCE again
(1 to 2 minutes), because only the downloads are shared.

## Before you finish, every time

1. **Commit** what you are keeping, on your branch, if the person said to; otherwise say what is uncommitted.
2. **Delete your build:** `python scripts/worktree.py clear-build`, from inside your worktree. It keeps your source and branch.
3. **Remove the worktree** once its work is merged, handed over as a branch, or abandoned:
   `python scripts/worktree.py remove <name>`, from outside it. It refuses if anything is uncommitted. It deletes the branch
   only when main has all of it; a branch with work main lacks is kept, and costs no disk.
4. **Delete your temporary files**: anything you wrote to a scratch or temp folder.
5. **Say what is left** in your last message: each branch and worktree you kept, and why.

If Claude Code made the worktree for your session, it removes it when the session ends only if nothing is in it. So clear
your build yourself either way.

## Whose is it

- **Yours:** a worktree you made in this session. Remove it without asking.
- **Anyone else's:** another agent may be working in it, even if it looks idle. Never remove it or its build without asking
  the person. `python scripts/worktree.py clean` lists what is safe, and skips anything used in the last two hours; run it
  with `--yes` only after the person agrees.
- **The main checkout's `build/`** belongs to the person. Never delete it.

## Seeing what there is

`python scripts/worktree.py status` lists every worktree with its branch, changes, whether main has it, its size and when it
was last used, and the free disk. A hook in `.claude/settings.json` runs it at the start of every session, quietly unless
there are worktrees or less than 15 GB is free. The same settings hold the hooks of the
[session notes](session-notes.md), which write to the main checkout so a removed worktree loses nothing. Every worktree made
or removed is recorded in
`build/telemetry/worktrees.jsonl`, with the disk it freed.

The [worktree skill](../skills/worktree/SKILL.md) walks through all of this.
