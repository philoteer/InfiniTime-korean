// SPDX-License-Identifier: GPL-3.0-or-later
// Modern-vowel rules adapted from GNU Unifont, Copyright (C) 2023 Paul Hardy.
// See unifont/README.md and unifont/COPYING.
#include "Hangul.h"

namespace {
#include "hangul_components.inc"

  constexpr uint8_t InitialVariants[21] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 1, 4, 5, 5, 5, 4, 1, 2, 0};
  constexpr bool WideVowels[21] = {false, true,  false, true,  false, true,  false, true,  false, false, true,
                                   false, false, false, false, true,  false, false, false, false, false};
}

bool Pinetime::Fonts::Hangul::IsSupported(uint32_t codepoint) {
  return (codepoint >= 0xac00 && codepoint <= 0xd7a3) || (codepoint >= 0x3131 && codepoint <= 0x3163);
}

bool Pinetime::Fonts::Hangul::Render(uint32_t codepoint, Bitmap& bitmap) {
  if (!IsSupported(codepoint)) {
    return false;
  }

  if (codepoint >= 0x3131 && codepoint <= 0x3163) {
    const auto& glyph = HangulComponents[204 + codepoint - 0x3131];
    for (std::size_t row = 0; row < 16; row++) {
      bitmap[2 * row] = glyph[row] >> 8;
      bitmap[2 * row + 1] = glyph[row] & 0xff;
    }
    return true;
  }

  const auto syllable = codepoint - 0xac00;
  const auto initial = syllable / (21 * 28);
  const auto vowel = (syllable / 28) % 21;
  const auto final = syllable % 28;
  auto initialVariant = InitialVariants[vowel];
  if (final != 0 && initialVariant < 3) {
    initialVariant += 3;
  }
  const auto vowelVariant = final == 0 ? 0 : (final == 4 ? 2 : 1);
  const auto& initialGlyph = HangulComponents[initial * 6 + initialVariant];
  const auto& vowelGlyph = HangulComponents[114 + vowel * 3 + vowelVariant];
  for (std::size_t row = 0; row < 16; row++) {
    uint16_t pixels = initialGlyph[row] | vowelGlyph[row];
    if (final != 0) {
      const auto finalPixels = HangulComponents[177 + final - 1][row];
      pixels |= WideVowels[vowel] ? finalPixels >> 1 : finalPixels;
    }
    bitmap[2 * row] = pixels >> 8;
    bitmap[2 * row + 1] = pixels & 0xff;
  }
  return true;
}
