CC := gcc
BUILD := build
KERNEL := $(BUILD)/fchicken.elf
CFLAGS := -std=gnu11 -O2 -Wall -Wextra -ffreestanding -fno-stack-protector -fno-pic -fno-pie -fno-builtin -fno-asynchronous-unwind-tables -m64 -mno-red-zone -mcmodel=kernel -mgeneral-regs-only
CPPFLAGS := -Ikernel/include -Ilimine-protocol/include
LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -T linker/linker.ld --build-id=none
SOURCES := kernel/core/entry.c kernel/core/kernel.c kernel/core/panic.c kernel/drivers/serial.c
OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(SOURCES))
.PHONY: all prepare clean
all: $(KERNEL)
prepare:
	@if [ ! -f limine-protocol/include/limine.h ]; then rm -rf limine-protocol; git clone --depth 1 https://github.com/limine-bootloader/limine-protocol.git limine-protocol; fi
$(KERNEL): $(OBJECTS) linker/linker.ld
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJECTS)
$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@
clean:
	rm -rf $(BUILD)
