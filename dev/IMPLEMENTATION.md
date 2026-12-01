# Korean notification implementation

Prepared with AI assistance for this local fork. No watch flashing was performed.

## Scope

- `Hangul.cpp` composes a 16×16 1-bit glyph from Unifont's modern Johab 6/3/1
  components for any Unicode syllable U+AC00..U+D7A3.
- An additional 51 compatibility jamo U+3131..U+3163 cover standalone letters
  and chat text such as `ㅋㅋ` and `ㅎㅎ`.
- `NotificationFont.cpp` wraps the existing JetBrains Mono bold 20 font.
  Latin, Cyrillic and icons retain their original bitmaps, metrics and kerning.
  Korean advances 20 pixels, with a 16-pixel bitmap offset two pixels horizontally
  and aligned inside the existing 23-pixel line height. Padding does not scale
  the glyph strokes.
- Applied only to notification titles, notification bodies, incoming-call names,
  and the new **Settings → About → page 6** test label. No general UI translation.
- Glyph data is 8,160 bytes of read-only components; glyph composition uses one
  shared 32-byte output buffer on LVGL's display task, without per-glyph heap
  allocation or a precomposed syllable cache.
- Font source subset, generator, upstream license and provenance are included
  in `src/displayapp/fonts/unifont/`. Building does not download this font.
- Notification constructors retain only a complete, valid UTF-8 prefix at
  truncation boundaries. Embedded NUL title/message separators are preserved.
  Malformed input is truncated at its first invalid sequence.

## Encoding and Gadgetbridge

The wire encoding remains **UTF-8**, not EUC-KR, CP949 or CP1361:

1. Gadgetbridge `PineTimeJFSupport.onNotification()` forms `title + "\0" + body`.
2. `AlertNotificationProfile.getAlertMessage()` serializes it with
   `BLETypeConversions.toUtf8s()`.
3. `toUtf8s()` explicitly calls `message.getBytes(StandardCharsets.UTF_8)`.
4. InfiniTime's existing `LV_TXT_ENC` is already `LV_TXT_ENC_UTF8`.

Gadgetbridge's PineTime settings expose transliteration, but its default language
list is empty (disabled). Keep transliteration disabled for Korean testing.
Gadgetbridge imposes its own notification length limit, and this firmware has
an existing 100-byte notification buffer: Korean uses three UTF-8 bytes per
syllable, so fewer Korean characters fit than ASCII. This patch does not enlarge
that buffer or change BLE framing.

Sources checked on 2026-12-01 (Gadgetbridge source only consulted, not copied):

- [PineTimeJFSupport.java](https://github.com/Freeyourgadget/Gadgetbridge/blob/master/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/service/devices/pinetime/PineTimeJFSupport.java)
- [AlertNotificationProfile.java](https://github.com/Freeyourgadget/Gadgetbridge/blob/master/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/service/btle/profiles/alertnotification/AlertNotificationProfile.java)
- [BLETypeConversions.java](https://github.com/Freeyourgadget/Gadgetbridge/blob/master/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/service/btle/BLETypeConversions.java)
- [PineTimeJFCoordinator.java](https://github.com/Freeyourgadget/Gadgetbridge/blob/master/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/devices/pinetime/PineTimeJFCoordinator.java)
- [arrays.xml](https://github.com/Freeyourgadget/Gadgetbridge/blob/master/app/src/main/res/values/arrays.xml),
  `pref_transliteration_languages_default`.

## Tests

```sh
bash dev/run.sh test
bash dev/run.sh sim
bash dev/run.sh firmware
```

The standalone tests use real LVGL and the production font/notification code,
with a small `os_mbuf_copydata` test stub instead of a BLE stack. They run under
AddressSanitizer and UBSan and verify:

- Every one of the 11,172 composed syllables against the upstream Unifont
  precomposed reference, **bit-for-bit**, when that reference is available.
- Fixed reference checksums for 18 representative glyphs even without the
  optional upstream reference download.
- Every supported glyph is nonempty, has correct metrics and matches its
  LVGL callback; descriptor lookups do not overwrite the shared bitmap.
- Latin/Cyrillic/icon fallback metrics and bitmap identity.
- UTF-8 decoding, complete-prefix truncation, malformed sequences, field
  separators and notification constructors at every sample byte boundary.
- Actual LVGL label rendering, mixed-script measurement and Korean word wrapping.
- Unsupported code points do not write to the caller's bitmap.

The reference lives at
`.dev/fonts/unifont-17.0.03/font/plane00/hangul-syllables.hex`. Without that
download, `dev/run.sh test` runs the unit/layout suite but not the exhaustive
external comparison. The complete reference is never linked into the firmware.

The LVGL test writes `build/hangul-tests/hangul-lvgl.ppm`.

For an X11 simulator UI test with pixel assertions:

```sh
source dev/env.sh
python dev/virtual-display.py python dev/test-simulator.py
```

This requires Pillow and `python-xlib` (installed locally), Xvfb,
and the Korean fixture patch applied to `.dev/InfiniSim` as described in
`dev/README.md`. It opens only the PC simulator, navigates Settings → About,
injects a notification, saves screenshots/logs under a new `.dev/ui-test-*`
directory, and compares reference Hangul glyph pixels in the About and
notification screenshots. Xvfb and libXfont2 were extracted locally into
`.dev/xvfb` without root. The wrapper starts an isolated display and stops it
after the test, so the real desktop's focus/occlusion cannot affect screenshots.
If preferred, the normal system package is `sudo apt install xvfb`.
The script briefly pauses its own simulator child and reads the native CPU
framebuffer through `/proc/<child>/mem`; it does not use InfiniSim's `i`
screenshot path, which races SDL rendering on another thread. This test helper
is Linux-specific and assumes the pinned simulator's normal single-buffer build.

Verified pixel captures:

- Debug: `.dev/ui-test-sjvmh_en/about-korean.png` and
  `.dev/ui-test-sjvmh_en/notification-korean.png`.
- ASan/UBSan build: `.dev/ui-test-619k3g9m/`; pixel assertions pass, but its log
  retains the known LVGL signed-shift finding and 48-byte LittleFS exit leak.
  A passing pixel check is not a claim that the entire simulator is
  sanitizer-clean.

Without the wrapper, `python dev/test-simulator.py` uses the current desktop
and briefly changes keyboard focus. Its screenshot assertions are unreliable
if a window manager or another application covers the simulator.

This focused sanitizer suite is separate from the full simulator's pre-existing
LittleFS shutdown leak reported in `dev/README.md`.

The full simulator UI sanitizer run exposed an upstream `MoveScreen` stack
over-read in `.dev/InfiniSim/sim/displayapp/LittleVgl.cpp`: it passed a complete
240-row height for a shortened scrolling buffer. `dev/infinisim-display.patch`
corrects that height and frees its temporary SDL surface. It is applied only
to the ignored simulator checkout, **not to firmware**. To reproduce on a new
simulator checkout:

```sh
git -C .dev/InfiniSim apply ../../dev/infinisim-display.patch
```

The pinned LVGL also has a signed-left-shift UBSan finding in `lv_color.c:45`
when filling some colors. The full simulator is not claimed sanitizer-clean;
the standalone font/notification/layout suite is run with both sanitizers set
to halt on errors and passes without suppressions. Evidence from the original
simulator failure is retained in `.dev/ui-test-kh7075w2/simulator.log`.

## Firmware footprint

Release MCUboot application on this checkout, ARM GCC 15.3.Rel1:

| Linker allocation | Before | After | Increase |
| --- | ---: | ---: | ---: |
| FLASH | 394,592 B | 403,832 B | 9,240 B |
| Static RAM | 23,900 B | 23,956 B | 56 B |

FLASH is 85.08% of the 474,632-byte application region, leaving 70,800 bytes.
Static RAM is not measured peak stack/heap use. Rebuild logs:
`.dev/johab-firmware-build.log`.

## Remaining limits / watch testing

- Supports **precomposed modern syllables** and modern compatibility jamo.
  Decomposed conjoining-jamo sequences (NFD), archaic Korean, Hanja and new emoji
  are not added. There is no Unicode normalization/shaping engine in this patch.
- The shared bitmap assumes LVGL's existing serialized display-task use; do not
  call the font bitmap callback concurrently from arbitrary tasks.
- The 16-pixel font is thin beside bold Latin. Judge readability on the physical
  screen before deciding whether to design a larger or heavier component font.
- Host tests cannot validate BLE delivery, ARM runtime timing/stack high-water
  marks, power consumption or recovery. The application DFU ZIP builds, but
  remains **unflashed**. Follow the bootloader/recovery checklist first.
