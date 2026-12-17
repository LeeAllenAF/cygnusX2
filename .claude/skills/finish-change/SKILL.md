---
name: finish-change
description: Check a change of CygnusX2 is ready for a pull request - both presets build and pass, it logs and measures what it does, the documents for agents are updated, lessons are written, and nothing is left on the disk. Use before handing work over, committing, or opening a pull request.
---

# Finish a change

What must be true, and why, is in [pull-requests.md](../../rules/pull-requests.md). Work through it in this order, and
report each step's result to the person.

1. **Build and test both presets:** `python scripts/build.py`, then `python scripts/build.py release`. Fix every failure and
   warning.
2. **Observability:** for each new behaviour, name the log events and measurements that show it working, and where they are
   written. If there are none, add them, or tell the person why not
   ([logging and telemetry](../../rules/logging-and-telemetry.md)).
3. **Documents for agents:** run `python scripts/check_docs.py --base main`. For each document it names, read it against the
   change, correct it, and set `updated` to today. Add the paths of new files to the document that explains them. Then ask
   the [docs-reviewer](../../agents/docs-reviewer.md) agent to read the change.
4. **Documents for people:** the README if players see, hear or can do something new; CONTRIBUTING if a rule changed.
5. **Lessons:** add to [lessons.md](../../lessons.md) whatever cost you time that a document or tool could have saved.
6. **Clean up:** follow the end of the [worktree skill](../worktree/SKILL.md).
7. **Hand over:** what changed, how it was checked, what could not be tried, and what is left on disk. Commit, merge and push
   only when the person says so.
