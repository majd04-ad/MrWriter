# SPDX-FileCopyrightText: 2026 Majd Abu Diab
# SPDX-License-Identifier: GPL-3.0-or-later
"""Makes QInk's application icons from artwork/sources/qink-dark.svg: the window icon in the
resources (artwork/icons/QInk.png), the 128 px icon installed on Linux next to the SVG itself
(artwork/icons/QInk128.png), the Windows icon (artwork/windows/QInk.ico) and the macOS icon
(artwork/macos/QInk.icns). Each size is rendered from the SVG, not scaled from another size.
Needs rsvg-convert (librsvg) and Pillow.

Run from anywhere: python3 artwork/sources/make_app_icons.py
"""
import io
import subprocess
from pathlib import Path

from PIL import Image

ARTWORK = Path(__file__).resolve().parent.parent
SOURCE = ARTWORK / "sources" / "qink-dark.svg"


def render(size):
    """The SVG as a size x size RGBA image."""
    png = subprocess.run(["rsvg-convert", "--width", str(size), "--height", str(size), str(SOURCE)], check=True, capture_output=True).stdout
    return Image.open(io.BytesIO(png)).convert("RGBA")


def save_all(path, sizes):
    """One file with every size in it, the largest first."""
    images = [render(size) for size in sorted(sizes, reverse=True)]
    images[0].save(path, sizes=[(size, size) for size in sizes], append_images=images[1:])
    print("wrote", path)


def main():
    for name, size in (("QInk.png", 512), ("QInk128.png", 128)):
        render(size).save(ARTWORK / "icons" / name, optimize=True)
        print("wrote", ARTWORK / "icons" / name)
    save_all(ARTWORK / "windows" / "QInk.ico", [16, 24, 32, 48, 64, 128, 256])
    save_all(ARTWORK / "macos" / "QInk.icns", [16, 32, 64, 128, 256, 512, 1024])


if __name__ == "__main__":
    main()
