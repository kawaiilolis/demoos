; =====================================================================
;  DemoOS 2.0 - Retro Art & Sound OS
;  32-bit protected mode kernel, VBE 1280x800x32 linear framebuffer.
;  Entry: 16-bit stub switches to flat 32-bit protected mode.
; =====================================================================
bits 16
org 0x10000

%include "defs.inc"

start16:
    cli
    cld
    ; fast A20 gate
    in al, 0x92
    or al, 2
    and al, 0xFE
    out 0x92, al

    mov ax, 0x1000
    mov ds, ax
    mov bx, gdt_desc - 0x10000
    lgdt [bx]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; far jump to 32-bit flat code (selector 0x08)
    db 0x66, 0xEA
    dd pm_start
    dw 0x0008

bits 32

pm_start:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x0009F000

    ; enable SSE2 (CR0.EM=0, CR0.MP=1, CR4.OSFXSR=1, CR4.OSXMMEXCPT=1):
    ; fill_rect / blit_rect use 16-byte movdqu stores for speed.
    mov eax, cr0
    and eax, ~(1 << 2)
    or eax, (1 << 1)
    mov cr0, eax
    mov eax, cr4
    or eax, (1 << 9) | (1 << 10)
    mov cr4, eax
    fninit

    call init_video
    call init_wheel32
    call init_timebase
    call init_speaker
    call init_mouse
    call vmm_init
    call init_interrupts
    call init_gui

hang:
    hlt
    jmp hang

; ---------------------------------------------------------------------
;  GDT
; ---------------------------------------------------------------------
align 8
gdt_start:
    dq 0
    ; code: base 0, limit 4GB, 32-bit, ring 0
    dw 0xFFFF, 0x0000
    db 0x00, 0x9A, 0xCF, 0x00
    ; data: base 0, limit 4GB, 32-bit, ring 0
    dw 0xFFFF, 0x0000
    db 0x00, 0x92, 0xCF, 0x00
gdt_end:
gdt_desc:
    dw gdt_end - gdt_start - 1
    dd gdt_start
    dw 0

; ---------------------------------------------------------------------
;  Data
; ---------------------------------------------------------------------
%include "assets.inc"

lfb_base    dd 0
vbe_xres    dd 0
vbe_yres    dd 0
vbe_bpp     dd 0
vbe_enable  dd 0
last_cnt    dw 0
delay_target dd 0
delay_elapsed dd 0
delay_last  dw 0
wheel32     times 256 dd 0
boot_test_done db 0

; ---------------------------------------------------------------------
;  Includes
; ---------------------------------------------------------------------
%include "video.inc"
%include "core.inc"
%include "intr.inc"
%include "gui.inc"
%include "apps.inc"

; ---------------------------------------------------------------------
;  Temporary bring-up screen to verify VBE + fonts + icons + cursor
; ---------------------------------------------------------------------
test_screen:
    ; fill bg with dark
    push dword 0x00101828
    push dword SCREEN_H
    push dword SCREEN_W
    push dword 0
    push dword 0
    push dword SCREEN_H
    push dword SCREEN_W
    push dword [lfb_base]
    call fill_rect
    add esp, 32

    ; big title
    push dword s_test_title
    push dword 0x00FFE066
    push dword 30
    push dword 40
    push dword SCREEN_H
    push dword SCREEN_W
    push dword [lfb_base]
    push dword font_big
    call draw_text
    add esp, 32

    push dword s_test_ui
    push dword 0x00E5E7EB
    push dword 92
    push dword 40
    push dword SCREEN_H
    push dword SCREEN_W
    push dword [lfb_base]
    push dword font_ui
    call draw_text
    add esp, 32

    push dword s_test_bold
    push dword 0x007DD3FC
    push dword 128
    push dword 40
    push dword SCREEN_H
    push dword SCREEN_W
    push dword [lfb_base]
    push dword font_bold
    call draw_text
    add esp, 32

    push dword s_test_mono
    push dword 0x00A7F3D0
    push dword 160
    push dword 40
    push dword SCREEN_H
    push dword SCREEN_W
    push dword [lfb_base]
    push dword font_mono
    call draw_text
    add esp, 32

    ; icons 32 across  (push order: sh, sw, y, x, dh, dw, dst, src)
    mov ebx, 0
.icon32:
    mov eax, ebx
    shl eax, 12                 ; *4096 = 32*32*4
    add eax, icons32
    mov ecx, 50
    imul ecx, ebx
    add ecx, 40                 ; x = 40 + 50*ebx
    push dword 32               ; sh
    push dword 32               ; sw
    push dword 220              ; y
    push dword ecx              ; x
    push dword SCREEN_H         ; dh
    push dword SCREEN_W         ; dw
    push dword [lfb_base]       ; dst
    push dword eax              ; src
    call sprite_blit
    add esp, 32
    inc ebx
    cmp ebx, 9
    jb .icon32

    ; icons 48 row  (push order: sh, sw, y, x, dh, dw, dst, src)
    mov ebx, 0
.icon48:
    mov eax, ebx
    imul eax, 48*48*4
    add eax, icons48
    mov ecx, 64
    imul ecx, ebx
    add ecx, 40                 ; x = 40 + 64*ebx
    push dword 48               ; sh
    push dword 48               ; sw
    push dword 300              ; y
    push dword ecx              ; x
    push dword SCREEN_H         ; dh
    push dword SCREEN_W         ; dw
    push dword [lfb_base]       ; dst
    push dword eax              ; src
    call sprite_blit
    add esp, 32
    inc ebx
    cmp ebx, 9
    jb .icon48

    ; cursor at center
    push dword 36
    push dword 24
    push dword 400
    push dword 640
    push dword SCREEN_H
    push dword SCREEN_W
    push dword [lfb_base]
    push dword cursor_img
    call sprite_blit
    add esp, 32
    ret

s_test_title db "DemoOS 2.1", 0
s_test_ui    db "UI font: The quick brown fox jumps over the lazy dog! 0123456789", 0
s_test_bold  db "Bold font: Welcome to the Retro Art & Sound Operating System!", 0
s_test_mono  db "Mono: demoos> help  |  VBE 1280x800x32 linear framebuffer", 0
