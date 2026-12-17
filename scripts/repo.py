"""What the scripts share: the repository, its main checkout, and the telemetry of the way CygnusX2 is made."""

import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Each telemetry file keeps only its newest lines, so it never grows without bound on a small disk.
TELEMETRY_LINES = 2000


def git(*args, cwd=ROOT):
    """git's output, stripped, or None when git fails or this is not a git checkout."""
    try:
        result = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    except FileNotFoundError:
        return None
    return result.stdout.strip() if result.returncode == 0 else None


def main_checkout():
    """The main checkout, also when this runs in a worktree of it."""
    common = git("rev-parse", "--path-format=absolute", "--git-common-dir")
    return Path(common).parent if common else ROOT


def in_worktree():
    return main_checkout() != ROOT


def record(kind, entry):
    """Adds one line to build/telemetry/<kind>.jsonl in the main checkout, where agents that review how CygnusX2 is made
    read it (see .claude/docs/logging-and-telemetry.md). Worktrees write there too, so nothing is lost when one is removed."""
    folder = main_checkout() / "build" / "telemetry"
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"{kind}.jsonl"
    line = json.dumps({"time": datetime.now(timezone.utc).isoformat(timespec="seconds"), **entry})
    lines = path.read_text(encoding="utf-8").splitlines() if path.exists() else []
    lines = (lines + [line])[-TELEMETRY_LINES:]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
