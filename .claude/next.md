---
name: next
description: Work started but not finished, and gaps found, for the next agent to pick up - the CI, and what CygnusX2 lacks to work well in a Claude Project's cloud threads. Read when asked to continue, and before starting new work.
context: development
updated: 2026-12-17
---

# Next

Left here on 2026-12-17, when the person had to leave. Take the items in order, check each with the person, and delete it
from this file when it is done.

## 0. Proposals waiting for the person

- [The application core](proposals/core.md): the model, time, tracks, groups and busses, the grid, audio, song and clips,
  the interface, and the order of work.
- [The agent port](proposals/agent-port.md): a review of Junk Synth's and the options for CygnusX2's.

Both were answered on 2026-12-17; their "Decided" sections say what. Still open: how precise live timing must be. (The
port came before the interface.)

**The interface was designed and approved on 2026-12-17:** [the interface](proposals/interface.md), with
[its look](proposals/interface-look.md), [its screens](proposals/interface-screens.md) and
[building it](proposals/interface-build.md), which lists what it still needs from the backend. The drawings are on a canvas
in Claude that only the person can open; these documents are the spec.

Steps 1 to 3 of the core's order of work (the model, the engine, audio) were built on 2026-12-17 and merged. The rest of
the backend followed the same day on the branch `backend`, made of `controls` (a catalog of instruments and blocks, grids in
the project with the operations to edit them, settings), `clips` (clips and scenes, the live view's model and engine) and
`agent-port` (step 4, MCP and HTTP on 127.0.0.1, a silent copy): see [the core model](rules/core-model.md),
[the engine](rules/engine.md) and [the agent port](rules/agent-port.md). The choices made while building, which the person
has yet to confirm, are listed in [the core proposal](proposals/core.md#chosen-while-building-2026-12-17).

Next, on the person's word: the talk about instruments and effects (the catalog in `src/core/Catalog.cpp` is where each one
is described, and its sound goes in `src/engine`), automation lanes with it, and the interface shell (step 5), whose
design is agreed: [building it](proposals/interface-build.md#the-order-of-work) gives the order.

## 0a. The music pages for playing agents

On 2026-12-18 `docs/` gained pages on theory, writing, sound design, mixing, mastering, genres and performance, written for people and for agents
that make music with them. A playing agent starts in the player's folder and gets only what the app installs from `play/`,
which may not link outside itself, so it cannot read them yet. To decide with the person: install `docs/` beside `play/`,
copy the music sections into `play/` at build time, or serve them through the agent port. Then point `play/README.md` at
them. [Machine listening](../docs/mixing/machine-listening.md) proposes the measures `listen` should gain next, in order.
Also: when an instrument, effect or meter lands, the matching section README's "In CygnusX2 today" changes with it
([user docs](rules/user-docs.md)).

## 1. The CI, not started

Agreed earlier: a workflow on pushes to main, on pull requests, and by hand.

- **A job per preset** on `windows-2022`: check out with full history, Python 3.12 or newer, cache `build/deps` keyed on
  `cmake/Dependencies.cmake`, run `python scripts/build.py` or `python scripts/build.py release`. Upload
  `build/<preset>/test-results.xml` and `build/telemetry/`, and the Release `CygnusX2.exe` as an artifact.
- **A `docs` job** on `ubuntu-latest`: `python scripts/check_docs.py`, with `--base origin/<base branch>` on pull requests.
- `permissions: contents: read`, a timeout, and newer runs cancelling older ones on the same pull request.
- **Pin each action by commit.** The newest on 2026-12-17:
  `actions/checkout` v7.0.1 `3d3c42e5aac5ba805825da76410c181273ba90b1`,
  `actions/setup-python` v7.1.0 `6d4fd22b20465ccc0f7354476588e8df7c9ca0e0`,
  `actions/cache` v6.1.0 `55cc8345863c7cc4c66a329aec7e433d2d1c52a9`,
  `actions/upload-artifact` v7.0.2 `cf430e030ddbb5b0abf93d22962f4752f3646cd9`.
- `.github/dependabot.yml` for `github-actions`, weekly.
- **Documents:** a new `.claude/rules/ci.md` whose paths are `.github/workflows/**` and `.github/dependabot.yml`; narrow
  `pull-requests.md` from `.github/**` to the templates and `CODEOWNERS`; a row in `CLAUDE.md`; a CI badge in the README.
- **Unknown until it runs:** whether `app_starts` can open a window on a hosted Windows runner.
- **Then, if the person agrees:** a ruleset on main that requires the checks.

## 2. Gaps for a Claude Project

The person made a Claude Project for CygnusX2 on 2026-12-17. Its threads are Claude Code cloud sessions, described in
[claude-projects](https://code.claude.com/docs/en/claude-projects.md),
[cloud-environments](https://code.claude.com/docs/en/cloud-environments.md) and
[claude-code-on-the-web](https://code.claude.com/docs/en/claude-code-on-the-web.md). Measured against those pages:

| Gap | Why it matters | Proposed fix |
|---|---|---|
| Threads run on Ubuntu 24.04 (x86_64, 4 vCPUs, 16 GB, 30 GB disk). `build.py` stops on anything but Windows, and there is no Linux preset | a thread can run `check_docs.py` but cannot build or test | a `linux` preset (GCC, Ninja) and Linux in `build.py`; Windows stays what CI proves |
| No setup script for the cloud environment | every thread starts without CMake, Ninja or JUCE's Linux packages | `scripts/cloud-setup.sh` for the environment's setup field, under five minutes: `cmake ninja-build g++ libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev xvfb` (from JUCE 9's `docs/Linux Dependencies.md`, for the modules used now) |
| `.claude/settings.json` hooks, permissions and env are not applied in cloud threads | the start-of-session worktree status does not run there; the permissions do not apply | say so in `agent-docs.md` and `worktrees.md`; rely on neither |
| `.mcp.json` is not loaded; cloud threads get MCP only from the account's connectors | an MCP server for development must also be a connector | a line in `contexts.md` |
| `python` may not exist on the image, only `python3` (not checked) | every command in the documents says `python` | check; install `python-is-python3` in the setup script if needed |
| Threads push their branch and open pull requests themselves; `CLAUDE.md` says push only on the person's word | the rule and the product disagree | in a cloud thread: push your own branch and open a draft pull request; never merge, never push main |
| The worktree and disk rules are about the laptop | a cloud thread has a VM of its own | `worktrees.md`: a cloud thread needs no worktree |
| The Claude GitHub App must be installed on the repository | without it threads cannot work on it | the person installs it |
| Project instructions (up to 16,000 characters) live outside the repository | they drift from `CLAUDE.md` | keep them to a few lines that point at `CLAUDE.md` and this file |
| No CI, no ruleset | a cloud thread cannot check the Windows build itself | item 1 |
| Commits are not signed | GitHub marks them unverified | optional: SSH signing |
