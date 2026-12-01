#!/usr/bin/env python3
import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    expected = (
        list(range(0xE001, 0xE001 + 114))
        + list(range(0xE2FB, 0xE2FB + 63))
        + list(range(0xE421, 0xE421 + 27))
        + list(range(0x3131, 0x3164))
    )
    glyphs = {}
    for line in args.source.read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        code, bitmap = line.split(":")
        code = int(code, 16)
        if code in glyphs or len(bitmap) != 64:
            raise ValueError(f"Duplicate or malformed glyph U+{code:04X}")
        glyphs[code] = [int(bitmap[i:i + 4], 16) for i in range(0, 64, 4)]
    if set(glyphs) != set(expected):
        raise ValueError("Unexpected modern Hangul component set")
    lines = [
        "// Generated from GNU Unifont 17.0.03; see fonts/unifont/COPYING.",
        "constexpr uint16_t HangulComponents[255][16] = {",
    ]
    for code in expected:
        lines.append("  {" + ", ".join(f"0x{row:04x}" for row in glyphs[code]) + "},")
    lines.append("};")
    args.output.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
