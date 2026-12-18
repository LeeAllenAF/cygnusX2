---
name: agent-docs
description: How the documents for agents are written, linked and kept true - the frontmatter, progressive disclosure, the rule that every pull request updates them, and the check that enforces it. Read before writing or changing CLAUDE.md or anything in .claude/.
context: development
paths:
  - "CLAUDE.md"
  - ".claude/**"
  - "scripts/check_docs.py"
updated: 2026-12-18
---

# The documents for agents

They are how an agent learns this project without reading all of it, and what later agents read to review and improve both
the app and the way it is made. A document that is wrong misleads every agent after it, so keeping them true is part of
every change.

## Progressive disclosure

- **`CLAUDE.md`** is loaded into every session, so it holds only what every agent needs: which agent you are, the rules
  before all others, and a table of documents with when to read each. At most 60 lines.
- **`.claude/rules/*.md`** are the documents, one subject each. Claude Code loads one by itself when an agent works on a file
  its `paths` match, and `CLAUDE.md` links each one, so an agent can read it before touching anything.
- **`.claude/skills/<name>/SKILL.md`** are procedures an agent carries out, such as making and removing a worktree.
- **`.claude/agents/<name>.md`** are reviewers with narrow tools, run as subagents.
- **`.claude/lessons.md`** collects what cost agents time, for reviewers to fold into the documents and tools.
- **`.claude/proposals/`** holds designs waiting for the person's word, with `status: proposed`, `partly-decided` once some
  of it is answered, or `decided`. Once built, what they decide moves into the documents here; a decided design for
  something not yet built stays a proposal, as the spec to build from.
- **`docs/`** is the documentation for people, and for the agents that make music with them: how to use the app, the
  hardware, and the craft of music: theory, writing, sound design, mixing,
  mastering, genres and performance. It has its own frontmatter and rules: [user docs](user-docs.md).

Link with plain markdown links, never `@` imports: an import loads at start and defeats the purpose. A document that grows
past about 150 lines is split, and the parts linked.

## Frontmatter

Every document in `.claude/rules/` starts like this:

```yaml
---
name: worktrees                  # the file's name without .md
description: One sentence - what it says, and when to read it. Agents choose by this alone.
context: development             # or interaction, for what lives under play/ (see contexts.md)
paths:                           # the files it explains, as globs from the root, in quotes
  - "scripts/worktree.py"
updated: 2026-12-17              # the day it was last checked against the code
---
```

`paths` does two jobs. Claude Code loads the document when an agent works on a matching file, and it says which documents a
change must check. It is never empty: Claude Code loads a rule without `paths` into every session.

Skills and agents use Claude Code's own frontmatter: `name` and `description`, and for agents `tools` and `model`.
`lessons.md` has the keys above except `paths`.

## A pull request updates the documents

No pull request is accepted while a document is out of date:

1. **Every file is explained by a document.** A new file must match the `paths` of the document that explains it, or have a
   document of its own. Documents explain themselves: those for agents, the pages in `docs/`, and the documents for people at
   the root, such as the README.
2. **A changed file means its documents are checked.** Read each document whose `paths` match what you changed, correct
   what is no longer true, and set `updated` to today. The date says you checked it against your change.
3. **What cost you time goes into [lessons.md](../lessons.md).**
4. **The check passes:** `python scripts/check_docs.py --base main`.

The [docs-reviewer](../agents/docs-reviewer.md) agent reads a change against the documents, for what the check cannot see:
whether they are still true.

## The check

```bash
python scripts/check_docs.py               # frontmatter, links, reachable from CLAUDE.md, every file explained, the line between contexts, docs/
python scripts/check_docs.py --base main   # also: each document whose paths match a changed file was updated
python scripts/check_docs.py --report      # for reviewers: each document's date beside the newest commit to its files
```

ctest runs the first as the test `agent_docs`, so every build checks the structure.

## Writing them

- Plain words and short sentences, with the reason beside each rule.
- Say what is built and what is only planned, and keep that honest.
- Give numbers with the date they were measured: "821 MB, measured 2026-12-17".
