#!/usr/bin/env python3
import hashlib
from pathlib import Path

root = Path(__file__).resolve().parent.parent
archive = root / ".dev/downloads/unifont-17.0.03.tar.gz"
assert hashlib.sha256(archive.read_bytes()).hexdigest() == (
    "9a26aa9adfa8eb1f91b0cd9b83e7f95ea9e14c6e85be71aa3ab0df5cb4e69c35"
)
source = root / ".dev/fonts/unifont-17.0.03"
destination = root / "src/displayapp/fonts/unifont"
destination.mkdir(exist_ok=True)
ranges = ((0xE001, 114), (0xE2FB, 63), (0xE421, 27))
base = {}
for filename in ("font/plane00/hangul/hangul-base.hex", "font/plane00/unifont-base.hex"):
    for line in (source / filename).read_text().splitlines():
        code, bitmap = line.split(":")
        base[int(code, 16)] = bitmap
codes = [code for start, count in ranges for code in range(start, start + count)]
codes += list(range(0x3131, 0x3164))
assert len(codes) == 255
lines = [
    "# GNU Unifont 17.0.03: modern Johab 6/3/1 components and compatibility jamo.",
    "# Subset extracted 2026-12-01; bitmap shapes are unchanged. See COPYING and README.md.",
]
for code in codes:
    assert len(base[code]) == 64
    lines.append(f"{code:04X}:{base[code]}")
(destination / "hangul-subset.txt").write_text("\n".join(lines) + "\n")
(destination / "COPYING").write_bytes((source / "COPYING").read_bytes())
print(f"Imported {len(codes)} 16x16 bitmaps into {destination}")
