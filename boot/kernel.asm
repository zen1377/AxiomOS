; Multiboot header constants
MBOOT_PAGE_ALIGN    equ 1<<0    ; Load kernel and modules on page boundaries
MBOOT_MEM_INFO      equ 1<<1    ; Provide kernel with memory info
MBOOT_HEADER_MAGIC  equ 0x1BADB002 ; Multiboot Magic value
MBOOT_HEADER_FLAGS  equ MBOOT_PAGE_ALIGN | MBOOT_MEM_INFO
MBOOT_CHECKSUM      equ -(MBOOT_HEADER_MAGIC + MBOOT_HEADER_FLAGS)

section .multiboot
align 4
    dd MBOOT_HEADER_MAGIC        ; magic number
    dd MBOOT_HEADER_FLAGS        ; flags
    dd MBOOT_CHECKSUM           ; checksum

section .bss
align 16
stack_bottom:
    resb 16384                   ; 16 KB for stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    mov esp, stack_top           ; Set up the stack
    
    push ebx                     ; Push multiboot info pointer
    
    cli                         ; Disable interrupts initially
    call kernel_main            ; Call kernel
    
    ; Enable interrupts after kernel initialization
    sti                         ; Enable interrupts
    
.hang:
    hlt                         ; Halt the CPU
    jmp .hang                   ; If we return, just hang

section .note.GNU-stack noalloc noexec nowrite progbits