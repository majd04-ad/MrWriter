# MrWriter

[![Gitter](https://badges.gitter.im/unruhschuh/MrWriter.svg)](https://gitter.im/unruhschuh/MrWriter?utm_source=badge&utm_medium=badge&utm_campaign=pr-badge&utm_content=badge) [![Build Status](https://github.com/majd04-ad/MrWriter/actions/workflows/build.yml/badge.svg)](https://github.com/majd04-ad/MrWriter/actions/workflows/build.yml)

## About

Notetaking and blackboard replacement application. Inspired by Xournal. Written in C++/Qt for Linux / Windows / Mac.

See the [project homepage](http://unruhschuh.github.io/MrWriter/) for more informations and screenshots.

[Release stats](https://tooomm.github.io/github-release-stats/?username=unruhschuh&repository=MrWriter)

## Build

### Requirements

* CMake 3.16 or newer
* A C++20 compiler (GCC, Clang, Apple Clang or MSVC 2022)
* Qt 6 with the Widgets, Gui, Core, Xml, PrintSupport, Concurrent and Test modules (all part of Qt Base)
* zlib

Get the sources:

```sh
git clone https://github.com/majd04-ad/MrWriter.git
cd MrWriter
```

### Linux

Install the dependencies, for example:

* Arch Linux: `sudo pacman -S --needed base-devel cmake ninja qt6-base zlib`
* Debian / Ubuntu: `sudo apt install build-essential cmake ninja-build qt6-base-dev libgl-dev zlib1g-dev`

Then build and run:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bin/MrWriter
```

### macOS

Install Qt 6 with the [Qt online installer](https://www.qt.io/download-qt-installer) or with Homebrew (`brew install qt cmake ninja`), then:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.y/macos
cmake --build build
open build/bin/MrWriter.app
```

With Homebrew's Qt, use `-DCMAKE_PREFIX_PATH="$(brew --prefix qt)"`.

### Windows

Install Qt 6 for MSVC 2022 (64-bit) with the [Qt online installer](https://www.qt.io/download-qt-installer), and zlib with [vcpkg](https://vcpkg.io) (`vcpkg install zlib:x64-windows`).
Then, in a Developer PowerShell for Visual Studio 2022:

```powershell
cmake -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.x.y\msvc2022_64 -DCMAKE_TOOLCHAIN_FILE=C:\path\to\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
build\bin\Release\MrWriter.exe
```

### Tests

```sh
ctest --test-dir build --output-on-failure
```

With the Visual Studio generator, add `-C Release`.

## Continuous integration

Every push and pull request is built and tested on Linux, macOS and Windows by GitHub Actions (`.github/workflows/build.yml`).
The CI does not publish binaries; see [`documentation/Release_Howto.md`](documentation/Release_Howto.md) for packaging.
