# Toolbar icons

QInk shows the desktop theme's icons where the theme has them (ADR 0015). These are the
icons it shows where the theme has none, as on Windows, on macOS and in desktops whose
theme lacks drawing tools. Each file is named after the freedesktop icon name QInk asks
the theme for. QInk draws them in the palette's colours: its text colour replaces the Breeze
text colour `#232629` in the files, and its highlight colour the Breeze accent `#3daee9`
(the square in snap-to-grid). The red ones (delete, remove page, stroke eraser) stay red.

## Breeze

All files except the one below are unchanged copies from KDE's Breeze icon theme
(breeze-icons 6.32.0), by the KDE Visual Design Group, licensed under the GNU Lesser
General Public License, version 3 or later (`LICENSE.LGPL-3.0`, with the GNU GPL it
extends in the top-level `LICENSE`). They come from Breeze's 24 px `actions` folder, except
`show-grid.svg`, `draw-eraser-delete-objects.svg` and `highlight-pointer-spot.svg`, which Breeze
has at 16 px only.
Source: <https://invent.kde.org/frameworks/breeze-icons>.

## Drawn for QInk

`go-down-add-page.svg` (the next page button on the last page, which adds a page) was
drawn for QInk in the Breeze style from Breeze's `go-down` and `list-add`, as Breeze has no
icon for it. It is under the same license as Breeze.
