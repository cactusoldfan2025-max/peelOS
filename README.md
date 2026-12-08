# peelOS Phase 1

Phase 1 establishes the bare-metal AArch64 boot path and a C-rendered graphical
desktop mockup. Assembly enters EL1 and calls the Rust kernel; Rust initializes
the framebuffer and invokes the C desktop renderer. The HAL uses QEMU `ramfb`
on the `virt` machine and the VideoCore property mailbox on Raspberry Pi 3.
Use the serial console keys `0` (desktop), `1` (BananaNet), `2` (Files), and
`3` (Settings) to switch views; press `t` in Settings to change the accent
color. These are native C views, not JavaScript. BananaNet is an offline
preview, Files shows a demo directory list, and Settings is session-only.
There is not yet USB input, a VFS, persistent storage, or network browsing.

## Source layout

```text
boot/                 AArch64 entry assembly and linker scripts
hal/                  C hardware abstraction layer (UART and framebuffer)
kernel/nana/           Rust no_std Nana Kernel entry
gui/                  C framebuffer desktop UI
codecs/               C media decoders (Phase 3)
apps/                  Built-in app metadata and PEPKG source assets
tools/pepkg.c          Host-side peelOS package pack/list/verify/install tool
.devcontainer/         Codespaces image, tool installation, and editor setup
.github/workflows/     Build, QEMU smoke-test, and ISO packaging
```

The initial image is AArch64. The container also installs the 32-bit ARM
toolchain and Rust `armv7a-none-eabi` target for subsequent board work.

## Build and run in Codespaces

Open the repository in its dev container, or install dependencies in an Ubuntu
Codespace:

```sh
bash .devcontainer/setup.sh
make
make qemu
```

`make qemu` opens a QEMU GTK display with the C desktop. In a headless
Codespace, use `make qemu-headless` to verify boot over the serial console.
To build the Pi 3 kernel image and the ISO 9660 distribution bundle:

```sh
make rpi3
make iso
```

The built-in C desktop views can be packaged as `.pepkg` files. The `pepkg`
host utility supports packing, listing, CRC verification, and safe extraction:

```sh
make package-test
build/pepkg list build/packages/banananet.pepkg
build/pepkg install build/packages/banananet.pepkg build/installed
```

PEPKG packages currently install on the development host; the bare-metal OS
does not yet have a VFS or executable loader to install/run packages itself.
See [apps/pepkg-format.md](apps/pepkg-format.md) for the file format.

The GitHub Actions workflow runs the QEMU serial smoke test, builds the Pi 3
kernel image, tests PEPKG packages, packages `build/peelOS.iso`, and uploads
the ISO, packages, and raw kernel artifacts. The ISO is a **distribution bundle, not bootable media**:
Raspberry Pi hardware boots from a FAT-formatted SD card, not an ISO. Copy
`kernel8.img` and `config.txt` from the ISO's `BOOT` directory onto a Pi
boot partition that already contains the Raspberry Pi firmware files.

The AArch64 GCC cross-prefix defaults to `aarch64-linux-gnu-` in Ubuntu
(for example, `aarch64-linux-gnu-gcc`). Override it with
`make AARCH64_PREFIX=aarch64-elf-` when using an `aarch64-elf-` toolchain.
The 32-bit cross-prefix is `arm-none-eabi-`. The Rust kernel is built with
`cargo +nightly` for `aarch64-unknown-none`.

The Raspberry Pi mailbox backend currently targets the Pi 3 peripheral base.
Other Pi generations require selecting their peripheral base and validating
their firmware/framebuffer memory mapping before producing board images.
