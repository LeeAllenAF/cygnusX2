# CygnusX2

A live music workstation in C++20 and JUCE, where a person and an AI play as one. It is being rebuilt from the ground up for
v1.0-beta, which is for Windows; macOS and Linux come later, so keep code portable.

## Which agent are you?

- **Developing CygnusX2**, changing its code, build, tests, documents or process: this file and `.claude/` are for you.
- **Playing or using CygnusX2**, making music with the running app: nothing here is for you. Your material lives in `play/`
  and is installed into the player's folder; it is not re-introduced yet. The line between the two:
  [contexts](.claude/rules/contexts.md).

## Before all else

1. **Logging and telemetry are part of every change.** A change is done when an agent can tell from logs and measurements,
   with no person watching, that it works and when it breaks. [Logging and telemetry](.claude/rules/logging-and-telemetry.md)
2. **The documents for agents are part of every change.** A pull request that leaves any document in `.claude/` out of date
   is not accepted; `python scripts/check_docs.py --base main` must pass. [The documents](.claude/rules/agent-docs.md)
3. **Work in a worktree, and leave nothing behind.** The disk is small. Delete what you built and remove what you made
   before you finish. [Worktrees](.claude/rules/worktrees.md)

## Read when you need it

Each document also loads by itself when you work on the files it explains.

| When you | Read |
|---|---|
| build, test, or change the build | [building](.claude/rules/building.md) |
| change or add code | [code layout](.claude/rules/code-layout.md), [the core model](.claude/rules/core-model.md), [the engine](.claude/rules/engine.md), [logging and telemetry](.claude/rules/logging-and-telemetry.md) |
| make or remove a worktree, or end any task | [worktrees](.claude/rules/worktrees.md) |
| finish a change, or open a pull request | [pull requests](.claude/rules/pull-requests.md) |
| write or change anything in `.claude/` | [the documents](.claude/rules/agent-docs.md) |
| write or change anything in `docs/`, the documentation for people | [user docs](.claude/rules/user-docs.md) |
| are told about session notes, or continue earlier work | [session notes](.claude/rules/session-notes.md) |
| are unsure which agent you are, or touch `play/` | [contexts](.claude/rules/contexts.md) |
| lost time to something, or review how CygnusX2 is made | [lessons](.claude/lessons.md) |
| are asked to continue, or start new work | [next](.claude/next.md): what was left unfinished, and proposals waiting |

## Always

- The rules in [CONTRIBUTING.md](CONTRIBUTING.md): saved work keeps loading, the audio thread never waits, tests open no
  devices, nothing is sent to outside gear that stores or overwrites settings unless asked.
- Build and test with `python scripts/build.py` (Debug) or `python scripts/build.py release`.
- Never start a second copy of the app beside one in use; only `--smoke-test` and `--silent` may, because they open no device.
- Download nothing but the pinned dependencies in `cmake/Dependencies.cmake` without asking.
- Commit, merge and push only when the person you work with says so.

Write as the code and documents are written: plain words, short comments that say why, names that say what a thing is for.
