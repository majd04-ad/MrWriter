# 5. License headers

- Status: Accepted
- Date: 2026-12-04

## Context

Upstream ships the GPLv3 text in `LICENSE`, but no source file had a
license or copyright header, and upstream never names a license version.
Under section 14 of the GPLv3, a program that names no version may be used
under any version, and this fork uses GPL-3.0-or-later.

## Decision

- Every C++ source file starts with two SPDX lines (the REUSE convention,
  which KDE also uses):
  - `SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors`
  - `SPDX-License-Identifier: GPL-3.0-or-later`
- Upstream copyright lines are never changed. New files carry their own
  author's copyright line. When a file is substantially rewritten, a new
  copyright line goes above the upstream one.
- The full license text stays in `LICENSE`.

## Code copied from Stack Overflow and the Qt forum

Upstream contained code copied from posts that were licensed CC BY-SA 3.0
(Stack Overflow, 2012 and 2014) or carried no license at all (Qt forum,
2014). Neither is compatible with the GPL. All of it has been removed:

- `src/tictoc.h`, a timing helper from Stack Overflow answer 13485583, was
  unused and is deleted.
- The `BUILD` macro in `src/version.h`, from a Qt forum post, was only used
  by commented-out code and is deleted.
- `src/qcompressor.h` and `src/qcompressor.cpp`, a gzip helper from Stack
  Overflow answer 24949005, are replaced by original code in `src/gzip.h`
  and `src/gzip.cpp`. A comparison of the old and new code showed
  byte-identical output and the same results for valid and invalid input.

`src/version.h` still credits Stack Overflow answer 13341571 for an idea.
What remains in that file is plain version `#define`s, which are not
copyrightable.

New code taken from elsewhere must come under a GPL-compatible license and
name its source.
