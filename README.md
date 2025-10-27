# Axiom OS

A minimalist educational operating system implementing core OS concepts from scratch. The project demonstrates low-level OS functionality including memory management, keyboard input handling, and a basic shell interface.

## Project Overview

Axiom OS is a 64-bit operating system that boots directly into a command-line interface. It features a memory management system, keyboard driver, and interactive shell with command history.

## Implemented Features

### Boot Process
- Multiboot2-compliant bootloader
- 64-bit long mode initialization
- Stack setup with 16KB allocation
- Early kernel initialization sequence

### Memory Management
- Simple heap allocator starting at 1MB
- Block-based memory management with coalescing
- Memory functions implemented:
  - `malloc()` with 8-byte alignment
  - `free()` with block merging
  - `calloc()` with zero initialization
  - `realloc()` for dynamic resizing
- Memory statistics tracking and reporting

### Terminal Interface
- VGA text-mode driver (80x25 characters)
- Color support with configurable:
  - System messages (light grey)
  - User input (white)
  - Error messages (red)
- Screen scrolling
- Cursor positioning
- Input buffering

### Keyboard Driver
- US QWERTY layout support
- Special key handling:
  - Caps Lock and Num Lock with LED indicators
  - Shift key for uppercase/symbols
  - Arrow keys for command history
- Numpad support with Num Lock functionality
- Scancode to ASCII conversion

### Shell Implementation
- Command history (100 entries) with up/down navigation
- Input editing with backspace support
- Command parser with whitespace trimming
- Built-in commands:
  - `help` - Display available commands
  - `clear` - Clear screen
  - `clear -h` - Clear command history
  - `echo <text>` - Display text
  - `echo <num><op><num>` - Basic calculator
    - Supports: +, -, *, /, ^ operations
  - `sswtch` - Show keyboard lock states
    - `-cl on/off` - Toggle Caps Lock
    - `-nl on/off` - Toggle Num Lock
  - `meminfo` - Display memory statistics
  - `history` - Show command history
  - `reboot` - Reboot system
  - `shutdown` - Shutdown system

### File System Commands
- `ls [path]` - List directory contents
- `cd [path]` - Change current directory
- `pwd` - Print working directory
- `mkdir <dir>` - Create directory
- `rmdir <dir>` - Remove directory
- `touch <file>` - Create empty file
- `rm <file>` - Remove file
- `mv <src> <dst>` - Move/rename file or directory
- `cp <src> <dst>` - Copy file
- `cat <file>` - Display file contents
- `rename <old> <new>` - Rename file or directory
- `chmod <mode> <file>` - Change file permissions

### String Library
- Standard string operations:
  - `strlen()` - Get string length
  - `strcpy()` - Copy strings
  - `strncpy()` - Copy with length limit
  - `strcmp()` - Compare strings
  - `strncmp()` - Compare with length limit
  - `trim()` - Remove leading/trailing whitespace
- Memory operations:
  - `memset()` - Fill memory
  - `memcpy()` - Copy memory blocks
- Utility functions:
  - `int_to_str()` - Integer to string conversion
  - `sscanf()` - Basic string parsing

## Building and Running

### Prerequisites
- NASM (Netwide Assembler)
- GCC cross-compiler for x86_64-elf
- GNU Make
- QEMU for testing (x86_64 architecture)

### Required Packages (Ubuntu/Debian)
```bash
sudo apt-get install build-essential nasm grub-pc-bin xorriso gcc-multilib
```

### Build Commands
```bash
# Build the kernel
make build

# Run in QEMU
make run

# Build ISO image
make iso

# Run ISO in QEMU
make run-iso

# Clean build files
make clean
```

## Memory Layout
- Kernel loads at 2MB physical address
- Stack: 16KB starting at boot
- Heap: 1MB size starting after kernel
- Memory map:
  - 0x00000000 - 0x001FFFFF: Reserved/Boot
  - 0x00200000 - 0x002FFFFF: Kernel
  - 0x00300000 - 0x003FFFFF: Heap

## Project Structure
```
.
├── boot/
│   └── kernel.asm      # Boot entry point
├── drivers/
│   └── keyboard.c      # Keyboard driver
├── include/
│   ├── io.h           # I/O port operations
│   ├── keyboard.h     # Keyboard definitions
│   ├── kernel.h       # Core kernel interface
│   ├── memory.h       # Memory management
│   ├── shell.h        # Shell interface
│   └── string.h       # String operations
├── kernel.c           # Main kernel code
├── linker.ld          # Linker script
├── Makefile           # Build system
├── memory.c           # Memory implementation
├── shell.c            # Shell implementation
└── string.c           # String library
```
## 🧭 Roadmap

### 0.2 — Sound Update
- Stable file system write support  
- Basic sound driver (system beeps)  
- `.wav` playback support  
- `neofetch` with ASCII logo  

### 0.3 — Device Update
- ATA/SATA drivers  
- PS/2 mouse support  
- Real-Time Clock (RTC)  
- I/O layer implementation  

### 0.4 — Storage Update
- Custom miniEXT file system  
- `fsck` utility  
- Disk monitoring tools  
- Optimized RAM disk  

### 0.5 — Memory Update
- Virtual memory (paging)  
- Page manager + swap  
- Memory protection between processes  

### 0.6 — Shell Update
- `-h` flag for commands  
- Utilities: `cat`, `echo`, `grep`-like tools  
- Improved TUI (colors, fonts, themes)  
- Random number generator  

### 0.7 — Language Update
- Ukrainian localization  
- Language switcher  
- Internationalization library  

### 0.8 — Security Update
- Access rights model  
- Shell password support  
- File permission checks  

### 0.9 — Network Update
- TCP/IP stack  
- `ping`, `ifconfig` utilities  
- Telnet server/client  

### 1.0 — GUI Update (Desktop milestone)
- Graphical desktop environment  
- Window manager  
- Icons, GUI mouse support  
- File manager, text editor, audio player 

## Contributing
Contributions are welcome! Please read the contributing guidelines before submitting pull requests.

## License

This project is available under the MIT License. See LICENSE for details.
