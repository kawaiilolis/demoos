; =====================================================================
;  DemoOS 2.2 - Retro Art & Sound OS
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

; ---------------------------------------------------------------------
;  Includes
; ---------------------------------------------------------------------
%include "video.inc"
%include "core.inc"
%include "intr.inc"
%include "gui.inc"
%include "apps.inc"
