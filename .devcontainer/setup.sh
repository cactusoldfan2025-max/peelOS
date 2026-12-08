#!/usr/bin/env bash
set -euo pipefail

if [[ "$(id -u)" -eq 0 ]]; then
    SUDO=()
else
    SUDO=(sudo)
fi

if ! command -v aarch64-linux-gnu-gcc >/dev/null 2>&1 ||
   ! command -v arm-none-eabi-gcc >/dev/null 2>&1 ||
   ! command -v qemu-system-aarch64 >/dev/null 2>&1; then
    "${SUDO[@]}" apt-get update
    "${SUDO[@]}" env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        ca-certificates curl git make pkg-config \
        gcc-aarch64-linux-gnu g++-aarch64-linux-gnu binutils-aarch64-linux-gnu \
        gcc-arm-none-eabi binutils-arm-none-eabi \
        qemu-system-arm qemu-system-gui genisoimage
fi

if ! command -v rustup >/dev/null 2>&1; then
    curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y --profile minimal
fi

export PATH="${HOME}/.cargo/bin:${PATH}"
rustup toolchain install nightly --profile minimal --component rust-src
rustup target add --toolchain nightly aarch64-unknown-none armv7a-none-eabi

printf '\npeelOS toolchains ready.\n'
printf 'AArch64 GCC prefix: aarch64-linux-gnu-\n'
printf 'ARM 32-bit GCC prefix: arm-none-eabi-\n'
