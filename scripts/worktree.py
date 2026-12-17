#!/usr/bin/env python3
"""Make, list and remove git worktrees of CygnusX2, so agents can work side by side without filling a small disk.
See .claude/rules/worktrees.md.

    python scripts/worktree.py new <name> [--from <ref>]  a worktree in .claude/worktrees/<name>, on a new branch <name>,
                                                          from main unless --from says otherwise
    python scripts/worktree.py status                     every worktree: its branch, changes, whether main has it, its
                                                          size and when it was last used; and the free disk
    python scripts/worktree.py remove <name> [--force]    the worktree and everything built in it, and its branch if main
                                                          has all of it. --force also throws away uncommitted changes
    python scripts/worktree.py clear-build [<name>]       only the build folder, of the worktree you are in or the one named
    python scripts/worktree.py clean [--builds] [--yes]   every worktree that is safe to remove, and with --builds every
                                                          build folder. Without --yes it only lists them: ask the person first
"""

import argparse
import os
import re
import shutil
import stat
import sys
import time
from pathlib import Path

import repo

LOW_DISK = 15 * 1024**3      # below this much free, say so at the start of every session
RECENT = 2 * 3600            # a worktree used in the last two hours may belong to an agent at work; clean leaves it
MAIN_BRANCH = "main"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    new_parser = commands.add_parser("new")
    new_parser.add_argument("name")
    new_parser.add_argument("--from", dest="base", default=MAIN_BRANCH)
    status_parser = commands.add_parser("status")
    status_parser.add_argument("--brief", action="store_true", help="say nothing unless there are worktrees or the disk is low")
    remove_parser = commands.add_parser("remove")
    remove_parser.add_argument("name")
    remove_parser.add_argument("--force", action="store_true")
    clear_parser = commands.add_parser("clear-build")
    clear_parser.add_argument("name", nargs="?")
    clean_parser = commands.add_parser("clean")
    clean_parser.add_argument("--builds", action="store_true")
    clean_parser.add_argument("--yes", action="store_true")
    args = parser.parse_args()

    if args.command == "status" and args.brief:
        # Run by a hook at the start of every session: it must never fail or hold the session up.
        try:
            status(brief=True)
        except Exception:
            pass
        return
    {"new": lambda: new(args.name, args.base),
     "status": lambda: status(brief=False),
     "remove": lambda: remove(find(args.name), args.force),
     "clear-build": lambda: clear_build(args.name),
     "clean": lambda: clean(args.builds, args.yes)}[args.command]()


# What there is.

def worktrees():
    """Every worktree, the main checkout first, as dictionaries with path, branch, head and locked."""
    listed = repo.git("worktree", "list", "--porcelain", cwd=repo.main_checkout()) or ""
    trees, tree = [], None
    for line in listed.splitlines() + [""]:
        if line.startswith("worktree "):
            tree = {"path": Path(line[9:]), "branch": None, "head": None, "locked": False}
        elif tree is not None and line.startswith("HEAD "):
            tree["head"] = line[5:]
        elif tree is not None and line.startswith("branch "):
            tree["branch"] = line[7:].removeprefix("refs/heads/")
        elif tree is not None and line.startswith("locked"):
            tree["locked"] = True
        elif not line and tree is not None:
            trees.append(tree)
            tree = None
    return trees


def others():
    return worktrees()[1:]


def find(name):
    for tree in others():
        if tree["path"].name == name or tree["path"].resolve() == Path(name).resolve():
            return tree
    sys.exit(f"There is no worktree called {name}. `python scripts/worktree.py status` lists them.")


def has_changes(tree):
    return bool(repo.git("status", "--porcelain", cwd=tree["path"]))


def in_main(tree):
    """Whether main already has every commit of this worktree. A branch merged by squashing does not count: its commits
    are not in main, only their sum."""
    return bool(tree["head"]) and repo.git("merge-base", "--is-ancestor", tree["head"], MAIN_BRANCH) is not None


def commits_ahead(tree):
    count = repo.git("rev-list", "--count", f"{MAIN_BRANCH}..{tree['head']}") if tree["head"] else None
    return int(count) if count and count.isdigit() else 0


def last_used(tree):
    """When git or a build last touched the worktree, in seconds since the epoch."""
    gitdir = repo.git("rev-parse", "--absolute-git-dir", cwd=tree["path"])
    candidates = [tree["path"], tree["path"] / "build"]
    if gitdir:
        candidates += [Path(gitdir) / "index", Path(gitdir) / "HEAD"]
    return max((p.stat().st_mtime for p in candidates if p.exists()), default=0)


def size(path):
    """Bytes on disk under path, not following links or junctions."""
    total, folders = 0, [Path(path)]
    while folders:
        try:
            entries = list(os.scandir(folders.pop()))
        except OSError:
            continue
        for entry in entries:
            try:
                if entry.is_symlink() or getattr(entry, "is_junction", lambda: False)():
                    continue
                if entry.is_dir():
                    folders.append(Path(entry.path))
                else:
                    total += entry.stat().st_size
            except OSError:
                pass
    return total


def free_disk():
    return shutil.disk_usage(repo.main_checkout()).free


def human(count):
    return f"{count / 1024**3:.1f} GB" if count >= 1024**3 else f"{count / 1024**2:.0f} MB"


def inside(path):
    try:
        Path.cwd().resolve().relative_to(Path(path).resolve())
        return True
    except ValueError:
        return False


# What can be done.

def new(name, base):
    if not re.fullmatch(r"[a-z0-9][a-z0-9._-]*", name):
        sys.exit("A worktree's name is lower case letters, digits, dots, dashes and underscores, such as app-log.")
    main_checkout = repo.main_checkout()
    path = main_checkout / ".claude" / "worktrees" / name
    if path.exists():
        sys.exit(f"{path} exists already.")
    if free_disk() < LOW_DISK:
        print(f"Only {human(free_disk())} free. A worktree with a build takes about 1 GB: see `python scripts/worktree.py status`.")
    if repo.git("worktree", "add", "-b", name, str(path), base, cwd=main_checkout) is None:
        sys.exit(f"git could not make the worktree. Does the branch {name} exist already, or is there no {base}?")
    repo.record("worktrees", {"action": "new", "name": name, "base": base})
    print(f"Made {path}, on the new branch {name} from {base}.\n"
          f"Build in it with `python scripts/build.py release`, which is smaller than Debug.\n"
          f"When you are done: `python scripts/worktree.py remove {name}` from outside it.")


def status(brief):
    trees, free = others(), free_disk()
    if brief and not trees and free >= LOW_DISK:
        return
    now = time.time()
    lines = []
    for tree in trees:
        notes = []
        if has_changes(tree):
            notes.append("uncommitted changes")
        ahead = commits_ahead(tree)
        notes.append("main has all of it" if in_main(tree) else f"{ahead} commit(s) not in main")
        if tree["locked"]:
            notes.append("locked")
        build = tree["path"] / "build"
        built = f", build {human(size(build))}" if build.exists() else ""
        hours = (now - last_used(tree)) / 3600
        lines.append(f"  {tree['path'].name}: branch {tree['branch'] or 'detached'}, {', '.join(notes)}; "
                     f"{human(size(tree['path']))}{built}; used {hours:.0f} h ago")
    if trees:
        print(f"Worktrees of CygnusX2 besides the main checkout ({len(trees)}). Remove yours when you are done "
              "(`python scripts/worktree.py remove <name>`); ask the person before removing anyone else's.")
        print("\n".join(lines))
    else:
        print("No worktrees besides the main checkout.")
    print(f"Free disk: {human(free)}{'. That is low: clean up before you build.' if free < LOW_DISK else '.'}")


def remove(tree, force):
    path = tree["path"]
    if inside(path):
        sys.exit(f"You are inside {path}. Move out of it first, for example to {repo.main_checkout()}.")
    if tree["locked"]:
        sys.exit(f"{path.name} is locked, probably by a running Claude Code session. Leave it, or ask the person.")
    if has_changes(tree) and not force:
        sys.exit(f"{path.name} has uncommitted changes. Commit them, or add --force to throw them away.")
    freed = size(path)
    if repo.git("worktree", "remove", "--force", str(path), cwd=repo.main_checkout()) is None:
        sys.exit(f"git could not remove {path}. A program may be running from it, such as its CygnusX2.exe: close it and try again.")
    repo.git("worktree", "prune", cwd=repo.main_checkout())

    branch, kept = tree["branch"], ""
    if branch and in_main(tree):
        repo.git("branch", "-D", branch, cwd=repo.main_checkout())
    elif branch:
        kept = (f" Its branch {branch} is kept: it has {commits_ahead(tree)} commit(s) not in main. If they reached main by a "
                f"squash merge, delete it with `git branch -D {branch}`.")
    repo.record("worktrees", {"action": "remove", "name": path.name, "freed_mb": round(freed / 1024**2), "branch_kept": bool(kept)})
    print(f"Removed {path.name} and freed {human(freed)}.{kept} Free disk: {human(free_disk())}.")


def clear_build(name):
    if name:
        path = find(name)["path"]
    elif repo.in_worktree():
        path = repo.ROOT
    else:
        sys.exit("This is the main checkout: its build folder belongs to the person. Name a worktree to clear.")
    build = path / "build"
    if not build.exists():
        print(f"{path.name} has no build folder.")
        return
    freed = size(build)
    shutil.rmtree(build, onexc=make_writable_and_retry)
    repo.record("worktrees", {"action": "clear-build", "name": path.name, "freed_mb": round(freed / 1024**2)})
    print(f"Deleted the build folder of {path.name} and freed {human(freed)}. Free disk: {human(free_disk())}.")


def make_writable_and_retry(function, path, _):
    os.chmod(path, stat.S_IWRITE)
    function(path)


def clean(builds, yes):
    now, removable, clearable = time.time(), [], []
    for tree in others():
        if tree["locked"] or inside(tree["path"]) or now - last_used(tree) < RECENT:
            continue
        if not has_changes(tree) and in_main(tree):
            removable.append(tree)
        elif builds and (tree["path"] / "build").exists():
            clearable.append(tree)
    if not removable and not clearable:
        print("Nothing to clean: every other worktree has work main lacks, or was used in the last two hours.")
        return
    total = sum(size(t["path"]) for t in removable) + sum(size(t["path"] / "build") for t in clearable)
    if not yes:
        for tree in removable:
            print(f"  would remove {tree['path'].name}: main has all of it, and it has no changes")
        for tree in clearable:
            print(f"  would delete the build folder of {tree['path'].name}")
        print(f"That frees about {human(total)}. Other agents may still need these: ask the person, then add --yes.")
        return
    for tree in removable:
        remove(tree, force=False)
    for tree in clearable:
        clear_build(tree["path"].name)


if __name__ == "__main__":
    main()
