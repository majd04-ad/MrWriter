# 3. KDE clang-format style

- Status: Accepted
- Date: 2026-12-04

## Context

Upstream had an LLVM-based `.clang-format` written for an old clang-format
release (it uses options such as `AlignEscapedNewlinesLeft` that have since
been replaced). The fork wanted a maintained style that is common in Qt code,
applied once to all sources so that later changes carry no formatting churn.

## Decision

- Use the KDE Frameworks clang-format style, copied verbatim from
  extra-cmake-modules 6.32.0 into `.clang-format`: WebKit based, four-space
  indent, Linux braces, 160 columns, sorted includes.
- Reformat all sources once, in a single commit that changes only
  formatting (`b554805`).
- List that commit in `.git-blame-ignore-revs`, so that `git blame` (and
  GitHub's blame view) skips it.

## Consequences

- New code is formatted with `clang-format -i`.
- KDE's style is widely used for Qt code, so contributors and tools already
  know it.
- `git blame` with the ignore file can misattribute lines that the reformat
  joined or split. `git config blame.markIgnoredLines true` marks such lines.
- The style file is a copy: a newer ECM release is not picked up
  automatically.
