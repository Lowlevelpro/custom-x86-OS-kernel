# Makefile for our educational x86 kernel.
#
# We're using the host's regular gcc/ld with -m32, rather than a proper
# i686-elf cross-compiler. That's the "quick start" approach recommended
# by OSDev.org's Bare Bones tutorial when a cross-compiler isn't set up;
# a cross-compiler is more correct long-term (it can't accidentally pull
# in host-specific assumptions) but this is simpler to get running fast.

CC      = gcc
AS      = nasm
LD      = ld

CFLAGS  = -m32 -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector \
          -fno-pic -nostdlib -nostdinc -Wall -Wextra -Iinclude -O2
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

BUILD   = build
ISO_DIR = iso

C_SOURCES = $(wildcard src/*.c)
S_SOURCES = $(wildcard src/*.s) boot/boot.s

C_OBJECTS = $(patsubst src/%.c,$(BUILD)/%.o,$(C_SOURCES))
S_OBJECTS = $(patsubst %.s,$(BUILD)/%.o,$(notdir $(S_SOURCES)))

KERNEL = $(BUILD)/kernel.bin
ISO    = $(BUILD)/myos.iso

.PHONY: all clean run run-iso iso

all: $(KERNEL)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.s | $(BUILD)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD)/boot.o: boot/boot.s | $(BUILD)
	$(AS) $(ASFLAGS) $< -o $@

$(KERNEL): $(BUILD)/boot.o $(C_OBJECTS) $(S_OBJECTS)
	$(LD) $(LDFLAGS) -o $@ $^

# Build a bootable ISO using GRUB as the bootloader.
iso: $(KERNEL)
	mkdir -p $(ISO_DIR)/boot/grub
	cp $(KERNEL) $(ISO_DIR)/boot/kernel.bin
	cp grub.cfg $(ISO_DIR)/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) $(ISO_DIR) 2>/dev/null

# Run directly as a Multiboot kernel -- no ISO/bootloader needed, QEMU's
# -kernel flag understands Multiboot images itself. Fastest inner loop
# while developing.
run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -serial stdio

# Run via the full GRUB ISO path, closer to how real hardware would boot it.
run-iso: iso
	qemu-system-i386 -cdrom $(ISO) -serial stdio

clean:
	rm -rf $(BUILD) $(ISO_DIR)
