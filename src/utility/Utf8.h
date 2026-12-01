#pragma once

#include <cstddef>
#include <cstdint>

namespace Pinetime::Utility {
  // Embedded NULs separate notification fields and are valid bytes here.
  constexpr std::size_t Utf8PrefixLength(const char* text, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
      const auto lead = static_cast<uint8_t>(text[offset]);
      std::size_t length;
      uint32_t codepoint;
      if (lead < 0x80) {
        length = 1;
        codepoint = lead;
      } else if (lead >= 0xc2 && lead <= 0xdf) {
        length = 2;
        codepoint = lead & 0x1f;
      } else if (lead >= 0xe0 && lead <= 0xef) {
        length = 3;
        codepoint = lead & 0x0f;
      } else if (lead >= 0xf0 && lead <= 0xf4) {
        length = 4;
        codepoint = lead & 0x07;
      } else {
        break;
      }
      if (length > size - offset) {
        break;
      }
      bool valid = true;
      for (std::size_t i = 1; i < length; i++) {
        const auto continuation = static_cast<uint8_t>(text[offset + i]);
        if ((continuation & 0xc0) != 0x80) {
          valid = false;
          break;
        }
        codepoint = (codepoint << 6) | (continuation & 0x3f);
      }
      if (!valid || (length == 2 && codepoint < 0x80) || (length == 3 && codepoint < 0x800) || (length == 4 && codepoint < 0x10000) ||
          (codepoint >= 0xd800 && codepoint <= 0xdfff) || codepoint > 0x10ffff) {
        break;
      }
      offset += length;
    }
    return offset;
  }
}
