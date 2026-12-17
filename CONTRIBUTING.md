# Contributing to CygnusX2

CygnusX2 is a workstation for making and performing music, with an AI that plays along. It is being rebuilt from the ground up
for v1.0-beta. While there is little more than a skeleton, the most useful help is ideas and experience: what you would play on
it, what gets in your way in other tools, and what you know about real-time audio. How to build it is in the
[README](README.md#building).

## Before you start

- **A small fix** (a bug, a typo, a test) can go straight to a pull request.
- **Anything bigger**, such as a new instrument, a new page or a change to how work is saved, starts as an issue or a discussion.
  Then we can agree on its shape before you build it.
- **A question, a sound or a set you made** goes in [Discussions](https://github.com/LeeAllenAF/cygnusX2/discussions).
- **Anything that fits nowhere else**: cygnusx2@alienfishconsulting.com.

## Rules that always hold

These keep people's music safe and the sound clean. A pull request that breaks one cannot go in.

- **Saved work keeps loading.** A sound, a set or a song saved with one version opens in every later version and sounds the same.
  A new setting starts as "it was before".
- **The audio thread never waits.** It never allocates memory, takes a lock, touches a file or the network, or logs.
- **A test never opens an audio device, a MIDI port or a window.** It writes only to temporary files. The one exception is the
  test that proves the app starts: it opens the window for half a second.
- **A warning is an error** in our own code. JUCE's and Catch2's warnings are not ours.
- **Nothing is sent to outside gear** that stores or overwrites settings, unless the player asked for it.
- **Every change can be seen working.** It logs and measures what it does, so an agent can tell that it works, and when it
  breaks, with no person watching. Logs and measurements stay on the player's machine unless they choose otherwise.
- **The documents for agents stay true.** A change updates every document in `.claude/` that explains a file it touches, and
  `python scripts/check_docs.py --base main` passes.

## Working with an AI agent

Agents are welcome here: CygnusX2 is built with them, and it is about people and machines making things together.

- **You are the author.** Read what your agent wrote, build it, run the tests and play it before you open the pull request. Be ready
  to explain any line.
- **Say so** in the pull request when an agent wrote much of it.
- **Keep secrets out.** An agent must never write a key or a token into a file. They come from the environment.
- **Point it at [CLAUDE.md](CLAUDE.md).** It and `.claude/` hold what an agent needs to work here: how to build, where the code
  is, how to use a worktree and clean up after it, and what a pull request needs. Other agents can read them too.

## A pull request

- One change, with a title that says what the machine can now do, such as "The mixer shows the peak of each group".
- It builds, and the tests pass.
- The documents say what changed.
- Say what you could not try: real hardware, another system, a DAW.

## Licence

CygnusX2 is under the [GNU Affero General Public License v3.0](LICENSE). By contributing, you agree that your contribution is under it
too.

## Conduct and security

Everyone here follows the [Code of Conduct](CODE_OF_CONDUCT.md). Report a security problem privately, as
[SECURITY.md](SECURITY.md) says, never in a public issue.
