#!/usr/bin/env python3
"""Rebuild assets/hollowkin/backgrounds/*.png from the two CC0 originals (see CREDITS.md).

Usage: prepare_hollowkin_backgrounds.py MONSTER_RPG_2_COMBAT_BGS_DIR MENU_BACKDROP_PNG
  battle: combat_bgs/grass.png (240x110), scaled to cover 1280x720, centre-cropped, darkened
  draft:  menu backdrop 'bkg.png' (1325x820), scaled to cover 1280x720, centre-cropped, darkened
Requires Pillow. Output is deterministic.
"""
import sys
from pathlib import Path
from PIL import Image, ImageEnhance

W, H = 1280, 720


def cover(image, width, height, resample):
    scale = max(width / image.width, height / image.height)
    resized = image.resize((round(image.width * scale), round(image.height * scale)), resample)
    left = (resized.width - width) // 2
    top = (resized.height - height) // 2
    return resized.crop((left, top, left + width, top + height))


def main():
    combat, menu = Path(sys.argv[1]), Path(sys.argv[2])
    out = Path(__file__).resolve().parents[1] / "assets" / "hollowkin" / "backgrounds"
    out.mkdir(parents=True, exist_ok=True)
    battle = cover(Image.open(combat / "grass.png").convert("RGB"), W, H, Image.LANCZOS)
    ImageEnhance.Brightness(battle).enhance(0.55).save(out / "battle.png", optimize=True)
    draft = cover(Image.open(menu).convert("RGB"), W, H, Image.LANCZOS)
    ImageEnhance.Brightness(draft).enhance(1.0).save(out / "draft.png", optimize=True)


if __name__ == "__main__":
    main()
