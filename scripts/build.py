#!/usr/bin/env python3
"""Build CygnusX2, run its tests, or start it.

    python scripts/build.py                build Debug, then run the tests
    python scripts/build.py release        build Release, the app players get, then run the tests
    python scripts/build.py run            build Debug, then start it
    python scripts/build.py release run    build Release, then start it

This only adds conveniences to the presets in CMakePresets.json, which work without it:
  - it finds Visual Studio's compiler, so it works from any terminal, not only a Developer PowerShell;
  - it builds at low priority, so the computer stays usable while it builds;
  - it puts a running copy of the app aside, so the build can write the new one;
  - in a git worktree it reads JUCE and Catch2 from the main checkout instead of downloading them again.
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
import time
import xml.etree.ElementTree as ElementTree
from pathlib import Path

import repo

ROOT = repo.ROOT
WINDOWS = os.name == "nt"
BELOW_NORMAL_PRIORITY_CLASS = 0x00004000
NORMAL_PRIORITY_CLASS = 0x00000020
DETACHED_PROCESS = 0x00000008


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("words", nargs="*", choices=["release", "run"], metavar="release|run",
                        help="release: build Release instead of Debug. run: start the app instead of running the tests")
    parser.add_argument("--jobs", type=int, help="how many files to compile at once (default: one per processor)")
    args = parser.parse_args()

    if not WINDOWS:
        sys.exit("Only Windows has presets so far. macOS and Linux come after the beta.")

    config = "Release" if "release" in args.words else "Debug"
    preset = f"windows-{config.lower()}"
    env = msvc_environment()
    cmake = find_tool("cmake", env)
    build_dir = ROOT / "build" / preset
    app = build_dir / "src" / "app" / "CygnusX2_artefacts" / config / "CygnusX2.exe"
    steps = Steps(preset, args.words, env)

    if not (build_dir / "CMakeCache.txt").exists():
        configure = [cmake, "--preset", preset]
        if repo.in_worktree():
            # JUCE and Catch2 from the main checkout, rather than downloading them again.
            configure.append(f"-DCYGNUS_DEPS_DIR={repo.main_checkout() / 'build' / 'deps'}")
        steps.run("configure", configure)

    put_aside_if_running(app)
    build = [cmake, "--build", "--preset", preset]
    if args.jobs:
        build += ["--parallel", str(args.jobs)]
    steps.run("build", build)

    if "run" in args.words:
        # At normal priority: the app is not part of the build, and later it plays sound.
        subprocess.Popen([str(app)], cwd=app.parent, creationflags=NORMAL_PRIORITY_CLASS | DETACHED_PROCESS)
        steps.finish("started")
        print(f"Started {relative(app)}")
    else:
        steps.run("test", [find_tool("ctest", env), "--preset", preset, "--output-junit", str(build_dir / "test-results.xml")])
        steps.finish("passed")
        print(f"\nThe app: {relative(app)}")


class Steps:
    """Runs the steps of a build at below-normal priority, which the compiler and linker they start inherit, and records the
    run in build/telemetry/builds.jsonl for agents that review how CygnusX2 is made (.claude/rules/logging-and-telemetry.md)."""

    def __init__(self, preset, words, env):
        self.env = env
        self.preset = preset
        self.entry = {"preset": preset, "words": words, "commit": repo.git("rev-parse", "--short=7", "HEAD"),
                      "changed": bool(repo.git("status", "--porcelain")), "worktree": repo.in_worktree(), "seconds": {}}

    def run(self, name, command):
        print(">", " ".join(str(part) for part in command), flush=True)
        started = time.monotonic()
        result = subprocess.run([str(part) for part in command], cwd=ROOT, env=self.env,
                                creationflags=BELOW_NORMAL_PRIORITY_CLASS)
        self.entry["seconds"][name] = round(time.monotonic() - started, 1)
        if name == "test":
            self.entry.update(test_results(ROOT / "build" / self.preset / "test-results.xml"))
        if result.returncode != 0:
            self.finish(f"{name} failed")
            sys.exit(result.returncode)

    def finish(self, result):
        self.entry["result"] = result
        try:
            repo.record("builds", self.entry)
        except OSError as error:
            print(f"(The build's telemetry was not written: {error})")


def test_results(path):
    """How many tests ran, which failed, and the slowest, from ctest's JUnit file."""
    try:
        cases = list(ElementTree.parse(path).getroot().iter("testcase"))
    except (OSError, ElementTree.ParseError):
        return {}
    failed = [case.get("name") for case in cases if case.find("failure") is not None or case.get("status") == "fail"]
    slowest = sorted(cases, key=lambda case: float(case.get("time") or 0), reverse=True)[:3]
    return {"tests": len(cases), "failed_tests": failed,
            "slowest_tests": {case.get("name"): round(float(case.get("time") or 0), 2) for case in slowest}}


def msvc_environment():
    """The environment of a Developer PowerShell for Visual Studio, kept in build/ so that finding it costs nothing next time."""
    if shutil.which("cl"):
        return dict(os.environ)

    vswhere = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
    if not vswhere.exists():
        sys.exit("Visual Studio 2022 or its Build Tools are needed, with \"Desktop development with C++\". See README.md.")
    install = subprocess.run([str(vswhere), "-latest", "-products", "*",
                              "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                              "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
    if not install:
        sys.exit("Visual Studio has no C++ compiler. Add \"Desktop development with C++\" in the Visual Studio Installer.")
    vcvars = Path(install) / "VC" / "Auxiliary" / "Build" / "vcvarsall.bat"

    cache = ROOT / "build" / "msvc-environment.json"
    key = f"{vcvars}|{vcvars.stat().st_mtime}|{os.environ.get('PATH', '')}"
    if cache.exists():
        saved = json.loads(cache.read_text(encoding="utf-8"))
        if saved.get("key") == key:
            return saved["environment"]

    output = subprocess.run(f'cmd /s /c ""{vcvars}" x64 >nul && set"', capture_output=True, text=True).stdout
    environment = dict(line.split("=", 1) for line in output.splitlines() if "=" in line)
    if "VCToolsInstallDir" not in environment:
        sys.exit(f"Could not set up Visual Studio's compiler with {vcvars}")
    cache.parent.mkdir(parents=True, exist_ok=True)
    cache.write_text(json.dumps({"key": key, "environment": environment}), encoding="utf-8")
    return environment


def find_tool(name, env):
    """The tool on the person's own PATH first, so a build folder is always configured by the same CMake as in their
    editor; Visual Studio's own copy otherwise."""
    found = shutil.which(name) or shutil.which(name, path=env.get("PATH") or env.get("Path"))
    if not found:
        sys.exit(f"{name} was not found. Install CMake 3.25 or newer, or the C++ CMake tools of Visual Studio.")
    return found


def put_aside_if_running(app):
    """Windows will not let the build overwrite a program that is running, but it does let it be renamed."""
    for old in app.parent.glob("CygnusX2.*.aside"):
        try:
            old.unlink()
        except PermissionError:
            pass  # still running
    if app.exists() and is_running(app):
        aside = app.with_name(f"CygnusX2.{int(time.time())}.aside")
        app.rename(aside)
        print(f"CygnusX2 is running, so its program was put aside as {aside.name}. Close it before starting the new one.")


def is_running(program):
    try:
        with open(program, "r+b"):
            return False
    except PermissionError:
        return True


def relative(path):
    try:
        return path.relative_to(ROOT)
    except ValueError:
        return path


if __name__ == "__main__":
    main()
