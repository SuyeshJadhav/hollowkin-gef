#!/usr/bin/env python3
"""Generate Hollowkin's pixel-sized RGBA UI textures and size manifest."""
import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT_PATH = 'examples/hello_entity/assets/SuperBouncer.ttf'
TEAL = (18, 36, 43, 218), (72, 115, 121, 250), (108, 153, 155, 135)
FOCUS = (45, 64, 62, 240), (242, 193, 78, 255), (255, 230, 158, 210)
PICKED = (18, 61, 67, 233), (75, 194, 192, 255), (137, 224, 214, 160)
PICKED_FOCUS = (25, 76, 76, 242), FOCUS[1], PICKED[2]
WELL = (10, 24, 30, 220), (52, 90, 101, 245), (92, 130, 141, 140)
FRAME = (22, 34, 43, 255), (82, 130, 135, 255), (143, 189, 187, 145)
LIGHT = (235, 235, 235, 255)
ELEMENTS = {
    'fire': (230, 90, 40), 'water': (60, 120, 230), 'electric': (240, 210, 40),
    'grass': (70, 180, 70), 'ground': (170, 120, 60), 'normal': (180, 180, 180),
}


def panel(size, palette, radius=8):
    image = Image.new('RGBA', size)
    draw = ImageDraw.Draw(image)
    w, h = size
    fill, border, highlight = palette
    draw.rounded_rectangle((0, 0, w - 1, h - 1), radius, fill=fill, outline=border, width=2)
    draw.rounded_rectangle((2, 2, w - 3, h - 3), radius - 2, outline=highlight)
    return image


def label(text, size, palette, font):
    image = panel(size, palette)
    draw = ImageDraw.Draw(image)
    left, top, right, bottom = draw.textbbox((0, 0), text, font=font)
    w, h = size
    assert right - left <= w - 8 and bottom - top <= h - 8, text
    draw.text(((w - right - left) // 2, (h - bottom - top) // 2), text, LIGHT, font=font)
    return image


def generate(font_path):
    key_font = ImageFont.truetype(font_path, 16)
    badge_font = ImageFont.truetype(font_path, 20)
    # The app's proportional mode displays 18- and 48-point text at 12 and 32 pixels.
    small = ImageFont.truetype(font_path, 12)
    large = ImageFont.truetype(font_path, 32)
    assert small.getlength('> SPARKIT ELECTRIC HP 125 ATK 100 DEF 80 SPD 120 PICK 3') < 400
    assert large.getlength('THE WARDEN WINS!') < 520

    yield 'draft_title', panel((556, 64), TEAL)
    for name, palette in (('card', TEAL), ('card_focus', FOCUS),
                          ('card_picked', PICKED), ('card_picked_focus', PICKED_FOCUS)):
        yield name, panel((556, 76), palette)
    yield 'preview', panel((470, 322), TEAL)
    yield 'slot', panel((184, 74), WELL)
    yield 'slot_filled', panel((184, 74), PICKED)
    yield 'draft_hint', panel((1216, 52), TEAL)
    for key in ('UP', 'DOWN', 'ENTER', 'ESC'):
        yield 'key_' + key.lower(), label(key, (54, 30), FRAME, key_font)
    for pick in range(1, 4):
        yield f'badge_{pick}', label(str(pick), (28, 28), PICKED, badge_font)
    for name, rgb in ELEMENTS.items():
        yield name, panel((18, 18), ((*rgb, 255), (14, 28, 32, 255), (255, 255, 255, 95)), 5)
    yield 'plate', panel((302, 124), TEAL)
    yield 'bar_frame', panel((270, 26), FRAME)
    shadow = Image.new('RGBA', (168, 38))
    draw = ImageDraw.Draw(shadow)
    for inset, alpha in ((0, 45), (3, 70), (6, 108), (9, 143)):
        draw.ellipse((inset * 2, inset, 167 - inset * 2, 37 - inset), fill=(9, 23, 26, alpha))
    yield 'shadow', shadow
    yield 'command', panel((1216, 140), TEAL)
    yield 'button', panel((376, 52), FRAME)
    yield 'button_focus', panel((376, 52), FOCUS)
    yield 'log', panel((612, 174), TEAL)
    yield 'result', panel((552, 96), FOCUS)
    yield 'key_r', label('R', (54, 30), FRAME, key_font)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--font', type=Path, default=ROOT.parent / 'GEF_engine' / FONT_PATH,
                        help='Path to the pinned engine’s SuperBouncer.ttf')
    args = parser.parse_args()
    output = ROOT / 'assets' / 'hollowkin' / 'ui'
    output.mkdir(parents=True, exist_ok=True)
    manifest = []
    for name, image in generate(args.font):
        image.save(output / (name + '.png'), optimize=True)
        manifest.append(f'{name} {image.width} {image.height}\n')
    (output / 'layout_sizes.txt').write_text(''.join(manifest), encoding='utf-8')


if __name__ == '__main__':
    main()
