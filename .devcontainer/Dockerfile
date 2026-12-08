FROM mcr.microsoft.com/devcontainers/base:ubuntu

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
       ca-certificates curl git make pkg-config \
       gcc-aarch64-linux-gnu g++-aarch64-linux-gnu binutils-aarch64-linux-gnu \
       gcc-arm-none-eabi binutils-arm-none-eabi \
       qemu-system-arm qemu-system-gui genisoimage \
    && rm -rf /var/lib/apt/lists/*
