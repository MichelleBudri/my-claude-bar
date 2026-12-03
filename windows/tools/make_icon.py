# ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
"""Draws the app icon (windows/res/claudebar.ico) with the starburst used by the macOS app.

    python windows/tools/make_icon.py

Needs Pillow. The tray icon itself is drawn at run time by src/icon.cpp.
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw

ORANGE = (0xD9, 0x77, 0x57, 255)
RAYS = [1.0, 0.78, 0.93, 0.7, 0.97, 0.82, 0.74, 0.99, 0.8, 0.9, 0.72, 0.86]
SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
OUT = Path(__file__).resolve().parent.parent / "res" / "claudebar.ico"


def starburst(size, scale=8):
    """Same geometry as Sources/ClaudeBar/ClaudeIcon.swift, drawn large and scaled down for smooth edges."""
    s = size * scale
    image = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    cx = cy = s / 2
    base, tip = s * 0.04, s * 0.13
    max_radius = s / 2 - s / 32
    for index, length in enumerate(RAYS):
        angle = 0.2 + 2 * math.pi * index / len(RAYS)
        dx, dy = math.cos(angle), -math.sin(angle)
        nx, ny = -dy, dx
        reach = max_radius * length - tip / 2
        tx, ty = cx + dx * reach, cy + dy * reach
        draw.polygon(
            [
                (cx + nx * base / 2, cy + ny * base / 2),
                (tx + nx * tip / 2, ty + ny * tip / 2),
                (tx - nx * tip / 2, ty - ny * tip / 2),
                (cx - nx * base / 2, cy - ny * base / 2),
            ],
            fill=ORANGE,
        )
        r = tip / 2
        draw.ellipse((tx - r, ty - r, tx + r, ty + r), fill=ORANGE)
    return image.resize((size, size), Image.LANCZOS)


if __name__ == "__main__":
    largest = starburst(SIZES[-1])
    largest.save(OUT, sizes=[(n, n) for n in SIZES], append_images=[starburst(n) for n in SIZES[:-1]])
    print(OUT)
