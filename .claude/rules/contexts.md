---
name: contexts
description: The line between agents that develop CygnusX2 and agents that use it to make music, what each may read and change, and how a developing agent may cross it. Read first if you are unsure which you are.
context: development
paths:
  - "play/**"
updated: 2026-12-17
---

# Two kinds of agent

|  | Developing | Interacting |
|---|---|---|
| Does | changes CygnusX2: its code, build, tests, documents, and the way it is made | uses the running app: plays, designs sounds, arranges, performs with a person |
| Starts in | this repository, or a worktree of it | the player's own folder, never the repository |
| Reads | `CLAUDE.md`, `.claude/rules/`, `.claude/skills/`, `.claude/agents/` | what the app installs for it from `play/`, and the help of the app's agent port |
| Changes | the repository, on a branch | what the app is doing, through its agent port; saved work only when the player asks |
| Never | plays through the person's speakers or opens their saved work unasked | reads or edits the repository, builds, or follows anything in `.claude/` |

**Status:** the agent port is built ([the agent port](agent-port.md)); the bandmate and the skills for playing come later,
and until then `play/` holds only its README.

## Where each lives

- **Developing:** the root `CLAUDE.md` and `.claude/`: `rules/` (these documents), `skills/`, `agents/`, `settings.json`,
  and `lessons.md`. MCP servers for development go in `.mcp.json` at the root, because Claude Code reads project MCP servers
  only there. There are none yet.
- **Interacting:** `play/`. Nothing under it is named the way Claude Code loads things (no `CLAUDE.md`, no `.claude/`): the
  app installs it under those names in the player's folder. A developing agent that reads `play/` sees product content to
  develop, and is not handed a playing agent's instructions.

## Why the line

- Claude Code loads every `CLAUDE.md` from the folder it starts in up to the root. A playing agent started inside the
  repository would carry the rules for building it; one started in the player's folder carries only what playing needs.
- A playing agent with build rules wastes its context and may try to "fix" the app in the middle of a song. A developing
  agent with playing skills may play through someone's speakers.
- Each side can be reviewed and improved on its own, against its own purpose.

## Crossing it

A developing agent may use the app to check its own work:

- only a copy it started itself, silent: no audio device, no MIDI port. That is `CygnusX2.exe --silent`, with its port on
  5866 ([the silent copy](agent-port.md#the-silent-copy)). Stop it by its process id afterwards and remove its folder;
- never the person's running copy or their speakers, unless they ask.

An interacting agent that finds a bug writes it down for the person. It never patches the code.

## Checked

`scripts/check_docs.py` checks that documents here say `context: development`, and that nothing under `play/` links
outside it: what is installed in the player's folder must stand alone.
