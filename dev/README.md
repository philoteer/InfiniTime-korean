# Korean-notification development environment

Local fork setup and renderer prepared with AI assistance. Korean notification
rendering and an About test page are implemented; the UI language, bootloader
and watch contents have not been changed. Review and rewrite
documentation yourself before any upstream contribution; see `AI_USAGE.md`.

Implementation status, UTF-8/Gadgetbridge findings, limits and test results:
[`IMPLEMENTATION.md`](IMPLEMENTATION.md).

## Quick start

Run from the repository root:

```sh
bash dev/run.sh sim          # native Debug build, two jobs
bash dev/run.sh test         # strict ASan/UBSan unit + reference tests
bash dev/run.sh resources    # populate simulator-only external flash
bash dev/run.sh run
bash dev/run.sh debug        # host GDB, then: break main / run
bash dev/run.sh asan         # separate AddressSanitizer + UBSan build
bash dev/run.sh run-asan
bash dev/run.sh smoke        # five-second headless startup check
```

Select **InfiniSim - host GDB (no watch)** in VS Code for GUI debugging.
Install Microsoft's C/C++ extension if needed (no root required).
The older Cortex-Debug launch entries remain available but **are not for this
no-SWD workflow**: some can program a connected target.

The simulator builds this checkout through `InfiniTime_DIR`, not its bundled
InfiniTime submodule. Source breakpoints work in this fork and LVGL.
`build-sim/compile_commands.json` is available for an editor/language server.
Runtime files, including simulated external flash, stay in
`build-sim/runtime/`; sanitizer runs use `build-sim-asan/runtime/`.
The first empty-flash run can report a LittleFS corrupt-directory message
before formatting its simulated flash. This does not refer to the watch.

Controls: left mouse = touchscreen, right mouse = side button, arrow keys =
swipes, `n` = notification, `N` = clear notification flag, `i` = PNG screenshot,
`p` = print LVGL memory use. See `.dev/InfiniSim/README.md` for more.

Optional Korean notification fixture (changes only the ignored simulator):

```sh
git -C .dev/InfiniSim apply ../../dev/infinisim-korean.patch
bash dev/run.sh sim
bash dev/run.sh run
```

Press `n` for the first Korean fixture. Korean should render without additional
watch resource files. Further input cases are in `dev/notification-cases.txt`;
these are test data, not automatically injected into the simulator.

Useful breakpoint locations:

- `.dev/InfiniSim/main.cpp`: `send_notification`
- `src/components/ble/NotificationManager.cpp`: incoming notification storage
- `src/displayapp/screens/Notifications.cpp`: notification labels
- `src/libs/lvgl/src/lv_draw/lv_draw_label.c`: glyph drawing

### What simulation cannot establish

InfiniSim is a host port with hardware/RTOS/BLE stubs, **not** a cycle-accurate
nRF52832 emulator. It cannot validate real BLE delivery, ARM-only faults,
watchdog timing, OTA rollback, or hardware memory limits. Its Debug configuration
also increases LVGL heap space. Native sanitizer success is useful but not
proof that firmware fits or is safe to install.

## Installed locally, without root

All downloaded dependencies are ignored under `.dev/`; Python is in `.venv/`.
`dev/env.sh` selects these tools and clears the unrelated inherited MLIR-AIE
Python path. Source it only when you want this environment in your shell:

```sh
source dev/env.sh
```

| Component | Local location / version |
| --- | --- |
| InfiniSim | `.dev/InfiniSim`, commit `95ab7a1eaadbb45cdd6698a5cfd9c082c73eb596` |
| Simulator LV drivers | its pinned `lv_drivers` submodule |
| Simulator local fixes | `dev/infinisim-display.patch` (scroll-buffer bounds and SDL surface cleanup) |
| Firmware libraries | this repository's pinned submodules, initialized |
| Node | `.dev/toolchains/node-v22.16.0-linux-x64` |
| Font converter | `.dev/npm`, `lv_font_conv@1.5.2` |
| Python | `.venv`, Python 3.12; Pillow, MCUboot requirements, `adafruit-nrfutil` |
| SDL headers/config | `.dev/sdl2`, extracted Ubuntu `libsdl2-dev` 2.30.0 package |
| SDL runtime | existing system SDL2 2.30.0; local symlink, no system changes |
| ARM GCC | expected at `.dev/toolchains/arm-gnu-toolchain-15.3.rel1-x86_64-arm-none-eabi` |
| Nordic SDK | expected at `.dev/toolchains/nRF5_SDK_15.3.0_59ac345` |
| Font candidate source | `.dev/fonts/unifont-17.0.03` |
| Virtual-display tests | `.dev/xvfb` (extracted Xvfb/libXfont2), local `python-xlib` |

The SDL workaround depends on this machine's installed runtime. A normal
system `libsdl2-dev` install is preferable for ongoing maintenance. After
installing it, configure with
`-DSDL2_DIR=/usr/lib/x86_64-linux-gnu/cmake/SDL2` or remove the local-SDL
selection in `dev/run.sh`. No need to install Node/npm or an ARM compiler with
apt when using the local copies.

Source/download URLs:

- <https://github.com/InfiniTimeOrg/InfiniSim>
- <https://nodejs.org/dist/v22.16.0/>
- ARM GCC: URL in `docker/build.sh`, `GetGcc`, version `15.3.rel1`
- Nordic SDK: URL in `docker/build.sh`, `GetNrfSdk`, version `15.3.0`
- <https://unifoundry.com/pub/unifont/unifont-17.0.03/>

## Manual system packages / privileged configuration

On this Ubuntu 24.04 machine, the native compiler, CMake, Ninja, GDB, libpng
development files, Python venv support, and BlueZ are already installed.

Recommended (the local SDL workaround means it is not currently a blocker):

```sh
sudo apt update
sudo apt install libsdl2-dev
```

Optional, only for the corresponding later tasks:

```sh
sudo apt install gdb-multiarch   # inspect ARM ELF/disassembly with GDB
sudo apt install openocd        # only if SWD pads become accessible
```

For Linux BLE tests, BlueZ tools `bluetoothctl` and `btmon` are already installed.
If Bluetooth is disabled, enable it in desktop settings; only if the service
itself is disabled use `sudo systemctl enable --now bluetooth`.
Packet capture with `sudo btmon` may require privilege. It is not needed for
simulator rendering. Use a companion app for eventual OTA; do not grant broad
Bluetooth capabilities to the whole Python interpreter.

No Docker daemon, docker-group membership, USB udev rules, J-Link, or SWD probe
is required for the present host-only workflow. Hardware debugging would need
physical pad access and a probe; installing OpenOCD alone cannot replace that.

## Firmware builds: application only, never automatic flashing

Once the local ARM toolchain and SDK have been extracted:

```sh
bash dev/install-firmware-deps.sh  # after both archive downloads finish
bash dev/run.sh firmware
```

This selects **Release**, `PINETIME`, and **only** `pinetime-mcuboot-app`.
It generates an OTA package and resources but contains no upload/flash command.
Firmware Debug builds often exceed flash capacity. Preserve the ELF and map
files under `build-firmware/src/` for size analysis.

Do **not** use standalone `pinetime-app`, bootloader images, recovery-loader
images, full-flash HEX files, or generic OpenOCD flash tasks for BLE deployment.
The existing upstream build guide's standalone recommendation is not appropriate
for updating a sealed watch with MCUboot.

### Before any experimental OTA

1. Record the watch's InfiniTime version, bootloader version shown during boot,
   and whether the current application is validated. Do not assume a bootloader
   version from the repository's bundled files.
2. Keep a known-good official **MCUboot application DFU ZIP** and its matching
   resource ZIP offline, plus a working companion app (e.g. Gadgetbridge).
3. Identify the recovery procedure for the **installed** bootloader. Confirm
   recovery BLE availability and a way to return to the known-good app before
   trying experimental firmware. Older bootloaders may differ.
4. On supported bootloaders, holding the button to the **blue** pine cone
   requests rollback; **red** requests recovery. See
   `doc/gettingStarted/about-software.md` and the bootloader's documentation.
5. Charge the watch, keep the companion nearby, and change neither bootloader
   nor recovery firmware during notification development.
6. Leave the first experimental application **unvalidated**. Check notifications,
   BLE reconnect, reboot, watchdog behavior and battery behavior before
   validating. An unvalidated app should roll back on reset with a compatible
   bootloader. Validate only once confident.
7. External resources are separate from the firmware rollback mechanism.
   Preserve old resource files; avoid overwriting shared resources for the first
   renderer tests. Prefer compiled-in components initially if size permits.

No procedure makes a sealed watch impossible to brick. If recovery is missing
or cannot be verified, stop before experimental OTA; use a second development
watch with accessible SWD pads.

## Checks and baseline issues

The native Debug build, GDB breakpoint at `main`, desktop startup, headless
startup and simulator resource import were exercised successfully.
The Release `pinetime-mcuboot-app` build also completed using ARM GCC 15.3.Rel1
and SDK 15.3.0, including MCUboot image and DFU ZIP generation. Baseline linker
usage: 394,592 / 474,632 bytes FLASH (83.14%) and 23,900 / 65,536 bytes RAM
(36.47%). The RAM figure is static linker allocation, not measured peak
runtime memory. Build log: `.dev/firmware-build.log`; application DFU:
`build-firmware/src/pinetime-mcuboot-app-dfu-1.16.0.zip`.
This is a build verification, not authorization or a recommendation to flash.
The ASan/UBSan build also completes. The unmodified simulator reports
48 bytes of LittleFS allocations at exit under LeakSanitizer; a forced
headless SDL dummy-driver shutdown also produced an SDL fault. Therefore the
sanitizer environment is **not a clean test baseline yet**. Prefer the desktop
backend for interactive sanitizer tests and compare new findings against these
logs in `.dev/asan-window.log` and `.dev/asan-smoke.log`. These findings were
not suppressed or “fixed” by changing firmware code.

## Font candidate: GNU Unifont Johab 6/3/1

Recommended starting point: **GNU Unifont 17.0.03**, native **16×16, 1 bpp**
Hangul components, not rasterized outline fonts.

- Component source:
  `.dev/fonts/unifont-17.0.03/font/plane00/hangul/hangul-base.hex`
- Editable bitmap text: adjacent `hangul-base.txt`.
- Reference generator: `src/unigen-hangul.c`, `src/unihangul-support.c`,
  and `src/hangul.h` inside the Unifont distribution.
- Format specification: `man/unifont-johab631.5` in that distribution.
- [Design explanation](https://unifoundry.com/hangul/hangul-generation.html).

Its archive's `COPYING` explicitly dual-licenses the font under **SIL OFL 1.1**
or **GPL-2.0-or-later with the font embedding exception**. Non-font generator
code is GPL-2.0-or-later, compatible with this GPL-3.0-or-later firmware.
Preserve copyright and license notices, publish corresponding sources when
required, and mark modifications. Do not confuse the document-embedding exception
with a blanket firmware exception. The modern subset is now compiled into the
firmware; see `dev/IMPLEMENTATION.md` for exact footprint and coverage.

For modern precomposed Hangul U+AC00..U+D7A3:

- 19 initial consonants × 6 variants = 114 component bitmaps.
- 21 vowels × 3 variants = 63 component bitmaps.
- 27 final consonants × 1 variant = 27 component bitmaps.
- Total: **204 × 32 = 6,528 bytes**, plus optional filler, tables, code, cache,
  and any standalone jamo. The complete upstream file also includes archaic
  components and standalone letters; do not ship it all unnecessarily.
- Compare **11,172 × 32 = 357,504 bytes** for raw precomposed 16×16 syllables.

Keep UTF-8/Unicode notifications; “Johab” here describes internal component
composition, not converting BLE text to CP1361. Unicode decomposition uses
19 × 21 × **28** possibilities, including “no final consonant”.
The reference scheme has vowel-dependent variants, a special final-nieun case,
and a one-pixel final-consonant shift for some vowels; simply overlaying three
fixed jamo is insufficient.

For a 20×20 cell, retain 16×16 components and add two blank pixels on every
side at render time. Padding is not scaling and does not make the strokes
larger. Match the existing notification font's baseline and line height after
visual testing. A tightly packed 20×20 1-bpp output glyph is 50 bytes
(60 with byte-aligned rows), so expanding every stored component is unnecessary.
Do not generate all 11,172 LVGL glyphs for the device.

Preview the upstream **precomposed reference** glyphs (not an implementation
of our future runtime compositor):

```sh
.venv/bin/python dev/font-preview.py
```

Outputs: `.dev/fonts/hangul-preview.png` (native pixels) and
`.dev/fonts/hangul-preview-4x.png` (nearest-neighbor enlargement).
Compatibility jamo (`ㅋㅋ`, `ㅎㅎ`) use 51 additional glyphs in the current
implementation; they are not covered by the 204 syllable components themselves.
Decomposed Unicode jamo remain unsupported without normalization.
