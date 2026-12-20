CC := gcc
BUILD := build
KERNEL := $(BUILD)/fchicken.elf
ISO := $(BUILD)/FChicken-0.3.0-x86_64.iso
LIMINE_VERSION := 12.11.3
LIMINE_BINARY_DIR := $(BUILD)/limine-binary
LIMINE_TOOL := $(LIMINE_BINARY_DIR)/limine
ISO_ROOT := $(BUILD)/iso-root
CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -fno-pic -fno-pie -fno-builtin -fno-asynchronous-unwind-tables -m64 -march=x86-64 -mno-red-zone -mcmodel=kernel -mgeneral-regs-only
CPPFLAGS := -DFCHICKEN_TARGET_X86_64 -Ikernel/include -Ilimine-protocol/include
LDFLAGS := -nostdlib -static -Wl,-z,max-page-size=0x1000 -Wl,--build-id=none -T linker/linker.ld
C_SOURCES := kernel/core/entry.c kernel/core/kernel.c kernel/core/panic.c kernel/core/pmm.c kernel/core/heap.c kernel/core/scheduler.c kernel/core/shell.c kernel/core/vfs.c kernel/core/block.c kernel/core/partition.c kernel/core/fat16.c kernel/core/target.c kernel/lib/memory.c kernel/drivers/serial.c kernel/drivers/ata_pio.c kernel/arch/x86_64/gdt.c kernel/arch/x86_64/idt.c kernel/arch/x86_64/interrupts.c kernel/arch/x86_64/vmm.c
ASM_SOURCES := kernel/arch/x86_64/isr.S kernel/arch/x86_64/context.S
OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES)) $(patsubst %.S,$(BUILD)/%.o,$(ASM_SOURCES))
.PHONY: all prepare prepare-limine iso test-storage test-vfs test-fat16 clean
all: $(KERNEL)
test-storage:
	@mkdir -p $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel/include tests/block_test.c kernel/core/block.c kernel/core/partition.c kernel/lib/memory.c -o $(BUILD)/block-test
	$(BUILD)/block-test
test-vfs:
	@mkdir -p $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel/include tests/vfs_test.c kernel/core/vfs.c kernel/lib/memory.c -o $(BUILD)/vfs-test
	$(BUILD)/vfs-test
test-fat16:
	@mkdir -p $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel/include tests/fat16_test.c kernel/core/block.c kernel/core/partition.c kernel/core/fat16.c kernel/lib/memory.c -o $(BUILD)/fat16-test
	$(BUILD)/fat16-test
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
		rm -rf "$(LIMINE_BINARY_DIR)" "$(BUILD)/limine-binary.tar.gz"; \
		curl -fL "https://github.com/Limine-Bootloader/Limine/releases/download/v$(LIMINE_VERSION)/limine-binary.tar.gz" -o "$(BUILD)/limine-binary.tar.gz"; \
		echo "1bd3116e73f58024abd4b288e6045aa5b2b74a3be5326820c7b06a0a9a6d30e6  $(BUILD)/limine-binary.tar.gz" | sha256sum -c -; \
		mkdir -p "$(LIMINE_BINARY_DIR)"; \
		tar -xzf "$(BUILD)/limine-binary.tar.gz" -C "$(LIMINE_BINARY_DIR)" --strip-components=1; \
		$(MAKE) -C "$(abspath $(LIMINE_BINARY_DIR))"; \
		test -x "$(abspath $(LIMINE_TOOL))"; \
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
