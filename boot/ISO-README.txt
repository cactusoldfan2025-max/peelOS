peelOS Phase 1 build bundle

This ISO 9660 file is a distribution bundle, not bootable media.
Raspberry Pi boards boot from a FAT-formatted SD card, not an ISO.

The BOOT directory contains the Pi 3 kernel image, a QEMU virt ELF, and
config.txt. The PACKAGES directory contains PEPKG v1 application metadata
packages. Copy kernel8.img and config.txt onto a FAT boot
partition that already contains the Raspberry Pi firmware files.

For graphical QEMU testing, boot peelos-virt.elf with a QEMU virt machine
and ramfb device. See the repository README for the exact command.
