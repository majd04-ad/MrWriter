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
  drawn when shown, with Breeze's text colour replaced by the palette's, so
  they suit light and dark themes and follow a change between them. Breeze's
  red icons (delete, remove page, stroke eraser) stay red.
- Snap to grid, and next page on the last page (which adds a page), have no
  freedesktop name. QInk always shows its own icons for them, drawn in the
  Breeze style.
- The colour, pen width and line pattern icons show the setting itself. They
  are drawn in code from the colour, the width and the stroke's dash pattern,
  with lines in the palette's text colour.
- `src/app/ui/icons.{h,cpp}` holds all of this, behind one icon engine that
  draws an icon for the size and mode asked, in the current palette.
- `Qt6::Svg` is linked (privately to `QInkApp`) for the SVG renderer.
- The cursors keep their PNG images, which are not icons.

## Consequences

- On KDE the icons are the desktop's. On GNOME the standard actions are
  Adwaita's and the drawing tools are QInk's Breeze ones. On Windows and
  macOS, Qt 6.7 and later may give the standard actions the system's own
  icons, and the rest are QInk's.
- The look depends on the theme, so the manual's tool table, which shows the
  Breeze icons, says the desktop's may differ.
- The 16 px Breeze icons (show grid, stroke eraser) are drawn larger than
  they were made for.
- Packages need Qt SVG, which the Linux CI installs. The deploy tools bundle
  it, with its plugins, because QInk links it.
- `tst_icons` runs with no icon theme, so it checks that every icon the main
  window and quick menu show has a bundled one, and that the bundled and
  drawn icons take the palette's colours.
