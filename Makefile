SHELL := /bin/bash

BUILD_DIR := build
CARGO := cargo +nightly
AARCH64_PREFIX ?= aarch64-linux-gnu-
ARM_PREFIX ?= arm-none-eabi-
AARCH64_CC := $(AARCH64_PREFIX)gcc
AARCH64_OBJCOPY := $(AARCH64_PREFIX)objcopy
HOSTCC ?= cc

CFLAGS := -std=c11 -O2 -Wall -Wextra -Werror -ffreestanding \
          -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
          -mgeneral-regs-only -mcpu=cortex-a53 -Ihal -Igui -Iapps
ASFLAGS := -ffreestanding -fno-pic -fno-pie -mcpu=cortex-a53
LDFLAGS := -nostdlib -static -Wl,--build-id=none -Wl,--gc-sections
RUST_TARGET := aarch64-unknown-none
RUST_LIB := kernel/nana/target/$(RUST_TARGET)/release/libnana_kernel.a

.PHONY: all clean qemu qemu-headless rpi3 iso app-packages package-test check-tools

all: $(BUILD_DIR)/peelos-virt.elf

check-tools:
	@command -v $(AARCH64_CC) >/dev/null || { echo "Missing $(AARCH64_CC). Run .devcontainer/setup.sh."; exit 1; }
	@command -v cargo >/dev/null || { echo "Missing cargo. Run .devcontainer/setup.sh."; exit 1; }
	@command -v qemu-system-aarch64 >/dev/null || { echo "Missing qemu-system-aarch64. Run .devcontainer/setup.sh."; exit 1; }

$(BUILD_DIR):
	mkdir -p $@

$(RUST_LIB):
	$(CARGO) build --manifest-path kernel/nana/Cargo.toml --release --target $(RUST_TARGET)

$(BUILD_DIR)/boot-virt.o: boot/boot.S | $(BUILD_DIR)
	$(AARCH64_CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/framebuffer-virt.o: hal/framebuffer.c hal/framebuffer.h | $(BUILD_DIR)
	$(AARCH64_CC) $(CFLAGS) -DHAL_QEMU_VIRT -c $< -o $@

$(BUILD_DIR)/desktop-virt.o: gui/desktop.c hal/framebuffer.h | $(BUILD_DIR)
	$(AARCH64_CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/app-%-virt.o: apps/%/app.c apps/apps.h gui/gui.h hal/framebuffer.h | $(BUILD_DIR)
	$(AARCH64_CC) $(CFLAGS) -c $< -o $@

VIRT_APP_OBJECTS := $(BUILD_DIR)/app-banananet-virt.o $(BUILD_DIR)/app-files-virt.o $(BUILD_DIR)/app-settings-virt.o

$(BUILD_DIR)/peelos-virt.elf: $(BUILD_DIR)/boot-virt.o $(BUILD_DIR)/framebuffer-virt.o $(BUILD_DIR)/desktop-virt.o $(VIRT_APP_OBJECTS) $(RUST_LIB) boot/linker-virt.ld
	$(AARCH64_CC) $(LDFLAGS) -T boot/linker-virt.ld \
		$(BUILD_DIR)/boot-virt.o $(BUILD_DIR)/framebuffer-virt.o $(BUILD_DIR)/desktop-virt.o $(VIRT_APP_OBJECTS) \
		$(RUST_LIB) -o $@

$(BUILD_DIR)/boot-rpi3.o: boot/boot.S | $(BUILD_DIR)
	$(AARCH64_CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/framebuffer-rpi3.o: hal/framebuffer.c hal/framebuffer.h | $(BUILD_DIR)
	$(AARCH64_CC) $(CFLAGS) -DRPI_PERIPHERAL_BASE=0x3f000000UL -c $< -o $@

$(BUILD_DIR)/desktop-rpi3.o: gui/desktop.c hal/framebuffer.h | $(BUILD_DIR)
	$(AARCH64_CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/app-%-rpi3.o: apps/%/app.c apps/apps.h gui/gui.h hal/framebuffer.h | $(BUILD_DIR)
	$(AARCH64_CC) $(CFLAGS) -c $< -o $@

RPI3_APP_OBJECTS := $(BUILD_DIR)/app-banananet-rpi3.o $(BUILD_DIR)/app-files-rpi3.o $(BUILD_DIR)/app-settings-rpi3.o

$(BUILD_DIR)/peelos-rpi3.elf: $(BUILD_DIR)/boot-rpi3.o $(BUILD_DIR)/framebuffer-rpi3.o $(BUILD_DIR)/desktop-rpi3.o $(RPI3_APP_OBJECTS) $(RUST_LIB) boot/linker-rpi3.ld
	$(AARCH64_CC) $(LDFLAGS) -T boot/linker-rpi3.ld \
		$(BUILD_DIR)/boot-rpi3.o $(BUILD_DIR)/framebuffer-rpi3.o $(BUILD_DIR)/desktop-rpi3.o $(RPI3_APP_OBJECTS) \
		$(RUST_LIB) -o $@

rpi3: $(BUILD_DIR)/peelos-rpi3.elf
	$(AARCH64_OBJCOPY) -O binary $< $(BUILD_DIR)/kernel8.img

$(BUILD_DIR)/pepkg: tools/pepkg.c | $(BUILD_DIR)
	$(HOSTCC) -std=c11 -O2 -Wall -Wextra -Werror $< -o $@

app-packages: $(BUILD_DIR)/pepkg
	mkdir -p $(BUILD_DIR)/packages
	$(BUILD_DIR)/pepkg pack banananet 0.1.0 $(BUILD_DIR)/packages/banananet.pepkg \
		apps/banananet/manifest.txt apps/banananet/README.md apps/banananet/app.c
	$(BUILD_DIR)/pepkg pack files 0.1.0 $(BUILD_DIR)/packages/files.pepkg \
		apps/files/manifest.txt apps/files/README.md apps/files/app.c
	$(BUILD_DIR)/pepkg pack settings 0.1.0 $(BUILD_DIR)/packages/settings.pepkg \
		apps/settings/manifest.txt apps/settings/README.md apps/settings/app.c

package-test: app-packages
	$(BUILD_DIR)/pepkg verify $(BUILD_DIR)/packages/banananet.pepkg
	$(BUILD_DIR)/pepkg list $(BUILD_DIR)/packages/files.pepkg
	rm -rf $(BUILD_DIR)/package-test
	$(BUILD_DIR)/pepkg install $(BUILD_DIR)/packages/settings.pepkg $(BUILD_DIR)/package-test
	cmp apps/settings/manifest.txt $(BUILD_DIR)/package-test/apps/settings/manifest.txt
	if $(BUILD_DIR)/pepkg pack bad 1.0 $(BUILD_DIR)/packages/unsafe.pepkg ../README.md; then \
		echo "Unsafe package path was accepted."; exit 1; \
	fi

iso: all rpi3 app-packages
	command -v genisoimage >/dev/null || { echo "Missing genisoimage."; exit 1; }
	mkdir -p $(BUILD_DIR)/iso-root/BOOT $(BUILD_DIR)/iso-root/PACKAGES
	cp $(BUILD_DIR)/kernel8.img $(BUILD_DIR)/iso-root/BOOT/
	cp $(BUILD_DIR)/peelos-rpi3.elf $(BUILD_DIR)/iso-root/BOOT/
	cp $(BUILD_DIR)/peelos-virt.elf $(BUILD_DIR)/iso-root/BOOT/
	cp boot/rpi3-config.txt $(BUILD_DIR)/iso-root/BOOT/config.txt
	cp boot/ISO-README.txt $(BUILD_DIR)/iso-root/BOOT/
	cp $(BUILD_DIR)/packages/*.pepkg $(BUILD_DIR)/iso-root/PACKAGES/
	genisoimage -quiet -R -J -V PEELOS -o $(BUILD_DIR)/peelOS.iso $(BUILD_DIR)/iso-root

qemu: $(BUILD_DIR)/peelos-virt.elf
	qemu-system-aarch64 -M virt,gic-version=2 -nodefaults -cpu cortex-a53 -m 256M \
		-device ramfb -display gtk -serial stdio -monitor none \
		-kernel $(BUILD_DIR)/peelos-virt.elf

qemu-headless: $(BUILD_DIR)/peelos-virt.elf
	qemu-system-aarch64 -M virt,gic-version=2 -nodefaults -cpu cortex-a53 -m 256M \
		-device ramfb -display none -serial stdio -monitor none \
		-kernel $(BUILD_DIR)/peelos-virt.elf

clean:
	rm -rf $(BUILD_DIR) kernel/nana/target
