# SPDX-FileCopyrightText: 2026 Majd Abu Diab
# SPDX-License-Identifier: GPL-3.0-or-later
"""Draws the add page and remove page toolbar icons (artwork/images/pageAddIcon.png and
pageRemoveIcon.png): the blank page of newIcon.png with a green plus or a red minus in the
lower right corner, in the colors of the other toolbar icons. Needs Pillow.

Run from anywhere: python3 artwork/sources/make_page_icons.py
"""
from pathlib import Path

from PIL import Image, ImageDraw

IMAGES = Path(__file__).resolve().parent.parent / "images"
SIZE = 48
SCALE = 4  # draw at 4x and scale down, for smooth edges

GREEN = (0, 153, 0, 255)  # the page navigation arrows
GREEN_EDGE = (0, 76, 0, 255)
RED = (255, 0, 0, 255)  # the delete icon
RED_EDGE = (127, 0, 0, 255)


def badge(plus, fill, edge):
    """A plus or minus sign, 22 px wide, in the lower right corner of a SIZE x SIZE image."""
    big = Image.new("RGBA", (SIZE * SCALE, SIZE * SCALE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(big)
    center = (SIZE - 13) * SCALE
    half = 11 * SCALE  # half the sign's length
    bar = 4 * SCALE  # half the bar's thickness
    outline = 1.5 * SCALE
    bars = [(center - half, center - bar, center + half, center + bar)]
    if plus:
        bars.append((center - bar, center - half, center + bar, center + half))
    for x0, y0, x1, y1 in bars:  # dark edge first, so the bars join without inner edges
        draw.rectangle((x0 - outline, y0 - outline, x1 + outline, y1 + outline), fill=edge)
    for box in bars:
        draw.rectangle(box, fill=fill)
    return big.resize((SIZE, SIZE), Image.LANCZOS)


def main():
    page = Image.open(IMAGES / "newIcon.png").convert("RGBA")
    for name, plus, fill, edge in (("pageAddIcon.png", True, GREEN, GREEN_EDGE), ("pageRemoveIcon.png", False, RED, RED_EDGE)):
        icon = page.copy()
        icon.alpha_composite(badge(plus, fill, edge))
        icon.save(IMAGES / name, optimize=True)
        print("wrote", IMAGES / name)


if __name__ == "__main__":
    main()
