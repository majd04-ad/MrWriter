<p align="center"><img src="artwork/sources/qink-dark.svg" alt="QInk's icon" width="128"></p>

# QInk

[![Build Status](https://github.com/majd04-ad/qink/actions/workflows/build.yml/badge.svg)](https://github.com/majd04-ad/qink/actions/workflows/build.yml)

> **QInk is based on [MrWriter](https://github.com/unruhschuh/MrWriter) by Thomas Leitz.** It began
> as a fork to modernize MrWriter and was renamed QInk.
>
> **QInk is alpha software:** expect bugs, and keep backups of your documents.

## About

Note-taking and blackboard replacement application. Inspired by Xournal. Written in C++/Qt for Linux / Windows / Mac.

QInk saves its documents as `.qink` files. It opens `.moj` files saved by MrWriter, imports Xournal++
(`.xopp`) and Xournal (`.xoj`) files, and exports Xournal++ files.

## Build

### Requirements

* CMake 3.16 or newer
* A C++20 compiler (GCC, Clang, Apple Clang or MSVC 2022)
* Qt 6 with the Widgets, Gui, Core and Test modules (all part of Qt Base)
* zlib

Get the sources:

```sh
git clone https://github.com/majd04-ad/qink.git
cd qink
```

### Linux

Install the dependencies, for example:

* Arch Linux: `sudo pacman -S --needed base-devel cmake ninja qt6-base zlib`
* Debian / Ubuntu: `sudo apt install build-essential cmake ninja-build qt6-base-dev libgl-dev zlib1g-dev`

Then build and run:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bin/qink
```

### macOS

Install Qt 6 with the [Qt online installer](https://www.qt.io/download-qt-installer) or with Homebrew (`brew install qt cmake ninja`), then:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.y/macos
cmake --build build
open build/bin/QInk.app
```

With Homebrew's Qt, use `-DCMAKE_PREFIX_PATH="$(brew --prefix qt)"`.

### Windows

Install Qt 6 for MSVC 2022 (64-bit) with the [Qt online installer](https://www.qt.io/download-qt-installer), and zlib with [vcpkg](https://vcpkg.io) (`vcpkg install zlib:x64-windows`).
Then, in a Developer PowerShell for Visual Studio 2022:

```powershell
cmake -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.x.y\msvc2022_64 -DCMAKE_TOOLCHAIN_FILE=C:\path\to\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
build\bin\Release\QInk.exe
```

### Tests

```sh
ctest --test-dir build --output-on-failure
```

With the Visual Studio generator, add `-C Release`.

### Debug output

Debug builds can print what QInk does, by category: `qink.document`, `qink.elements`,
`qink.input` and `qink.ui`. It is off by default; turn it on with `QT_LOGGING_RULES`:

```sh
QT_LOGGING_RULES="qink.*.debug=true" ./build/bin/qink
```

Messages go to the terminal only when QInk runs in one. Started another way, for example from
the application menu, it logs to the systemd journal on Linux (`journalctl --user -t qink`);
`QT_FORCE_STDERR_LOGGING=1` sends them to standard error instead.

## Continuous integration

Every push and pull request is built and tested on Linux, macOS and Windows by GitHub Actions (`.github/workflows/build.yml`).
