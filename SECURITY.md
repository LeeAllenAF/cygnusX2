# Security

## Reporting a problem

Report it privately: on the repository's **Security** tab, choose **Report a vulnerability**, or write to
**security@alienfishconsulting.com**. Please do not open a public issue. Say what can happen, and how to make it happen.

One person looks after this project, so an answer can take a few days. A problem that is confirmed gets fixed on `main` and is
credited to you, if you like, once the fix is out.

## What is covered

Only the newest `main` is looked after until v1.0-beta is released. Then the newest release and `main` are covered.

That includes the app, the plugin, anything it serves on the computer (such as a port for agents), and the scripts and tools in
this repository. Problems in JUCE or other libraries go to their makers; tell us too if CygnusX2 is affected.

## Secrets

Keys and tokens come from the environment, never from a file in the repository. Never commit one. GitHub's secret scanning blocks
the common kinds on push.
