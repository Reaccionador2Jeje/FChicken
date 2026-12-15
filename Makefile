CC := gcc
BUILD := build
KERNEL := $(BUILD)/fchicken.elf
ISO := $(BUILD)/FChicken-0.1.0-x86_64.iso
LIMINE_VERSION := 12.11.3
LIMINE_BINARY_DIR := $(BUILD)/limine-binary
LIMINE_SOURCE_DIR := $(BUILD)/limine-source
LIMINE_TOOL := $(LIMINE_SOURCE_DIR)/bin/limine
ISO_ROOT := $(BUILD)/iso-root

CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -fno-pic -fno-pie -fno-builtin -fno-asynchronous-unwind-tables -m64 -mno-red-zone -mcmodel=kernel -mgeneral-regs-only
CPPFLAGS := -Ikernel/include -Ilimine-protocol/include
LDFLAGS := -nostdlib -static -Wl,-z,max-page-size=0x1000 -Wl,--build-id=none -T linker/linker.ld
C_SOURCES := kernel/core/entry.c kernel/core/kernel.c kernel/core/panic.c kernel/core/pmm.c kernel/core/scheduler.c kernel/drivers/serial.c kernel/arch/x86_64/gdt.c kernel/arch/x86_64/idt.c kernel/arch/x86_64/interrupts.c
ASM_SOURCES := kernel/arch/x86_64/isr.S kernel/arch/x86_64/context.S
OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES)) $(patsubst %.S,$(BUILD)/%.o,$(ASM_SOURCES))

.PHONY: all prepare prepare-limine iso clean
all: $(KERNEL)

prepare:
	@if [ ! -f limine-protocol/include/limine.h ]; then rm -rf limine-protocol; git clone --depth 1 https://github.com/limine-bootloader/limine-protocol.git limine-protocol; fi

$(KERNEL): $(OBJECTS) linker/linker.ld
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJECTS)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -c $< -o $@

prepare-limine:
	@mkdir -p $(BUILD)
	@if [ ! -x "$(LIMINE_TOOL)" ] || [ ! -f "$(LIMINE_BINARY_DIR)/limine-bios.sys" ]; then \
		rm -rf "$(LIMINE_BINARY_DIR)" "$(LIMINE_SOURCE_DIR)" "$(BUILD)/limine-binary.tar.gz" "$(BUILD)/limine-source.tar.gz"; \
		curl -fL "https://github.com/Limine-Bootloader/Limine/releases/download/v$(LIMINE_VERSION)/limine-binary.tar.gz" -o "$(BUILD)/limine-binary.tar.gz"; \
		curl -fL "https://github.com/Limine-Bootloader/Limine/releases/download/v$(LIMINE_VERSION)/limine-$(LIMINE_VERSION).tar.gz" -o "$(BUILD)/limine-source.tar.gz"; \
		mkdir -p "$(LIMINE_BINARY_DIR)" "$(LIMINE_SOURCE_DIR)"; \
		tar -xzf "$(BUILD)/limine-binary.tar.gz" -C "$(LIMINE_BINARY_DIR)" --strip-components=1; \
		tar -xzf "$(BUILD)/limine-source.tar.gz" -C "$(LIMINE_SOURCE_DIR)" --strip-components=1; \
		cd "$(LIMINE_SOURCE_DIR)" && ./bootstrap && CC_FOR_TARGET=gcc LD_FOR_TARGET=ld OBJCOPY_FOR_TARGET=objcopy OBJDUMP_FOR_TARGET=objdump READELF_FOR_TARGET=readelf ./configure --enable-bios && mkdir -p "$(abspath $(LIMINE_SOURCE_DIR))/bin" && cp -a "$(abspath $(LIMINE_BINARY_DIR))"/. "$(abspath $(LIMINE_SOURCE_DIR))/bin/" && $(MAKE) -C "$(abspath $(LIMINE_SOURCE_DIR))" limine && test -x "$(abspath $(LIMINE_TOOL))"; \
	fi

iso: $(KERNEL) prepare-limine
	rm -rf "$(ISO_ROOT)"
	mkdir -p "$(ISO_ROOT)/boot" "$(ISO_ROOT)/EFI/BOOT"
	cp "$(KERNEL)" "$(ISO_ROOT)/boot/fchicken.elf"
	cp boot/limine.conf "$(ISO_ROOT)/limine.conf"
	cp "$(LIMINE_BINARY_DIR)/limine-bios.sys" "$(ISO_ROOT)/limine-bios.sys"
	cp "$(LIMINE_BINARY_DIR)/limine-bios-cd.bin" "$(ISO_ROOT)/limine-bios-cd.bin"
	cp "$(LIMINE_BINARY_DIR)/limine-uefi-cd.bin" "$(ISO_ROOT)/limine-uefi-cd.bin"
	cp "$(LIMINE_BINARY_DIR)/BOOTX64.EFI" "$(ISO_ROOT)/EFI/BOOT/BOOTX64.EFI"
	xorriso -as mkisofs -R -r -J -b limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table --efi-boot limine-uefi-cd.bin -efi-boot-part --efi-boot-image --protective-msdos-label "$(ISO_ROOT)" -o "$(ISO)"
	"$(LIMINE_TOOL)" bios-install "$(ISO)"
	@echo "ISO created: $(ISO)"
	@du -h "$(ISO)"

clean:
	rm -rf $(BUILD)
