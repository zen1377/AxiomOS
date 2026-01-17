# Compiler and assembler settings
ASM = nasm
CC = gcc
LD = ld

# Flags
ASMFLAGS = -f elf32 -g -F dwarf
CFLAGS = -m32 -std=gnu99 -ffreestanding -O2 -Wall -Wextra -I. -I./include -fno-pie -g
LDFLAGS = -melf_i386 -T linker.ld -nostdlib

# Directories
BUILD_DIR = build

# Files
KERNEL = $(BUILD_DIR)/kernel.bin
ISO = $(BUILD_DIR)/axiom.iso

# Source files
ASM_SRCS = boot/kernel.asm boot/disk.asm
C_SRCS = kernel.c \
         drivers/keyboard.c \
         drivers/mouse.c \
         drivers/terminal.c \
         drivers/sound.c \
         shell.c \
         string.c \
         memory.c \
         random.c \
         fs/vfs.c \
         fs/miniext.c \
         fs/simple_fs.c

# Object files
ASM_OBJS = $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))
C_OBJS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))
OBJS = $(ASM_OBJS) $(C_OBJS)

# Create required build directories
REQUIRED_DIRS = $(BUILD_DIR) $(BUILD_DIR)/boot $(BUILD_DIR)/drivers $(BUILD_DIR)/fs

# QEMU settings
QEMU = qemu-system-i386
QEMU_FLAGS = -m 128M

# Tools
TOOLS_DIR = tools
MKFS_MINIEXT = $(TOOLS_DIR)/mkfs_miniext
FSCK_MINIEXT = $(TOOLS_DIR)/fsck_miniext

.PHONY: all clean run run-iso run-iso-debug iso tools tools-all test-disk run-curses run-nographic run-sdl

# Default: build kernel+ISO and all tools in one command
all: $(REQUIRED_DIRS) $(ISO) tools-all

tools: $(MKFS_MINIEXT) $(FSCK_MINIEXT)

test-disk: tools
	dd if=/dev/zero of=test.img bs=1M count=32
	$(MKFS_MINIEXT) test.img 32
	$(FSCK_MINIEXT) test.img

run: $(REQUIRED_DIRS) $(KERNEL)
	@echo "Note: If you get 'gtk initialization failed', use 'make run-curses' or 'make run-nographic' instead"
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL) -display none -nographic 2>/dev/null || \
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL) -curses || \
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL) -nographic -serial mon:stdio

run-iso: $(REQUIRED_DIRS) $(ISO)
	$(QEMU) $(QEMU_FLAGS) -cdrom $(ISO) -boot d

# Run ISO with verbose output for debugging
run-iso-debug: $(REQUIRED_DIRS) $(ISO)
	$(QEMU) $(QEMU_FLAGS) -cdrom $(ISO) -boot d -d int,cpu_reset -D qemu.log

# Run QEMU in a terminal-based curses VGA mode (works without GTK/X)
run-curses: $(REQUIRED_DIRS) $(KERNEL)
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL) -curses

# Run QEMU headless, redirect serial to stdio (useful for CI/WSL)
run-nographic: $(REQUIRED_DIRS) $(KERNEL)
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL) -nographic -serial mon:stdio

# Use SDL display backend (useful if SDL is available instead of GTK)
run-sdl: $(REQUIRED_DIRS) $(KERNEL)
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL) -display sdl

# Create build directories
$(BUILD_DIR) $(BUILD_DIR)/boot $(BUILD_DIR)/drivers $(BUILD_DIR)/fs:
	mkdir -p $@

# Build rules
$(BUILD_DIR)/boot/%.o: boot/%.asm | $(BUILD_DIR)/boot
	$(ASM) $(ASMFLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/drivers/%.o: drivers/%.c | $(BUILD_DIR)/drivers
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/fs/%.o: fs/%.c | $(BUILD_DIR)/fs
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(REQUIRED_DIRS) $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $@

$(ISO): $(REQUIRED_DIRS) $(KERNEL)
	mkdir -p $(BUILD_DIR)/iso/boot/grub
	cp $(KERNEL) $(BUILD_DIR)/iso/boot/
	cp grub.cfg $(BUILD_DIR)/iso/boot/grub/
	grub-mkrescue -o $@ $(BUILD_DIR)/iso

# Build tools
$(MKFS_MINIEXT): tools/mkfs_miniext.c fs/miniext.h
	gcc -std=c99 -o $@ $< -lm

$(FSCK_MINIEXT): tools/fsck_miniext.c tools/stdio_custom.c tools/syscalls.c fs/miniext.h
	gcc -std=c99 -o $@ tools/fsck_miniext.c tools/stdio_custom.c tools/syscalls.c -lm

TOOLS_MINIEXT ?= tools/mkfs_miniext tools/fsck_miniext
WAVPLAY = tools/wavplay
RANDOM_TOOL = tools/random

tools-all: $(TOOLS_MINIEXT) $(WAVPLAY) $(RANDOM_TOOL)

$(WAVPLAY): tools/wavplay.c tools/stdio_custom.c tools/syscalls.c include/sound.h
	gcc -std=c99 -o $@ tools/wavplay.c tools/stdio_custom.c tools/syscalls.c -lm

$(RANDOM_TOOL): tools/random.c tools/stdio_custom.c tools/syscalls.c
	gcc -std=c99 -o $@ tools/random.c tools/stdio_custom.c tools/syscalls.c

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(MKFS_MINIEXT) $(FSCK_MINIEXT) $(WAVPLAY) $(RANDOM_TOOL) test.img disk.img