; =====================================================================
;  DEMO-OS 2.0 stage1 bootloader
;  Queries the BIOS floppy geometry (INT 13h AH=08h) and loads
;  KERNEL_SECTORS sectors starting at sector 2 of the disk into
;  0x1000:0000 (linear 0x10000), advancing ES by 0x1000 every time
;  the 64 KB offset wraps. Then far-jumps to 0x1000:0000.
; =====================================================================
bits 16
org 0x7C00

start:
    cli
    cld
    xor ax, ax
    mov ds, ax
    mov ss, ax
    mov sp, 0x7B00
    mov [boot_drive], dl

    ; ---- query geometry ----
    mov [spt], byte 18
    mov [heads], byte 2
    mov ah, 8
    mov dl, [boot_drive]
    xor di, di
    mov es, di
    int 0x13
    jc .geom_done
    and cl, 0x3F
    test cl, cl
    jz .geom_done
    mov [spt], cl
    inc dh              ; DH = max head number (0-based) -> store head COUNT = DH+1
    mov [heads], dh

.geom_done:
    mov word [buf_seg], 0x1000
    mov word [buf_off], 0
    mov byte [cyl], 0
    mov byte [head], 0
    mov byte [sec], 2
    mov word [remain], KERNEL_SECTORS

read_loop:
    mov byte [tries], 5
.try:
    mov ax, [buf_seg]
    mov es, ax
    mov bx, [buf_off]
    mov dl, [boot_drive]
    mov dh, [head]
    mov ch, [cyl]
    mov cl, [sec]
    mov ax, 0x0201          ; AH=2 read, AL=1 sector
    int 0x13
    jnc ok
    ; reset controller and retry the same sector
    xor ah, ah
    mov dl, [boot_drive]
    int 0x13
    dec byte [tries]
    jnz .try
    jmp $                   ; give up: hang here

ok:
    mov ax, [buf_off]
    add ax, 512
    jc .wrap
    mov [buf_off], ax
    jmp .adv
.wrap:
    mov word [buf_off], 0
    mov ax, [buf_seg]
    add ax, 0x1000
    mov [buf_seg], ax
.adv:
    ; ---- advance CHS ----
    inc byte [sec]
    mov al, [sec]
    cmp al, [spt]
    jbe .same_head          ; sec <= spt -> still on this track
    mov byte [sec], 1
    inc byte [head]
    mov al, [head]
    cmp al, [heads]
    jb .same_head
    mov byte [head], 0
    inc byte [cyl]
.same_head:
    dec word [remain]
    jnz read_loop

    ; --- all loaded: far jump to 0x1000:0000 ---
    db 0EAh                 ; jmp far
    dw 0x0000
    dw 0x1000

boot_drive: db 0
tries:      db 5
spt:        db 18
heads:      db 2
cyl:        db 0
head:       db 0
sec:        db 2
buf_seg:    dw 0x1000
buf_off:    dw 0
remain:     dw 0

times 510-($-$$) db 0
dw 0xAA55
