#!/usr/bin/env bash
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"
mkdir -p .dev/toolchains

if [[ ! -x .dev/toolchains/arm-gnu-toolchain-15.3.rel1-x86_64-arm-none-eabi/bin/arm-none-eabi-gcc ]]; then
  tar -tJf .dev/downloads/arm-gcc.tar.xz > /dev/null
  tar -xJf .dev/downloads/arm-gcc.tar.xz -C .dev/toolchains
fi
if [[ ! -f .dev/toolchains/nRF5_SDK_15.3.0_59ac345/modules/nrfx/mdk/nrf52.h ]]; then
  unzip -tq .dev/downloads/nrf5sdk.zip > /dev/null
  unzip -q .dev/downloads/nrf5sdk.zip -d .dev/toolchains
fi
source dev/env.sh
arm-none-eabi-gcc --version
