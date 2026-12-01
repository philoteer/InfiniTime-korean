#!/usr/bin/env python3
import argparse
from pathlib import Path

from PIL import Image, ImageDraw


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser()
    parser.add_argument("--text", default="한글알림 안녕하세요 값괜찮왜뷁힣")
    args = parser.parse_args()
    source = root / ".dev/fonts/unifont-17.0.03/font/plane00/hangul-syllables.hex"
    glyphs = {}
    for line in source.read_text().splitlines():
        code, bitmap = line.split(":")
        glyphs[int(code, 16)] = bytes.fromhex(bitmap)
    image = Image.new("1", (max(360, len(args.text) * 20), 80), 1)
    draw = ImageDraw.Draw(image)
    draw.text((0, 0), "16x16 original (20px advance)", fill=0)
    draw.text((0, 40), "16x16 + 2px padding on each side", fill=0)
    for index, char in enumerate(args.text):
        if char == " ":
            continue
        if ord(char) not in glyphs:
            raise ValueError(f"No Hangul syllable glyph: {char!r}")
        bitmap = glyphs[ord(char)]
        if len(bitmap) != 32:
            raise ValueError("Expected a 16x16 bitmap")
        for y in range(16):
            row = int.from_bytes(bitmap[y * 2:y * 2 + 2], "big")
            for x in range(16):
                if row & (1 << (15 - x)):
                    image.putpixel((index * 20 + x, 16 + y), 0)
                    image.putpixel((index * 20 + x + 2, 56 + y + 2), 0)
    output = root / ".dev/fonts"
    image.save(output / "hangul-preview.png")
    image.resize((image.width * 4, image.height * 4), Image.Resampling.NEAREST).save(
        output / "hangul-preview-4x.png"
    )
    print(output / "hangul-preview.png")


if __name__ == "__main__":
    main()
