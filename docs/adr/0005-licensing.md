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

## Open question: code from Stack Overflow

Three files contain code copied from Stack Overflow answers, and keep their
link to the source:

- `src/qcompressor.h` and `src/qcompressor.cpp`: a gzip helper, from
  answer 24949005 (2014).
- `src/tictoc.h`: a timing helper, from answer 13485583 (2012).

`src/version.h` only took an idea, which is not copyrightable.

Answers from those years were posted under CC BY-SA 3.0, which is not
compatible with the GPL. They are marked GPL-3.0-or-later like the rest of
the code for now. Replacing both helpers with original code would settle the
question: the gzip helper is a short use of zlib, and nothing includes
`tictoc.h`.
