# AsisNilai

AsisNilai is a desktop application for managing and tracking student group
consultation sessions. It is written in C++17 with wxWidgets, works fully
offline, and is available for Windows only (for now). It was developed by
hippocampa with the assistance of an AI coding agent (OpenCode, GLM).

## Features

- Students identified by their NIM (student ID) with duplicate checking;
  group IDs (G01, G02, ...) and session IDs are assigned automatically
- Batch import of students and groups from pasted text or a text file
- Multi-select lists with batch delete, context menus, and keyboard
  shortcuts (Ctrl-F search focus, Ins, Del)
- A student belongs to at most one group; renames and deletions keep all
  references consistent
- Consultation sessions with timestamp, online or offline mode, and
  individual grades per group member
- Chronological consultation history with date-range and mode filtering
- Automatic grade recapitulation per student and per group
- All data stored in a single `.asnl` binary file with signature, format
  version, and checksum
- Standalone, print-friendly HTML report export
- Double-click `.asnl` files to open them: the installer registers the
  file association automatically, and portable users can use
  File > Associate .asnl Files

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

## Releasing

Releases are published manually from a local build:

1. Build and package: `xmake f -m release -y`, then `xmake -y`, then
   `./tools/package.ps1 -Version <version>`
2. Create a GitHub release for the matching `v<version>` tag and attach
   `dist/AsisNilai-Setup.exe` and `dist/AsisNilai-<version>-portable.zip`

The install one-liner always downloads from the latest published release.

A GitHub Actions workflow (`.github/workflows/release.yml`) can build and
publish releases automatically when a `v*` tag is pushed; enable Actions in
the repository settings to use it.
