# ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
"""Builds assets/windows-tray.png for the README from the icons the app really draws.

    windows\\dist\\ClaudeBar.exe --icons icons
    python windows/tools/tray_preview.py icons

Needs Pillow.
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent.parent
STATES = ["loading", "42", "67", "93"]
SIZE = 32  # the tray icon at 200 % scaling
THEMES = [("dark", (32, 32, 32)), ("light", (243, 243, 243))]


def strip(icons, theme, background):
    slot, pad = 64, 24
    width = pad * 2 + slot * len(STATES)
    image = Image.new("RGB", (width, 72), background)
    draw = ImageDraw.Draw(image)
    line = (255, 255, 255, 30) if theme == "dark" else (0, 0, 0, 20)
    draw.line([(0, 0), (width, 0)], fill=line[:3] if theme == "light" else (60, 60, 60))
    for index, state in enumerate(STATES):
        icon = Image.open(icons / f"{state}-{theme}-{SIZE}.png").convert("RGBA")
        x = pad + index * slot + (slot - SIZE) // 2
        image.paste(icon, (x, (72 - SIZE) // 2), icon)
    return image


if __name__ == "__main__":
    icons = Path(sys.argv[1])
    strips = [strip(icons, theme, bg) for theme, bg in THEMES]
    gap = 16
    out = Image.new("RGB", (strips[0].width * 2 + gap, strips[0].height), (255, 255, 255))
    out.paste(strips[0], (0, 0))
    out.paste(strips[1], (strips[0].width + gap, 0))
    target = ROOT / "assets" / "windows-tray.png"
    out.save(target, optimize=True)
    print(target)
