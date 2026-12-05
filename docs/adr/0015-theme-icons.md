# 15. Icons from the desktop theme

- Status: Accepted
- Date: 2026-12-05

## Context

The toolbars, menus and quick menu showed 54 PNG icons inherited from
MrWriter, drawn at 48 px in fixed colours. They were blurry when scaled and
looked foreign beside the desktop's own icons. The dark ones (the pen widths,
the line patterns, black) could hardly be seen on a dark theme. Their
Illustrator and Inkscape sources were kept, along with a script that drew
two of them.

The freedesktop icon themes name icons for most of these actions. KDE's
Breeze and Oxygen have all of them, drawing tools included. GNOME's Adwaita
has only the standard actions (new, open, undo, zoom, ...). Windows and
macOS have no icon theme. Since Qt 6.7 they get native icons for a few
standard names.

## Decision

- Each icon is asked of the theme by its freedesktop name
  (`QIcon::fromTheme`). Where the theme has it, the theme's icon is shown.
- Where it has none, QInk shows its own: a subset of Breeze's icons
  (LGPL-3.0-or-later, `artwork/toolbar/`), compiled into `QInkApp`. They are
  drawn when shown, with Breeze's text colour replaced by the palette's text
  colour and its accent by the palette's highlight, so they suit light and
  dark themes and follow a change between them. Breeze's red icons (delete,
  remove page) stay red.
- As many icons as possible are Breeze's, even where the name is not a
  freedesktop standard one: snap to grid is Inkscape's
  `snap-grid-guide-intersections`, the pencil and dot cursor choices are
  `draw-calligraphic` and `highlight-pointer-spot`.
- Two bundled icons are put together from Breeze parts, with an emblem in the
  bottom right corner as Breeze marks its icons: next page on the last page
  (which adds a page, and has no Breeze icon) is `go-down` with Breeze's plus
  emblem; the stroke eraser, which Breeze draws as the same trash can as
  delete, is `draw-eraser` with Breeze's red X emblem. QInk always shows its
  own next page icon. Its stroke eraser shows only where the theme has none:
  Breeze's theme still shows its trash can there.
- Oxygen, the other KDE theme, was not taken as the bundled set: it has 31 of
  the 35 icons (no lasso, hand, snap to grid or dot), as PNGs in fixed sizes
  and full colour, which cannot follow a dark palette.
- The colour, pen width and line pattern icons show the setting itself. They
  are drawn in code from the colour, the width and the stroke's dash pattern,
  with lines in the palette's text colour.
- `src/app/ui/icons.{h,cpp}` holds all of this, behind one icon engine that
  draws an icon for the size and mode asked, in the current palette.
- `Qt6::Svg` is linked (privately to `QInkApp`) for the SVG renderer.
- The cursors keep their PNG images, but the menu that chooses the pen's
  cursor shows icons, not the cursor images.

## Consequences

- On KDE the icons are the desktop's. On GNOME the standard actions are
  Adwaita's and the drawing tools are QInk's Breeze ones. On Windows and
  macOS, Qt 6.7 and later may give the standard actions the system's own
  icons, and the rest are QInk's.
- The look depends on the theme, so the manual's tool table, which shows the
  Breeze icons, says the desktop's may differ.
- The 16 px Breeze icons (show grid, dot cursor) are drawn
  larger than they were made for.
- Packages need Qt SVG, which the Linux CI installs. The deploy tools bundle
  it, with its plugins, because QInk links it.
- `tst_icons` runs with no icon theme, so it checks that every icon the main
  window and quick menu show has a bundled one, and that the bundled and
  drawn icons take the palette's colours.
