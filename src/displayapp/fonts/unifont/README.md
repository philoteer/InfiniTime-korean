# Hangul component subset

Extracted from GNU Unifont **17.0.03** on 2026-12-01:
<https://unifoundry.com/pub/unifont/unifont-17.0.03/unifont-17.0.03.tar.gz>

Archive SHA-256:
`9a26aa9adfa8eb1f91b0cd9b83e7f95ea9e14c6e85be71aa3ab0df5cb4e69c35`

Upstream distribution copyright notice:

Copyright (C) 1998-2025 Roman Czyborra, Paul Hardy, Qianqian Fang,
Andrew Miller, Johnnie Weaver, David Corbett, Ælla Chiana Moskopp,
Rebecca Bettencourt, Minseo Lee, Ho-Seok Ee, et al.

The font is dual-licensed under SIL OFL 1.1 or GPL-2.0-or-later with the GNU
font embedding exception; the unmodified upstream `COPYING` is included.
This fork uses the GPL-2.0-or-later option for the subset.

`hangul-subset.txt` contains unchanged 16×16 glyph bitmaps, subsetted from:

- `font/plane00/hangul/hangul-base.hex`: E001..E072 (114 initials),
  E2FB..E339 (63 vowels), E421..E43B (27 finals).
- `font/plane00/unifont-base.hex`: U+3131..U+3163 (51 compatibility jamo).

The E000-range numbers are **internal component indices**, never a text
encoding. Notifications remain UTF-8. `generate_hangul.py` packs these into
8,160 bytes of read-only component rows during the build.

Re-extract using `dev/import-unifont.py` with the checked archive available.
The runtime selection algorithm follows Unifont's Johab 6/3/1 scheme
documented at <https://unifoundry.com/hangul/hangul-generation.html>.
The modern-vowel selection rules originate in Paul Hardy's 2023
`unihangul-support.c` (GPL-2.0-or-later). The C++ implementation in this fork
was added on 2026-12-01 with AI assistance.
