# AsisNilai

AsisNilai is a desktop application for managing and tracking student group
consultation sessions. It is written in C++17 with wxWidgets, works fully
offline, and is available for Windows only (for now). It was developed by
hippocampa with the assistance of an AI coding agent (OpenCode, GLM).

## Features

- Students and groups with unique IDs, search, and full editing
- A student belongs to at most one group; renames and deletions keep all
  references consistent
- Consultation sessions with timestamp, online or offline mode, and
  individual grades per group member
- Chronological consultation history with date-range and mode filtering
- Automatic grade recapitulation per student and per group
- All data stored in a single `.asnl` binary file with signature, format
  version, and checksum
- Standalone, print-friendly HTML report export

## Installation

Windows only (for now). Pick one:

PowerShell one-liner (downloads the latest installer and starts it):

    irm https://raw.githubusercontent.com/hippocampa/asisnilai/main/tools/install.ps1 | iex

Or download `AsisNilai-Setup.exe` from the
[releases page](https://github.com/hippocampa/asisnilai/releases) and run
it. A portable archive (`AsisNilai-*-portable.zip`) is also provided;
extract it anywhere and run `AsisNilai.exe` without installing.

## Building from source

Requires [xmake](https://xmake.io) and a C++17 compiler. The wxWidgets
dependency is downloaded automatically.

    xmake f -m release -y
    xmake
    xmake run AsisNilai

Use release mode; the prebuilt wxWidgets package does not ship debug
libraries.

To build the installer and the portable archive locally, install
[Inno Setup](https://jrsoftware.org/isinfo.php) and run:

    ./tools/package.ps1 -Version 1.0.0

Releases are built automatically: pushing a `v*` tag builds both artifacts
and publishes them to the GitHub releases page via GitHub Actions.
