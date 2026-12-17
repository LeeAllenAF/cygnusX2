---
name: lessons
description: Short notes from agents about what cost them time or surprised them, for later agents to fold into the documents and tools. Add to it before you finish a change; read it when reviewing the way CygnusX2 is made.
context: development
updated: 2026-12-17
---

# Lessons

Add an entry when something cost you time that a document or a tool could have saved, newest first. Say what happened and
what would have saved the time. Reviewers fold each entry into the right document or tool and then delete it, so this
stays short.

### 2026-12-17: A Debug build folder is 821 MB

Most of it is JUCE's debug information. A worktree with a Debug build costs about 1 GB of a disk that had 24 GB free.
Ideas: compile `cygnus_juce_modules` without debug information in Debug, or let a worktree link the main checkout's
compiled JUCE as junk-synth did.

### 2026-12-17: GitHub's archives crawled

JUCE 9.0.7 as GitHub's generated `.tar.gz` came at a few KB/s and stalled, and a fresh shallow clone was as slow. Fetching
only the difference into a local copy of JUCE 8 took 9 seconds. So `cmake/Dependencies.cmake` fetches by git tag rather than
by archive and hash. Idea: pin by hash once there is a fast source to compute it from, and see how CI fares.
