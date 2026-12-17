---
name: building
description: How CygnusX2 is built and tested, from the presets to the script, and what a build costs in time and disk. Read before changing the build, and when a build fails.
context: development
paths:
  - "CMakeLists.txt"
  - "CMakePresets.json"
  - "cmake/**"
  - "scripts/build.py"
  - "scripts/repo.py"
  - ".vscode/**"
  - ".gitignore"
  - ".gitattributes"
updated: 2026-12-17
---

# Building and testing

| Command | Does |
|---|---|
| `python scripts/build.py` | Debug: build, then run every test |
| `python scripts/build.py release` | Release, the app players get: build, then run every test |
| `python scripts/build.py release run` | build Release, then start it |
| `ctest --test-dir build/windows-release -R <words>` | after a build: only the tests whose names match |

The presets in `CMakePresets.json` work without the script, in a Developer PowerShell or VS Code's CMake Tools. The script
adds what agents and a small laptop need:

- it finds Visual Studio's compiler from any terminal;
- it builds at low priority, so the computer stays usable;
- it puts a running copy of the app aside, so the build can replace it;
- in a worktree it reads JUCE and Catch2 from the main checkout (see [worktrees](worktrees.md));
- it records every run in `build/telemetry/builds.jsonl` (see [logging and telemetry](logging-and-telemetry.md)).

## What a build is made of

- **Presets** `windows-debug` and `windows-release`: Ninja and MSVC, into `build/<preset>`. Only Windows for the beta.
- **Dependencies** (`cmake/Dependencies.cmake`): JUCE 9.0.7 and Catch2 3.16.1 at their release tags, fetched once into
  `build/deps` and read from there by every build folder.
- **Our libraries**: `cygnus_core` and `cygnus_engine` (no JUCE), `cygnus_files`, `cygnus_io` and `cygnus_agent` (with JUCE),
  and the app. The tests link core, engine, files and agent; nothing in them opens a device, and one listens on 127.0.0.1.
- **JUCE compiled once** (`cmake/Juce.cmake`) into `cygnus_juce_modules`. Our code links `cygnus_juce`, whose headers count
  as system headers. Only the modules the app uses are listed: the window, audio devices and MIDI, and the settings page for
  them. ASIO is on, on Windows, from the SDK JUCE carries, under its GPLv3 option.
- **Warnings** (`cmake/Flags.cmake`): `cygnus_strict(<target>)` on each of our targets: /W4 and /WX, or -Wall -Wextra
  -Wpedantic -Werror. `CYGNUS_WARNINGS_AS_ERRORS=OFF` turns errors back into warnings for someone with a newer compiler.
- **Version** (`cmake/BuildInfo.cmake`): written at every build, with the commit. See [code layout](code-layout.md).
- **What git ignores** (`.gitignore`): `build/`, editors' folders, and each developer's own Claude Code files:
  `.claude/settings.local.json`, `.claude/worktrees/` and `.claude/.local/` (the session notes).
- **The C++ runtime is inside the exe** (`CMAKE_MSVC_RUNTIME_LIBRARY`), so it runs on any 64-bit Windows with nothing to install.
- **Tests** in ctest: the Catch2 tests of the core, `app_starts` (opens the window for half a second with `--smoke-test`),
  and `agent_docs` (`scripts/check_docs.py`, when CMake finds Python).

## Time and disk

Measured 2026-12-17 on the laptop, with JUCE already in `build/deps`:

| | Time | Disk |
|---|---|---|
| First Debug build | 1 min 15 s | `build/windows-debug`: 821 MB |
| First Release build | 1 min 45 s, 31 s of it configuring JUCE's helper | `build/windows-release`: 265 MB |
| JUCE and Catch2 | fetched once | `build/deps`: 232 MB |
| A build with nothing changed | a few seconds | |
| A worktree's first Release build, 2026-12-17 | 37 s configuring, 68 s building | |
| The same with JUCE's audio modules, 2026-12-17 | 33 s configuring, 87 s building | |

`build/telemetry/builds.jsonl` has the times of every build since; prefer it to this table when they differ.

## When something fails

- **The compiler is not found:** build through the script, or in a Developer PowerShell for VS 2022.
- **A warning stops the build:** fix it in our code. If it must be silenced, write the reason next to it.
- **`app_starts` fails:** the window did not show within half a second. On CI, the runner needs a desktop session.
- **The linker cannot write CygnusX2.exe:** something other than the app holds it open. The script handles the app itself.
- **CMake says the cache was made elsewhere:** the build folder came from another checkout. Delete that `build/<preset>`.
