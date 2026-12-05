# Toolbar icons

QInk shows the desktop theme's icons where the theme has them (ADR 0015). These are the
icons it shows where the theme has none, as on Windows, on macOS and in desktops whose
theme lacks drawing tools. Each file is named after the freedesktop icon name QInk asks
the theme for. QInk draws them in the palette's colours: its text colour replaces the Breeze
text colour `#232629` in the files, and its highlight colour the Breeze accent `#3daee9`
(the square in snap-to-grid). Breeze's red stays red: delete, remove page, and the X of the
stroke eraser.

## Breeze

All files except the two below are unchanged copies from KDE's Breeze icon theme
(breeze-icons 6.32.0), by the KDE Visual Design Group, licensed under the GNU Lesser
General Public License, version 3 or later (`LICENSE.LGPL-3.0`, with the GNU GPL it
extends in the top-level `LICENSE`). They come from Breeze's 24 px `actions` folder, except
`show-grid.svg` and `highlight-pointer-spot.svg`, which Breeze has at 16 px only.
Source: <https://invent.kde.org/frameworks/breeze-icons>.

## Drawn for QInk

Two icons are put together from Breeze parts, the way Breeze marks an icon with a 5 px emblem
in its bottom right corner (`folder-new`, `bookmark-new`, `document-replace`):

- `go-down-add-page.svg`, the next page button on the last page, which adds a page: Breeze
  has no icon for it. It is `go-down` with the plus emblem of `folder-new`.
- `draw-eraser-delete-objects.svg`, the stroke eraser: Breeze's own is the same red trash
  can as `edit-delete`. It is `draw-eraser` with the red X emblem of `document-replace`.

They are under the same license as Breeze.
