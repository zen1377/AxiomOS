; Disk I/O routines
section .text
global disk_read_sector
global disk_write_sector

; Read sector: void disk_read_sector(uint32_t lba, uint8_t* buffer)
disk_read_sector:
    push ebp
    mov ebp, esp
    pushad
    
    mov edx, 0x1F6       ; Port for drive and head
    mov al, 0xE0         ; Drive 0, LBA mode
    out dx, al
    
    mov edx, 0x1F2       ; Sector count port
    mov al, 1            ; Read one sector
    out dx, al
    
    mov edx, 0x1F3       ; LBA low port
    mov eax, [ebp + 8]   ; LBA parameter
    out dx, al
    
    mov edx, 0x1F4       ; LBA mid port
    mov eax, [ebp + 8]
    shr eax, 8
    out dx, al
    
    mov edx, 0x1F5       ; LBA high port
    mov eax, [ebp + 8]
    shr eax, 16
    out dx, al
    
    mov edx, 0x1F7       ; Command port
    mov al, 0x20         ; Read command
    out dx, al
    
.wait_ready:
    in al, dx
    test al, 8           ; Check if ready for transfer
    jz .wait_ready
    
    mov ecx, 256         ; 256 words = 512 bytes
    mov edx, 0x1F0       ; Data port
    mov edi, [ebp + 12]  ; Buffer
    rep insw             ; Read data
    
    popad
    pop ebp
    ret

; Write sector: void disk_write_sector(uint32_t lba, uint8_t* buffer)
disk_write_sector:
    push ebp
    mov ebp, esp
    pushad
    
    mov edx, 0x1F6       ; Port for drive and head
    mov al, 0xE0         ; Drive 0, LBA mode
    out dx, al
    
    mov edx, 0x1F2       ; Sector count port
    mov al, 1            ; Write one sector
    out dx, al
    
    mov edx, 0x1F3       ; LBA low port
    mov eax, [ebp + 8]   ; LBA parameter
    out dx, al
    
    mov edx, 0x1F4       ; LBA mid port
    mov eax, [ebp + 8]
    shr eax, 8
    out dx, al
    
    mov edx, 0x1F5       ; LBA high port
    mov eax, [ebp + 8]
    shr eax, 16
    out dx, al
    
    mov edx, 0x1F7       ; Command port
    mov al, 0x30         ; Write command
    out dx, al
    
.wait_ready:
    in al, dx
    test al, 8           ; Check if ready for transfer
    jz .wait_ready
    
    mov ecx, 256         ; 256 words = 512 bytes
    mov edx, 0x1F0       ; Data port
    mov esi, [ebp + 12]  ; Buffer
    rep outsw            ; Write data
    
    mov edx, 0x1F7       ; Command port
.wait_done:
    in al, dx
    test al, 0x80        ; Check if busy
    jnz .wait_done
    
    popad
    pop ebp
    ret