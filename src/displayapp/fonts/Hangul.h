#pragma once

#include <array>
#include <cstdint>

namespace Pinetime::Fonts::Hangul {
  using Bitmap = std::array<uint8_t, 32>;

  bool IsSupported(uint32_t codepoint);
  bool Render(uint32_t codepoint, Bitmap& bitmap);
}
