---
name: worktree
description: Make a git worktree of CygnusX2 for a change, build in it without filling the disk, and remove it with everything built in it before finishing. Use before building while other work goes on, and at the end of any task that made a worktree or a build.
---

# Work in a worktree, and leave nothing behind

The rules and the numbers are in [worktrees.md](../../rules/worktrees.md). This is the procedure.

## Start

1. See what is there: `python scripts/worktree.py status`. If less than 15 GB is free, tell the person and list what
   `python scripts/worktree.py clean` would remove before you build anything.
2. If your session already runs in a worktree, which Claude Code or the desktop app made, use it. Otherwise:
   `python scripts/worktree.py new <name>`, with a short name for the change such as `app-log`. Then work in
   `.claude/worktrees/<name>`.
3. Build one preset, Release unless you need the debugger: `python scripts/build.py release`. JUCE and Catch2 come from the
   main checkout; JUCE is compiled once more for the worktree.

## Finish, whatever the outcome

1. Commit what is kept, if the person said to. Otherwise note what is uncommitted.
2. From inside the worktree: `python scripts/worktree.py clear-build`.
3. If the work is merged, handed over as a branch, or abandoned, go back to the main checkout and run
   `python scripts/worktree.py remove <name>`. If it refuses because of uncommitted changes, ask the person; never add
   `--force` on your own.
4. Delete anything you wrote to temporary folders.
5. Run `python scripts/worktree.py status` and check that nothing of yours is left except what you mean to keep.
6. In your last message, name each branch and worktree you kept and why.

Never remove a worktree or a build you did not make, or the main checkout's `build/`, without the person's word.
