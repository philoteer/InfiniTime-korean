#include "NotificationFont.h"
#include "Hangul.h"

extern lv_font_t jetbrains_mono_bold_20;

namespace {
  bool GlyphDescriptor(const lv_font_t*, lv_font_glyph_dsc_t* descriptor, uint32_t codepoint, uint32_t next) {
    if (!Pinetime::Fonts::Hangul::IsSupported(codepoint)) {
      return lv_font_get_glyph_dsc(&jetbrains_mono_bold_20, descriptor, codepoint, next);
    }
    *descriptor = {};
    descriptor->adv_w = 20;
    descriptor->box_w = 16;
    descriptor->box_h = 16;
    descriptor->ofs_x = 2;
    descriptor->ofs_y = 1;
    descriptor->bpp = 1;
    return true;
  }

  const uint8_t* GlyphBitmap(const lv_font_t*, uint32_t codepoint) {
    if (!Pinetime::Fonts::Hangul::IsSupported(codepoint)) {
      return lv_font_get_glyph_bitmap(&jetbrains_mono_bold_20, codepoint);
    }
    // LVGL consumes each bitmap synchronously on the display task, just as its
    // compressed font decoder does. Descriptor lookups never modify this buffer.
    static Pinetime::Fonts::Hangul::Bitmap bitmap;
    Pinetime::Fonts::Hangul::Render(codepoint, bitmap);
    return bitmap.data();
  }
}

const lv_font_t* Pinetime::Fonts::NotificationFont() {
  static const lv_font_t font = [] {
    auto result = jetbrains_mono_bold_20;
    result.get_glyph_dsc = GlyphDescriptor;
    result.get_glyph_bitmap = GlyphBitmap;
    return result;
  }();
  return &font;
}
