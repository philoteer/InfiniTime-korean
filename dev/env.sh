#!/usr/bin/env bash

INFINITIME_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
unset PYTHONPATH PYTHONHOME
export VIRTUAL_ENV="$INFINITIME_ROOT/.venv"
export ARM_NONE_EABI_TOOLCHAIN_PATH="$INFINITIME_ROOT/.dev/toolchains/arm-gnu-toolchain-15.3.rel1-x86_64-arm-none-eabi"
export NRF5_SDK_PATH="$INFINITIME_ROOT/.dev/toolchains/nRF5_SDK_15.3.0_59ac345"
export PATH="$INFINITIME_ROOT/.venv/bin:$INFINITIME_ROOT/.dev/npm/node_modules/.bin:$INFINITIME_ROOT/.dev/toolchains/node-v22.16.0-linux-x64/bin:$ARM_NONE_EABI_TOOLCHAIN_PATH/bin:$PATH"
