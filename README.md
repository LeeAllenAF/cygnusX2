# CygnusX2

A live music workstation where a human and an AI play as one: tracks, instruments, clips launched in scenes, a song, a mixer, and
a bandmate you talk to while you play.

Cygnus X-2 is a pair of stars bound in one orbit. Gas flows from one to the other, and the fall makes light that neither star makes
alone. That is the idea here: you and the machine, making together what neither would make by itself.

## Status

**Being rebuilt for v1.0-beta.** CygnusX2 grew out of a workstation one musician built for a studio at home. It is now being
rebuilt from the ground up as an open project. What is here so far plays and records: an engine with a transport, a click,
grids for effects, regions of audio and of notes, clips launched in scenes that take a track over until it goes back to the
song, recording from the interface and from the keys, bouncing a track to audio, two test instruments to try it with, and
a port through which AI agents such as Claude Code read, change, play and listen to a project, from your computer only.
How to try it is in [the manual](docs/using/README.md), which grows with the beta.

The beta is for Windows. macOS and Linux come later, and anyone should be able to build it on all three.

## Building

On Windows 10 or 11 (64-bit) you need:

- **Visual Studio 2022** or its free **Build Tools**, with the workload "Desktop development with C++". It brings the compiler,
  CMake and Ninja.
- **Git**, and **Python 3.12** or newer for the scripts.

The first build downloads JUCE and Catch2 into `build/deps` and compiles JUCE, which takes a few minutes. After that a build
takes seconds.

**From any terminal**, with the script:

```powershell
python scripts/build.py               # Debug: build, then run the tests
python scripts/build.py release       # Release, the app players get: build, then run the tests
python scripts/build.py release run   # build Release, then start it
```

**With CMake itself**, in a "Developer PowerShell for VS 2022", which knows where the compiler is:

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
ctest --preset windows-release
```

The app is then `build\windows-release\src\app\CygnusX2_artefacts\Release\CygnusX2.exe`. It runs on any 64-bit Windows PC as it
is, with nothing to install.

**In VS Code**, install the extensions it recommends (CMake Tools and C/C++), open the folder, and pick a preset in the CMake
panel. CMake Tools finds the compiler by itself.

## Taking part

Ideas, bugs and pull requests are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) says how. Report a security problem as
[SECURITY.md](SECURITY.md) says, never in a public issue. Everyone here follows the [Code of Conduct](CODE_OF_CONDUCT.md).

Questions and things you made go in [Discussions](https://github.com/LeeAllenAF/cygnusX2/discussions). To write to the project:
cygnusx2@alienfishconsulting.com.

## Licence

CygnusX2 is under the [GNU Affero General Public License v3.0](LICENSE).
