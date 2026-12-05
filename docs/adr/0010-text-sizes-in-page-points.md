# 10. Text sizes in page points

- Status: Accepted
- Date: 2026-12-05

## Context

A page is measured in points (an A4 page is 595 by 842), and strokes are drawn
in those units. Text was not: Qt turns a font's point size into pixels with
the paint device's DPI, and QInk painted text with whatever DPI the device
had. A text of 12 points was therefore 16 page units high on Linux and
Windows screens (96 DPI), 12 on macOS screens and in PDF exports (72 DPI). The
same document looked different on each system, its PDF export had smaller
text than the screen, and text imported from Xournal++, which draws sizes in
page points, came out a third larger than in Xournal++.

## Decision

- A text's point size is in page units: 12 points are 12 units at zoom 1, on
  every system, on screen, in PDFs and in Xournal++ files.
  `QInkDoc::Text::fontForDpi` scales the font for the device it is painted on,
  and text is measured on a 72-DPI device. The text editor uses the same size.
- `docversion` 3 marks files with text in page points. Opening a file of an
  earlier version (QInk's 2 and upstream MrWriter's 0 and 1) multiplies its
  text sizes by 96/72, so they keep the size they had on Linux and Windows
  screens. Saving writes the new sizes and `docversion` 3.
- A font sized in pixels is not scaled: its pixels are page units too.

## Consequences

- Documents look the same on every system and in their PDF export.
- New text is three quarters of the size it was on Linux and Windows for the
  same point size in the font dialog, as in a PDF or a word processor's page.
- Text in old documents made on macOS grows by a third: on macOS it was drawn
  at 72 DPI, but the file does not say where it was made, and Linux and
  Windows are the systems QInk is used on.
- Older QInk builds open a `docversion` 3 file with a warning that it is from
  a newer version, and show its text at their screen's DPI.
