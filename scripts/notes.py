#!/usr/bin/env python3
"""Local session notes: a synopsis of each development session, kept on this computer only, and linked into a small
knowledge graph that later sessions read. See .claude/rules/session-notes.md.

    python scripts/notes.py consent yes|no   record the developer's answer once, in .claude/settings.local.json
    python scripts/notes.py draft            start the note that is due; prints its path, for Claude to fill in
    python scripts/notes.py index            rebuild index.md and graph.json from the notes
    python scripts/notes.py status           whether notes are on, how many there are, and the newest
    python scripts/notes.py hook <event>     run by the hooks in .claude/settings.json, with the event as JSON on stdin

Everything lives in the main checkout's .claude/.local/, which git ignores. Nothing here is ever committed or sent.
"""

import json
import os
import re
import sys
from datetime import datetime
from pathlib import Path

import check_docs
import repo

SETTING = "CYGNUS_SESSION_NOTES"   # "on" or "off", in the env block of .claude/settings.local.json
NOTE_EVERY = 80_000                 # tokens the context grows by between two notes written at a Stop
TAIL_BYTES = 400_000                # how much of a transcript's end to read for the latest token count
EDIT_TOOLS = {"Edit", "Write", "MultiEdit", "NotebookEdit"}


def home():
    """The main checkout's .claude folder. CYGNUS_NOTES_HOME moves it, for tests."""
    return Path(os.environ.get("CYGNUS_NOTES_HOME") or repo.main_checkout() / ".claude")


def notes_dir():
    return home() / ".local" / "docs"


def state_dir():
    return home() / ".local" / "state"


def settings_path():
    return home() / "settings.local.json"


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    command, rest = args[0], args[1:]
    if command == "consent" and rest and rest[0] in ("yes", "no"):
        consent(rest[0] == "yes")
    elif command == "draft":
        draft()
    elif command == "index":
        print(f"Indexed {index()} notes in {notes_dir() / 'index.md'}")
    elif command == "status":
        status()
    elif command == "hook" and rest:
        try:
            hook(rest[0], read_event())
        except Exception:
            pass  # a hook must never break or hold up a session
    else:
        sys.exit(__doc__)


# The developer's answer.

def consent_given():
    """True, False, or None while the developer has not been asked."""
    try:
        value = json.loads(settings_path().read_text(encoding="utf-8")).get("env", {}).get(SETTING)
    except (OSError, ValueError):
        return None
    return {"on": True, "off": False}.get(value)


def consent(allowed):
    path = settings_path()
    try:
        settings = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        settings = {}
    settings.setdefault("env", {})[SETTING] = "on" if allowed else "off"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(settings, indent=2) + "\n", encoding="utf-8")
    if allowed:
        notes_dir().joinpath("sessions").mkdir(parents=True, exist_ok=True)
        index()
    print(f"Session notes are {'on' if allowed else 'off'}; recorded in {path}. You will not be asked again. "
          f"To change it, run `python scripts/notes.py consent {'no' if allowed else 'yes'}`.")


# The hooks.

def read_event():
    try:
        return json.loads(sys.stdin.read() or "{}")
    except ValueError:
        return {}


def hook(event, data):
    allowed = consent_given()
    if event == "session-start":
        if allowed is None:
            print("CygnusX2 can keep local session notes: a synopsis of each development session, written at milestones "
                  "and when the context is compacted, kept only on this computer in .claude/.local/docs (ignored by "
                  "git) and linked into a knowledge graph that later sessions read. The developer has not decided "
                  "yet. Ask them once, early in this session, whether to allow it (with AskUserQuestion if you have "
                  "it), then record the answer with `python scripts/notes.py consent yes` or `python scripts/notes.py "
                  "consent no`. They are not asked again.")
        elif allowed:
            print(summary_line(after_compaction=data.get("source") == "compact"))
    elif not allowed:
        return
    elif event == "pre-compact":
        # What a PreCompact hook prints becomes instructions for the compaction summary, which the next hook keeps.
        print("Write the summary so it can also be kept as a session note in CygnusX2's local knowledge base. Keep: what "
              "the person asked for, in their words; decisions and the reasons for them; files changed and why, by "
              "their path from the repository root; checks run and their results; what was learned that would save a "
              "later session time; open threads and the next step.")
    elif event == "post-compact":
        path = write_note(data, kind="compaction", body=data.get("compact_summary") or "")
        remember(data.get("session_id"), last_note_tokens=0, last_note=str(path))
        index()
    elif event == "stop":
        stop(data)


def stop(data):
    """At a milestone, ask Claude to write a note while the whole session is still in its context."""
    if data.get("stop_hook_active"):
        return
    session, transcript = data.get("session_id"), data.get("transcript_path")
    tokens = context_tokens(transcript)
    seen = recall(session)
    last = seen.get("last_note_tokens", 0)
    if tokens < last:  # the context was compacted since the last note
        remember(session, last_note_tokens=tokens)
        return
    if tokens - last < NOTE_EVERY:
        return
    remember(session, last_note_tokens=tokens)  # ask once per milestone, written or not
    state_dir().mkdir(parents=True, exist_ok=True)
    (state_dir() / "pending.json").write_text(json.dumps({"session_id": session, "transcript_path": transcript,
                                                          "tokens": tokens}), encoding="utf-8")
    print(json.dumps({"decision": "block", "reason":
        f"A session note is due (the context holds about {tokens // 1000}k tokens). Run `python scripts/notes.py "
        "draft`; it prints the path of a new note with its frontmatter filled in. Give it a title and write each "
        "section in a few plain sentences, from what you know of this session. Then run `python scripts/notes.py "
        "index`, and end your turn with no further message."}))


def summary_line(after_compaction):
    notes = sorted((notes_dir() / "sessions").glob("*.md"))
    if not notes:
        return "Local session notes are on; there are none yet (.claude/.local/docs/index.md)."
    newest = notes[-1]
    title = (check_docs.read_frontmatter_at(newest) or {}).get("title", newest.stem)
    if after_compaction:
        return f"The context was compacted; its summary was kept as the session note {newest.relative_to(home().parent).as_posix()}."
    return (f"Local session notes: {len(notes)} in .claude/.local/docs/index.md; the newest is \"{title}\". Read it, "
            "and the index, when you continue earlier work.")


# Notes.

def draft():
    pending = state_dir() / "pending.json"
    data = json.loads(pending.read_text(encoding="utf-8")) if pending.exists() else {}
    path = write_note(data, kind="synopsis", body="\n".join([
        "## What was done", "", "## Decisions, and why", "", "## What was learned", "", "## Open threads", ""]))
    remember(data.get("session_id"), last_note=str(path))
    pending.unlink(missing_ok=True)
    print(path)


def write_note(data, kind, body):
    session = (data.get("session_id") or "unknown")[:8]
    now = datetime.now()
    files = touched_files(data.get("transcript_path"))
    previous = recall(data.get("session_id")).get("last_note")
    folder = notes_dir() / "sessions"
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"{now:%Y-%m-%d-%H%M%S}-{session}-{kind}.md"
    title = "The context was compacted" if kind == "compaction" else "(a title for this part of the session)"
    lines = ["---", f"title: {title}", f"date: {now:%Y-%m-%dT%H:%M}", f"session: {session}",
             f"branch: {repo.git('rev-parse', '--abbrev-ref', 'HEAD', cwd=Path(data.get('cwd') or repo.ROOT)) or ''}",
             f"kind: {kind}", f"topics: [{', '.join(topics_of(files))}]"]
    lines += ["files:"] + [f"  - {f}" for f in files[:40]] if files else ["files: []"]
    if previous and Path(previous).exists():
        lines.append(f"follows: {Path(previous).name}")
    lines += ["---", "", f"# {title}", "", body.strip(), ""]
    path.write_text("\n".join(lines), encoding="utf-8")
    return path


def context_tokens(transcript):
    """How full the context is, from the token use of the session's latest reply in its transcript."""
    try:
        with open(transcript, "rb") as file:
            file.seek(max(0, os.path.getsize(transcript) - TAIL_BYTES))
            lines = file.read().decode("utf-8", "replace").splitlines()
    except (OSError, TypeError):
        return 0
    for line in reversed(lines):
        try:
            entry = json.loads(line)
        except ValueError:
            continue
        usage = (entry.get("message") or {}).get("usage") if entry.get("type") == "assistant" else None
        if usage and not entry.get("isSidechain"):
            return sum(usage.get(k) or 0 for k in ("input_tokens", "cache_creation_input_tokens", "cache_read_input_tokens"))
    return 0


def touched_files(transcript):
    """Files of the repository that the session edited, as paths from its root, worktrees folded into the main checkout."""
    found, root = [], repo.main_checkout().resolve()
    try:
        lines = Path(transcript).read_text(encoding="utf-8", errors="replace").splitlines()
    except (OSError, TypeError):
        return []
    for line in lines:
        if '"tool_use"' not in line:
            continue
        try:
            content = (json.loads(line).get("message") or {}).get("content") or []
        except ValueError:
            continue
        for part in content if isinstance(content, list) else []:
            if isinstance(part, dict) and part.get("type") == "tool_use" and part.get("name") in EDIT_TOOLS:
                target = (part.get("input") or {}).get("file_path") or (part.get("input") or {}).get("notebook_path")
                relative = inside_repo(target, root)
                if relative and relative not in found:
                    found.append(relative)
    return found


def inside_repo(target, root):
    try:
        relative = Path(target).resolve().relative_to(root).as_posix()
    except (TypeError, ValueError, OSError):
        return None
    relative = re.sub(r"^\.claude/worktrees/[^/]+/", "", relative)
    return None if relative.startswith(".claude/.local/") else relative


def topics_of(files):
    """The documents in .claude/rules/ that explain these files: the topics a note is about."""
    topics = []
    for path in sorted((repo.ROOT / ".claude" / "rules").glob("*.md")):
        fields = check_docs.read_frontmatter_at(path)
        if fields and check_docs.covered_by(fields, files):
            topics.append(path.stem)
    return topics


# The graph.

def index():
    notes = []
    for path in sorted((notes_dir() / "sessions").glob("*.md"), reverse=True):
        fields = check_docs.read_frontmatter_at(path) or {}
        notes.append((path, fields))
    nodes, edges, by_topic = {}, [], {}
    for path, fields in notes:
        nodes[path.stem] = {"type": "note", "title": fields.get("title", path.stem), "date": fields.get("date"),
                            "branch": fields.get("branch"), "kind": fields.get("kind")}
        for topic in listed(fields.get("topics")):
            nodes.setdefault(f"topic:{topic}", {"type": "topic", "document": f".claude/rules/{topic}.md"})
            edges.append({"from": path.stem, "to": f"topic:{topic}", "kind": "about"})
            by_topic.setdefault(topic, []).append(path)
        for file in listed(fields.get("files")):
            nodes.setdefault(f"file:{file}", {"type": "file"})
            edges.append({"from": path.stem, "to": f"file:{file}", "kind": "touches"})
        if fields.get("follows"):
            edges.append({"from": path.stem, "to": Path(fields["follows"]).stem, "kind": "follows"})
    folder = notes_dir()
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "graph.json").write_text(json.dumps({"nodes": nodes, "edges": edges}, indent=1), encoding="utf-8")

    lines = ["# Session notes", "",
             "Written by `scripts/notes.py`; kept only on this computer. Newest first. The graph of notes, topics and "
             "files is `graph.json`.", "", "## Notes", ""]
    lines += [f"- {fields.get('date', '')} [{fields.get('title', path.stem)}](sessions/{path.name})"
              f" ({fields.get('branch') or 'no branch'}; {', '.join(listed(fields.get('topics'))) or 'no topic'})"
              for path, fields in notes] or ["None yet."]
    lines += ["", "## By topic", ""]
    for topic in sorted(by_topic):
        lines.append(f"- [{topic}](../../rules/{topic}.md): " +
                     ", ".join(f"[{p.stem[:15]}](sessions/{p.name})" for p in by_topic[topic][:10]))
    (folder / "index.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return len(notes)


def listed(value):
    return value if isinstance(value, list) else []


def status():
    allowed = consent_given()
    print({None: "Session notes: not decided yet; the next session asks.",
           True: "Session notes: on.", False: "Session notes: off."}[allowed])
    if allowed:
        print(summary_line(after_compaction=False))


# State kept per session, so a milestone is asked for once.

def recall(session):
    try:
        return json.loads((state_dir() / f"{session}.json").read_text(encoding="utf-8"))
    except (OSError, ValueError, TypeError):
        return {}


def remember(session, **values):
    if not session:
        return
    state_dir().mkdir(parents=True, exist_ok=True)
    seen = recall(session)
    seen.update(values)
    (state_dir() / f"{session}.json").write_text(json.dumps(seen), encoding="utf-8")


if __name__ == "__main__":
    main()
