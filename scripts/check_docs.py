#!/usr/bin/env python3
"""Checks the documents for agents (see .claude/rules/agent-docs.md).

    python scripts/check_docs.py               frontmatter, links, every document reachable from CLAUDE.md, every file
                                               covered by a document, and the line between the two contexts
    python scripts/check_docs.py --base main   also: every document that covers a file changed since main was updated too
    python scripts/check_docs.py --report      for reviewers: each document, its date, and the newest commit to what it covers

It checks the documents for people in docs/ too: their frontmatter, links, and that each is reachable from docs/README.md.

ctest runs the first form as the test agent_docs, so every build checks the structure.
"""

import argparse
import re
import sys
from datetime import date
from pathlib import Path

import repo

ROOT = repo.ROOT
CLAUDE_MD = "CLAUDE.md"
CLAUDE_MD_MAX_LINES = 60
DOCS = ".claude/rules/"
LESSONS = ".claude/lessons.md"
SKILLS = ".claude/skills/"
AGENTS = ".claude/agents/"
PLAY = "play/"
USER_DOCS = "docs/"
USER_DOCS_INDEX = "docs/README.md"
# The documents for people: what each says it is. A new section or kind is added here and in docs/README.md.
USER_REQUIRED = ["title", "description", "section", "kind", "tags", "status", "updated"]
SECTIONS = ["using", "hardware", "theory", "writing", "sound-design", "mixing", "mastering", "genres", "performance"]
KINDS = ["overview", "concept", "guide", "reference", "device", "rig"]
STATUSES = ["current", "draft", "planned"]
DEVICE_REQUIRED = ["maker", "model", "device_type", "tried"]
DEVICE_TYPES = ["keyboard", "controller", "pad-grid", "effect", "amp-modeller", "audio-interface", "synth", "drum-machine"]
REQUIRED = ["name", "description", "context", "paths", "updated"]
SKIPPED = ("build/", ".claude/worktrees/")
LINK = re.compile(r"\[[^\]]*\]\(<?([^)>\s]+)>?\)")
FENCE = re.compile(r"^(```|~~~).*?^\1", re.MULTILINE | re.DOTALL)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--base", help="the branch a pull request goes into, such as main")
    parser.add_argument("--report", action="store_true", help="list each document's date beside the newest change to what it covers")
    args = parser.parse_args()

    files = list_files()
    docs = {path: read_frontmatter(path) for path in files if path.startswith(DOCS) and path.endswith(".md")}

    if args.report:
        report(docs, files)
        return

    errors = []
    errors += check_frontmatter(docs, files)
    errors += check_lessons()
    errors += check_user_docs(files)
    errors += check_skills_and_agents(files)
    errors += check_yaml(files)
    errors += check_play(files)
    errors += check_links(files)
    errors += check_reachable(files)
    errors += check_claude_md()
    errors += check_covered(docs, files)
    if args.base:
        errors += check_updated(docs, args.base)

    for error in errors:
        print(f"- {error}")
    if errors:
        print(f"\n{len(errors)} problem(s) in the documents for agents. How to fix them: .claude/rules/agent-docs.md")
        sys.exit(1)
    print(f"The documents for agents are in order: {len(docs)} documents, {len(files)} files covered.")


def list_files():
    """Every file git tracks or would track, so a new file counts before it is committed."""
    listed = repo.git("ls-files", "--cached", "--others", "--exclude-standard")
    if listed is None:
        sys.exit("check_docs.py needs a git checkout.")
    return sorted(path for path in listed.splitlines() if path and not path.startswith(SKIPPED) and (ROOT / path).exists())


def is_agent_doc(path):
    """Documents explain themselves, so they need no other document to cover them: those for agents, and those for people,
    in docs/ and at the root (README.md, CONTRIBUTING.md and the like)."""
    return path.endswith(".md") and (path.startswith((".claude/", PLAY, USER_DOCS)) or "/" not in path or Path(path).name == CLAUDE_MD)


def read_frontmatter(path):
    return read_frontmatter_at(ROOT / path)


def read_frontmatter_at(path):
    """The YAML frontmatter, in the small form these documents use: `key: value`, `key: []`, `key: [a, b]` and lists of
    `- item`."""
    text = Path(path).read_text(encoding="utf-8")
    if not text.startswith("---\n"):
        return None
    end = text.find("\n---", 4)
    if end < 0:
        return None
    fields, key = {}, None
    for line in text[4:end].splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if line.startswith((" ", "\t")) and line.strip().startswith("- ") and key:
            fields.setdefault(key, [])
            if isinstance(fields[key], list):
                fields[key].append(unquote(line.strip()[2:]))
            continue
        if ":" in line:
            key, value = (part.strip() for part in line.split(":", 1))
            if value.startswith("[") and value.endswith("]"):
                fields[key] = [unquote(item) for item in value[1:-1].split(",") if item.strip()]
            else:
                fields[key] = unquote(value) if value else []
    return fields


def unquote(value):
    value = value.strip()
    return value[1:-1] if len(value) > 1 and value[0] == value[-1] and value[0] in "'\"" else value


def glob_pattern(glob):
    pattern, i = "", 0
    while i < len(glob):
        if glob.startswith("**/", i):
            pattern, i = pattern + "(?:.*/)?", i + 3
        elif glob.startswith("**", i):
            pattern, i = pattern + ".*", i + 2
        elif glob[i] == "*":
            pattern, i = pattern + "[^/]*", i + 1
        elif glob[i] == "?":
            pattern, i = pattern + "[^/]", i + 1
        else:
            pattern, i = pattern + re.escape(glob[i]), i + 1
    return re.compile(pattern + "$")


def covered_by(fields, files):
    patterns = [glob_pattern(glob) for glob in (fields or {}).get("paths", []) if isinstance(glob, str)]
    return [path for path in files if any(p.match(path) for p in patterns)]


def check_frontmatter(docs, files):
    errors = []
    for path, fields in docs.items():
        if fields is None:
            errors.append(f"{path} has no frontmatter. It starts with --- and the keys {', '.join(REQUIRED)}.")
            continue
        missing = [key for key in REQUIRED if key not in fields]
        if missing:
            errors.append(f"{path} lacks {', '.join(missing)} in its frontmatter.")
            continue
        if fields["name"] != Path(path).stem:
            errors.append(f"{path}: name is \"{fields['name']}\" but should be the file's name, \"{Path(path).stem}\".")
        if not isinstance(fields["description"], str) or len(fields["description"]) < 30:
            errors.append(f"{path}: the description should say in a sentence what it says and when to read it.")
        if fields["context"] != "development":
            errors.append(f"{path}: context is \"{fields['context']}\"; documents in {DOCS} are for development.")
        # Claude Code loads a rule without paths into every session, which is what CLAUDE.md is for.
        if not isinstance(fields["paths"], list) or not fields["paths"]:
            errors.append(f"{path}: paths should list the files it explains; without them it loads into every session.")
        else:
            for glob in fields["paths"]:
                if not covered_by({"paths": [glob]}, files):
                    errors.append(f"{path}: paths has \"{glob}\", which matches no file. Is the document out of date?")
        try:
            if date.fromisoformat(str(fields["updated"])) > date.today():
                errors.append(f"{path}: updated is in the future.")
        except ValueError:
            errors.append(f"{path}: updated should be a date such as {date.today().isoformat()}.")
    return errors


def check_lessons():
    fields = read_frontmatter(LESSONS) if (ROOT / LESSONS).exists() else None
    if fields is None:
        return [f"{LESSONS} is missing, or has no frontmatter."]
    missing = [key for key in REQUIRED if key != "paths" and key not in fields]
    return [f"{LESSONS} lacks {', '.join(missing)} in its frontmatter."] if missing else []


def check_user_docs(files):
    """The documents for people in docs/: what each is, and that a reader starting at docs/README.md can find it."""
    errors, pages = [], [p for p in files if p.startswith(USER_DOCS) and p.endswith(".md")]
    for path in pages:
        fields = read_frontmatter(path)
        if fields is None:
            errors.append(f"{path} has no frontmatter. It starts with --- and the keys {', '.join(USER_REQUIRED)}.")
            continue
        missing = [key for key in USER_REQUIRED + (DEVICE_REQUIRED if fields.get("kind") == "device" else []) if key not in fields]
        if missing:
            errors.append(f"{path} lacks {', '.join(missing)} in its frontmatter.")
            continue
        for key, allowed in (("section", SECTIONS), ("kind", KINDS), ("status", STATUSES)):
            if fields[key] not in allowed:
                errors.append(f"{path}: {key} is \"{fields[key]}\"; it is one of {', '.join(allowed)} (see {USER_DOCS_INDEX}).")
        if fields.get("kind") == "device" and fields.get("device_type") not in DEVICE_TYPES:
            errors.append(f"{path}: device_type is one of {', '.join(DEVICE_TYPES)}.")
        if not isinstance(fields["tags"], list) or not fields["tags"]:
            errors.append(f"{path}: tags should be a list such as [delay, midi-clock].")
        if not isinstance(fields["description"], str) or len(fields["description"]) < 30:
            errors.append(f"{path}: the description should say in a sentence what it covers and when to read it.")
        try:
            date.fromisoformat(str(fields["updated"]))
        except ValueError:
            errors.append(f"{path}: updated should be a date such as {date.today().isoformat()}.")
    seen, queue = {USER_DOCS_INDEX}, [USER_DOCS_INDEX] if USER_DOCS_INDEX in files else []
    while queue:
        found, _ = links_in(queue.pop())
        for target in found:
            if target.startswith(USER_DOCS) and target.endswith(".md") and target not in seen:
                seen.add(target)
                queue.append(target)
    errors += [f"{path} cannot be reached from {USER_DOCS_INDEX} by following links." for path in pages if path not in seen]
    return errors


def check_skills_and_agents(files):
    errors = []
    for path in files:
        if path.startswith(SKILLS) and path.endswith("/SKILL.md"):
            expected = Path(path).parent.name
        elif path.startswith(AGENTS) and path.endswith(".md"):
            expected = Path(path).stem
        else:
            continue
        fields = read_frontmatter(path) or {}
        if fields.get("name") != expected:
            errors.append(f"{path}: its frontmatter needs name: {expected}")
        if not fields.get("description"):
            errors.append(f"{path}: its frontmatter needs a description, which is how Claude Code decides to use it.")
    return errors


def check_yaml(files):
    """Claude Code reads this frontmatter with a real YAML parser, which stops at an unquoted ": " or " #" inside a value."""
    errors = []
    for path in files:
        if not (path.endswith(".md") and path.startswith((".claude/", USER_DOCS))):
            continue
        text = (ROOT / path).read_text(encoding="utf-8")
        end = text.find("\n---", 4) if text.startswith("---\n") else -1
        for line in text[4:end].splitlines() if end > 0 else []:
            if ":" not in line or line.startswith((" ", "\t", "#")):
                continue
            value = line.split(":", 1)[1].strip()
            if value[:1] not in "'\"" and (": " in value or " #" in value):
                errors.append(f"{path}: the value of \"{line.split(':', 1)[0]}\" holds \": \" or \" #\"; reword it or put it in quotes.")
    return errors


def check_play(files):
    """What lives under play/ is installed in the player's folder under the names Claude Code loads; here it must not have them,
    or developing agents would load a playing agent's instructions."""
    return [f"{path}: nothing under {PLAY} may be named CLAUDE.md or .claude (see .claude/rules/contexts.md)."
            for path in files if path.startswith(PLAY) and ("/.claude/" in f"/{path}" or Path(path).name == CLAUDE_MD)]


def links_in(path):
    """The repository files a markdown file links to, as paths from the root, with the links that lead nowhere."""
    text = FENCE.sub("", (ROOT / path).read_text(encoding="utf-8"))
    found, broken = [], []
    for target in LINK.findall(text):
        if re.match(r"^[a-z][a-z0-9+.-]*:", target, re.IGNORECASE) or target.startswith("#"):
            continue
        target = target.split("#", 1)[0].split("?", 1)[0]
        resolved = (ROOT / target.lstrip("/")) if target.startswith("/") else (ROOT / path).parent / target
        resolved = resolved.resolve()
        if not resolved.exists():
            broken.append(target)
        else:
            try:
                found.append(resolved.relative_to(ROOT).as_posix())
            except ValueError:
                broken.append(target)
    return found, broken


def check_links(files):
    errors = []
    for path in (p for p in files if p.endswith(".md")):
        found, broken = links_in(path)
        errors += [f"{path} links to {target}, which does not exist." for target in broken]
        # What players' agents read is installed outside the repository, so it may not lean on anything outside play/.
        if path.startswith(PLAY):
            errors += [f"{path} links to {target}, outside {PLAY}. Material for interacting agents must stand alone."
                       for target in found if not target.startswith(PLAY)]
    return errors


def check_reachable(files):
    """Progressive disclosure: an agent that starts at CLAUDE.md can find every document, skill and agent by following links."""
    seen, queue = {CLAUDE_MD}, [CLAUDE_MD]
    while queue:
        found, _ = links_in(queue.pop())
        for target in found:
            if target.endswith(".md") and target not in seen:
                seen.add(target)
                queue.append(target)
    wanted = [p for p in files if p.endswith(".md") and (p.startswith((DOCS, SKILLS, AGENTS)) or p == LESSONS)]
    return [f"{path} cannot be reached from {CLAUDE_MD} by following links. Link it from the document it belongs under."
            for path in wanted if path not in seen]


def check_claude_md():
    lines = len((ROOT / CLAUDE_MD).read_text(encoding="utf-8").splitlines())
    if lines > CLAUDE_MD_MAX_LINES:
        return [f"{CLAUDE_MD} has {lines} lines; it is loaded into every session, so it stays at {CLAUDE_MD_MAX_LINES} or fewer. "
                f"Move detail into a document under {DOCS} and link it."]
    return []


def check_covered(docs, files):
    covered = set()
    for fields in docs.values():
        covered.update(covered_by(fields, files))
    return [f"{path} is explained by no document. Add it to the paths of the document that explains it."
            for path in files if path not in covered and not is_agent_doc(path)]


def check_updated(docs, base):
    merge_base = repo.git("merge-base", base, "HEAD")
    if merge_base is None:
        return [f"There is no branch {base} to compare with."]
    changed = set((repo.git("diff", "--name-only", merge_base) or "").splitlines())
    changed |= set((repo.git("ls-files", "--others", "--exclude-standard") or "").splitlines())
    errors = []
    for path, fields in docs.items():
        touched = [p for p in covered_by(fields, sorted(changed)) if not is_agent_doc(p)]
        if touched and path not in changed:
            errors.append(f"{path} covers {', '.join(touched[:4])}{' and more' if len(touched) > 4 else ''}, which changed. "
                          "Check it against the change, correct it, and set updated to today.")
    return errors


def report(docs, files):
    print(f"{'Document':<44} {'Updated':<11} {'Files':>5}  Newest commit to them")
    for path, fields in sorted(docs.items()):
        fields = fields or {}
        covered = [p for p in covered_by(fields, files) if not is_agent_doc(p)]
        newest = repo.git("log", "-1", "--format=%cs", "--", *covered) if covered else None
        updated = str(fields.get("updated", "?"))
        flag = "  <- changed since" if newest and updated < newest else ""
        print(f"{path:<44} {updated:<11} {len(covered):>5}  {newest or '-'}{flag}")


if __name__ == "__main__":
    main()
