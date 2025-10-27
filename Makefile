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
ISO = $(BUILD_DIR)/arkane.iso

# Source files
ASM_SRCS = boot/kernel.asm
C_SRCS = kernel.c \
         drivers/keyboard.c \
         drivers/mouse.c \
         drivers/terminal.c \
         shell.c \
         string.c \
         memory.c \
         fs/vfs.c

# Object files
ASM_OBJS = $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))
C_OBJS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))
OBJS = $(ASM_OBJS) $(C_OBJS)

# Create required build directories
REQUIRED_DIRS = $(BUILD_DIR) $(BUILD_DIR)/boot $(BUILD_DIR)/drivers $(BUILD_DIR)/fs

# QEMU settings
QEMU = qemu-system-i386
QEMU_FLAGS = -m 128M -display gtk

.PHONY: all clean run run-iso iso

all: $(REQUIRED_DIRS) $(ISO)

run: $(REQUIRED_DIRS) $(KERNEL)
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL)

run-iso: $(REQUIRED_DIRS) $(ISO)
	$(QEMU) $(QEMU_FLAGS) -cdrom $(ISO)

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

clean:
	rm -rf $(BUILD_DIR)