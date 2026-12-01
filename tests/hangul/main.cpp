#include "displayapp/fonts/Hangul.h"
#include "displayapp/fonts/NotificationFont.h"
#include "utility/Utf8.h"
#include "components/ble/NotificationManager.h"
#include <lvgl/lvgl.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

extern lv_font_t jetbrains_mono_bold_20;

int os_mbuf_copydata(const os_mbuf* buffer, int offset, int size, void* output) {
  if (offset < 0 || size < 0 || static_cast<std::size_t>(offset + size) > buffer->size) {
    return -1;
  }
  std::memcpy(output, buffer->data + offset, size);
  return 0;
}

namespace {
  void Check(bool condition, const char* message) {
    if (!condition) {
      std::cerr << message << '\n';
      std::exit(1);
    }
  }

  void CheckUtf8() {
    using Pinetime::Utility::Utf8PrefixLength;
    const std::string text = "A한글😀";
    const std::size_t expected[] = {0, 1, 1, 1, 4, 4, 4, 7, 7, 7, 7, 11};
    for (std::size_t size = 0; size <= text.size(); size++) {
      Check(Utf8PrefixLength(text.data(), size) == expected[size], "UTF-8 truncation boundary");
    }
    Check(Utf8PrefixLength("앱\0한글", 10) == 10, "Embedded field separator");
    for (const std::string bad : {"\x80", "\xc0\x80", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xe1\x80X"}) {
      Check(Utf8PrefixLength(bad.data(), bad.size()) == 0, "Malformed UTF-8");
    }
    for (unsigned byte = 0; byte < 256; byte++) {
      const char data[4] = {static_cast<char>(byte), static_cast<char>(byte), static_cast<char>(byte), static_cast<char>(byte)};
      for (std::size_t size = 0; size <= sizeof(data); size++) {
        Check(Utf8PrefixLength(data, size) <= size, "UTF-8 bounded read");
      }
    }
  }

  void CheckGlyphs() {
    using namespace Pinetime::Fonts;
    auto* font = NotificationFont();
    Check(font->line_height == jetbrains_mono_bold_20.line_height, "Unchanged line height");
    Check(font->base_line == jetbrains_mono_bold_20.base_line, "Unchanged baseline");

    // FNV-1a checksums of upstream Unifont 17.0.03 reference glyphs.
    constexpr struct {
      uint32_t codepoint;
      uint32_t checksum;
    } samples[] = {
      {0xac00u, 0x632982c9u},
      {0xac01u, 0xaea3c66au},
      {0xac04u, 0x5306353au},
      {0xac20u, 0x97becbedu},
      {0xace0u, 0xfee10d70u},
      {0xad6cu, 0xc4c8f818u},
      {0xacfcu, 0xe3f40cd4u},
      {0xad88u, 0x36af221du},
      {0xada4u, 0xc6deb7f9u},
      {0xadc0u, 0xd95a09f5u},
      {0xc758u, 0x7eaff7cau},
      {0xd55cu, 0x3cc58bc4u},
      {0xae00u, 0x35dc7b5bu},
      {0xac12u, 0xba23f912u},
      {0xad1cu, 0xbd24f5d0u},
      {0xcc2eu, 0x4b3a24e6u},
      {0xc65cu, 0x2c278196u},
      {0xd7a3u, 0xf0fd4691u},
    };

    for (const auto& sample : samples) {
      Hangul::Bitmap bitmap;
      Check(Hangul::Render(sample.codepoint, bitmap), "Golden glyph support");
      uint32_t checksum = 2166136261u;
      for (auto byte : bitmap) {
        checksum = (checksum ^ byte) * 16777619u;
      }
      Check(checksum == sample.checksum, "Golden glyph bitmap checksum");
    }
    for (uint32_t codepoint = 0; codepoint <= 0x110000; codepoint++) {
      if (!Hangul::IsSupported(codepoint)) {
        continue;
      }
      Hangul::Bitmap bitmap;
      Check(Hangul::Render(codepoint, bitmap), "Supported glyph renders");
      Check(std::any_of(bitmap.begin(),
                        bitmap.end(),
                        [](uint8_t byte) {
                          return byte != 0;
                        }),
            "Non-empty glyph");
      lv_font_glyph_dsc_t dsc;
      Check(lv_font_get_glyph_dsc(font, &dsc, codepoint, 0), "Glyph descriptor");
      Check(dsc.adv_w == 20 && dsc.box_w == 16 && dsc.box_h == 16 && dsc.bpp == 1 && dsc.ofs_x == 2 && dsc.ofs_y == 1,
            "20px advance and padded glyph metrics");
      auto* data = lv_font_get_glyph_bitmap(font, codepoint);
      Check(std::equal(bitmap.begin(), bitmap.end(), data), "LVGL bitmap callback");
      const auto saved = bitmap;
      lv_font_get_glyph_dsc(font, &dsc, 0xac00, 0);
      Check(std::equal(saved.begin(), saved.end(), data), "Descriptor does not overwrite bitmap");
    }
    for (uint32_t codepoint : {0u, 0x3130u, 0x3164u, 0xabffu, 0xd7a4u, 0xffffffffu}) {
      Hangul::Bitmap bitmap;
      bitmap.fill(0x5a);
      Check(!Hangul::Render(codepoint, bitmap), "Unsupported glyph rejected");
      Check(std::all_of(bitmap.begin(),
                        bitmap.end(),
                        [](uint8_t byte) {
                          return byte == 0x5a;
                        }),
            "Output unchanged on failure");
    }
    for (uint32_t codepoint : {0x41u, 0x20u, 0x3fu, 0x410u, 0xb0u, 0xf095u}) {
      lv_font_glyph_dsc_t actual {};
      lv_font_glyph_dsc_t expected {};
      Check(lv_font_get_glyph_dsc(font, &actual, codepoint, 'V') ==
              lv_font_get_glyph_dsc(&jetbrains_mono_bold_20, &expected, codepoint, 'V'),
            "Fallback descriptor lookup");
      Check(actual.adv_w == expected.adv_w && actual.box_w == expected.box_w && actual.box_h == expected.box_h &&
              actual.ofs_x == expected.ofs_x && actual.ofs_y == expected.ofs_y && actual.bpp == expected.bpp,
            "Latin, Cyrillic and icon metrics unchanged");
      Check(lv_font_get_glyph_bitmap(font, codepoint) == lv_font_get_glyph_bitmap(&jetbrains_mono_bold_20, codepoint),
            "Fallback bitmap unchanged");
    }
    uint32_t offset = 0;
    for (uint32_t expected : {0x41u, 0xd55cu, 0xae00u, 0x314bu}) {
      Check(_lv_txt_encoded_next("A한글ㅋ", &offset) == expected, "LVGL UTF-8 decoding");
    }
  }

  void CheckNotifications() {
    using Notification = Pinetime::Controllers::NotificationManager::Notification;
    using Pinetime::Utility::Utf8PrefixLength;
    const std::string payload = std::string("카톡") + '\0' + "안녕하세요 한글 알림";
    const std::string wire = std::string("\xff\x01\x00", 3) + payload;
    os_mbuf buffer {wire.data(), wire.size()};
    for (std::size_t size = 1; size <= payload.size() + 1; size++) {
      Notification fromText(payload.data(), size);
      Notification fromBle(&buffer, 3, size);
      Check(std::strcmp(fromText.Message(), fromBle.Message()) == 0, "BLE and native notification text agree");
      auto* title = fromText.Title();
      if (title) {
        Check(std::strcmp(title, fromBle.Title()) == 0, "BLE and native notification titles agree");
        Check(Utf8PrefixLength(title, std::strlen(title)) == std::strlen(title), "Truncated title is valid UTF-8");
      }
      Check(Utf8PrefixLength(fromText.Message(), std::strlen(fromText.Message())) == std::strlen(fromText.Message()),
            "Truncated message is valid UTF-8");
    }
    std::string longText;
    for (int i = 0; i < 60; i++) {
      longText += "한";
    }
    Notification truncated(longText.data(), longText.size() + 1);
    Check(std::strlen(truncated.Message()) == 99, "100-byte buffer never splits a Korean syllable");
    Notification complete(payload.data(), payload.size() + 1);
    Check(std::strcmp(complete.Title(), "카톡") == 0 && std::strcmp(complete.Message(), "안녕하세요 한글 알림") == 0,
          "UTF-8 notification fields unchanged");
  }

  void CheckReference(const char* path) {
    std::ifstream input(path);
    Check(input.good(), "Cannot open upstream reference");
    std::string line;
    uint32_t count = 0;
    while (std::getline(input, line)) {
      const auto separator = line.find(':');
      const auto codepoint = std::stoul(line.substr(0, separator), nullptr, 16);
      Check(codepoint == 0xac00 + count && line.size() - separator - 1 == 64, "Reference order/size");
      Pinetime::Fonts::Hangul::Bitmap bitmap;
      Check(Pinetime::Fonts::Hangul::Render(codepoint, bitmap), "Reference glyph support");
      for (std::size_t i = 0; i < bitmap.size(); i++) {
        if (bitmap[i] != std::stoul(line.substr(separator + 1 + 2 * i, 2), nullptr, 16)) {
          std::cerr << "Bitmap mismatch at U+" << std::hex << codepoint << " byte " << std::dec << i << '\n';
          std::exit(1);
        }
      }
      count++;
    }
    Check(count == 11172, "Every modern Hangul syllable checked");
    std::cout << "All 11172 syllables match Unifont bit-for-bit\n";
  }

  lv_color_t frame[240 * 240];
  lv_color_t drawBuffer[240 * 20];

  void Flush(lv_disp_drv_t* driver, const lv_area_t* area, lv_color_t* pixels) {
    for (auto y = area->y1; y <= area->y2; y++) {
      for (auto x = area->x1; x <= area->x2; x++) {
        Check(x >= 0 && x < 240 && y >= 0 && y < 240, "Display flush bounds");
        frame[y * 240 + x] = *pixels++;
      }
    }
    lv_disp_flush_ready(driver);
  }

  void CheckDisplay() {
    lv_disp_buf_t buffer;
    lv_disp_buf_init(&buffer, drawBuffer, nullptr, 240 * 20);
    lv_disp_drv_t driver;
    lv_disp_drv_init(&driver);
    driver.hor_res = 240;
    driver.ver_res = 240;
    driver.buffer = &buffer;
    driver.flush_cb = Flush;
    auto* display = lv_disp_drv_register(&driver);
    lv_obj_t* label = lv_label_create(lv_scr_act(), nullptr);
    lv_obj_set_style_local_text_font(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, Pinetime::Fonts::NotificationFont());
    lv_obj_set_style_local_text_color(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
    lv_obj_set_style_local_bg_color(lv_scr_act(), LV_OBJ_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_BLACK);
    lv_label_set_text(
      label,
      "Korean / UTF-8\n한국어 알림 테스트\n안녕하세요!\n가각간 값괜찮 왜힣\n고구 과궈 궤귀 의\nㄱㄴㄷ ㅋㅋㅋ ㅎㅎㅎ\nABC 한글 123");
    lv_obj_align(label, nullptr, LV_ALIGN_CENTER, 0, 0);
    lv_refr_now(display);
    auto* font = Pinetime::Fonts::NotificationFont();
    lv_point_t size;
    _lv_txt_get_size(&size, "한글ABC", font, 0, 0, 220, LV_TXT_FLAG_NONE);
    Check(size.x == 76 && size.y == font->line_height, "Mixed UTF-8 layout");
    lv_label_set_long_mode(label, LV_LABEL_LONG_BREAK);
    lv_obj_set_width(label, 60);
    lv_label_set_text(label, "가나다라마바사아자차카타파하한글알림");
    Check(lv_obj_get_width(label) == 60 && lv_obj_get_height(label) > font->line_height, "Korean line wrapping");
    std::ofstream image("hangul-lvgl.ppm", std::ios::binary);
    image << "P6\n240 240\n255\n";
    for (const auto pixel : frame) {
      lv_color32_t color;
      color.full = lv_color_to32(pixel);
      const char rgb[] = {static_cast<char>(color.ch.red), static_cast<char>(color.ch.green), static_cast<char>(color.ch.blue)};
      image.write(rgb, sizeof(rgb));
    }
    Check(image.good(), "Rendered image written");
    lv_obj_del(label);
    lv_disp_remove(display);
    lv_deinit();
  }
}

int main(int argc, char** argv) {
  lv_init();
  CheckUtf8();
  CheckNotifications();
  CheckGlyphs();
  if (argc > 1) {
    CheckReference(argv[1]);
  }
  CheckDisplay();
  std::cout << "Hangul/font/UTF-8/layout tests passed\n";
}
