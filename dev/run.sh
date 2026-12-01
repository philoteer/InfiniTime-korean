#!/usr/bin/env bash
set -euo pipefail
source "$(dirname -- "${BASH_SOURCE[0]}")/env.sh"
cd "$INFINITIME_ROOT"

configure_sim() {
  local build="$1"
  shift
  local sdl=()
  if [[ -d "$INFINITIME_ROOT/.dev/sdl2/usr" ]]; then
    sdl+=("-DSDL2_DIR=$INFINITIME_ROOT/.dev/sdl2/usr/lib/x86_64-linux-gnu/cmake/SDL2")
    sdl+=("-DCMAKE_C_FLAGS=-isystem $INFINITIME_ROOT/.dev/sdl2/usr/include/x86_64-linux-gnu")
    sdl+=("-DCMAKE_CXX_FLAGS=-isystem $INFINITIME_ROOT/.dev/sdl2/usr/include/x86_64-linux-gnu")
  fi
  cmake -G Ninja -S .dev/InfiniSim -B "$build" \
    "-DInfiniTime_DIR=$INFINITIME_ROOT" \
    "-DPython3_EXECUTABLE=$INFINITIME_ROOT/.venv/bin/python3" \
    "-DLV_FONT_CONV=$INFINITIME_ROOT/.dev/npm/node_modules/.bin/lv_font_conv" \
    -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DBUILD_RESOURCES=ON -DWITH_PNG=ON -DMONITOR_ZOOM=2 \
    "${sdl[@]}" "$@"
}

case "${1:-help}" in
  test)
    reference=""
    if [[ -f .dev/fonts/unifont-17.0.03/font/plane00/hangul-syllables.hex ]]; then
      reference="$INFINITIME_ROOT/.dev/fonts/unifont-17.0.03/font/plane00/hangul-syllables.hex"
    fi
    cmake -G Ninja -S tests/hangul -B build/hangul-tests \
      -DCMAKE_BUILD_TYPE=Debug -DSANITIZERS=ON \
      "-DPython3_EXECUTABLE=$INFINITIME_ROOT/.venv/bin/python3" \
      "-DLV_FONT_CONV=$INFINITIME_ROOT/.dev/npm/node_modules/.bin/lv_font_conv" \
      "-DUNIFONT_REFERENCE=$reference"
    cmake --build build/hangul-tests --parallel 2
    ctest --test-dir build/hangul-tests --output-on-failure
    ;;
  sim)
    configure_sim build-sim
    cmake --build build-sim --parallel 2
    ;;
  asan)
    configure_sim build-sim-asan \
      '-DCMAKE_C_FLAGS_DEBUG=-g -Og -fsanitize=address,undefined -fno-omit-frame-pointer' \
      '-DCMAKE_CXX_FLAGS_DEBUG=-g -Og -fsanitize=address,undefined -fno-omit-frame-pointer' \
      '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
    cmake --build build-sim-asan --parallel 2
    ;;
  run|debug|run-asan|smoke|resources)
    mode="$1"
    shift
    build=build-sim
    [[ "$mode" != run-asan ]] || build=build-sim-asan
    mkdir -p "$build/runtime"
    cd "$build/runtime"
    case "$mode" in
      resources) exec ../littlefs-do res load ../resources/infinitime-resources-*.zip ;;
      debug) exec gdb --args ../infinisim "$@" ;;
      smoke)
        set +e
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 5s ../infinisim "$@"
        result=$?
        [[ "$result" == 124 ]] && exit 0
        exit "$result"
        ;;
      *) exec ../infinisim "$@" ;;
    esac
    ;;
  firmware)
    cmake -G Ninja -S . -B build-firmware \
      "-DCMAKE_TOOLCHAIN_FILE=$INFINITIME_ROOT/cmake-nRF5x/arm-gcc-toolchain.cmake" \
      "-DARM_NONE_EABI_TOOLCHAIN_BIN_PATH=$ARM_NONE_EABI_TOOLCHAIN_PATH/bin" \
      "-DARM_NONE_EABI_TOOLCHAIN_PATH=$ARM_NONE_EABI_TOOLCHAIN_PATH" \
      "-DNRF5_SDK_PATH=$NRF5_SDK_PATH" \
      "-DPython3_EXECUTABLE=$INFINITIME_ROOT/.venv/bin/python3" \
      "-DLV_FONT_CONV=$INFINITIME_ROOT/.dev/npm/node_modules/.bin/lv_font_conv" \
      -DCMAKE_BUILD_TYPE=Release -DTARGET_DEVICE=PINETIME \
      -DBUILD_DFU=ON -DBUILD_RESOURCES=ON
    cmake --build build-firmware --target pinetime-mcuboot-app --parallel 2
    ;;
  *)
    echo "Usage: bash dev/run.sh {test|sim|asan|run|debug|run-asan|smoke|resources|firmware}"
    ;;
esac
