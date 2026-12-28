; ---------------------------------------------------------------------
;  Core hardware: VBE video, palette wheel, PIT timebase, PC speaker
; ---------------------------------------------------------------------

; ---- Bochs VBE helpers ----
vbe_write:                  ; EAX? use AX=index, BX=value
    mov dx, 0x01CE
    out dx, ax
    mov dx, 0x01CF
    mov ax, bx
    out dx, ax
    ret

vbe_read:                   ; AX=index -> AX=value
    mov dx, 0x01CE
    out dx, ax
    mov dx, 0x01CF
    in ax, dx
    ret

init_video:
    ; disable VBE
    mov ax, 4
    xor bx, bx
    call vbe_write
    ; xres = 1280
    mov ax, 1
    mov bx, SCREEN_W
    call vbe_write
    ; yres = 800
    mov ax, 2
    mov bx, SCREEN_H
    call vbe_write
    ; bpp = 32
    mov ax, 3
    mov bx, 32
    call vbe_write
    ; virtual width/height
    mov ax, 6
    mov bx, SCREEN_W
    call vbe_write
    mov ax, 7
    mov bx, SCREEN_H
    call vbe_write
    ; offsets 0
    mov ax, 8
    xor bx, bx
    call vbe_write
    mov ax, 9
    xor bx, bx
    call vbe_write
    ; enable | LFB
    mov ax, 4
    mov bx, 0x41
    call vbe_write

    ; store read-back info (debug)
    mov ax, 1
    call vbe_read
    movzx eax, ax
    mov [vbe_xres], eax
    mov ax, 2
    call vbe_read
    movzx eax, ax
    mov [vbe_yres], eax
    mov ax, 3
    call vbe_read
    movzx eax, ax
    mov [vbe_bpp], eax
    mov ax, 4
    call vbe_read
    movzx eax, ax
    mov [vbe_enable], eax

    ; find PCI VGA BAR0 (vendor 1234:1111)
    mov dword [lfb_base], 0xFD000000
    xor ebx, ebx            ; dev
.pci_dev:
    mov eax, ebx
    shl eax, 11
    or eax, 0x80000000
    mov dx, 0x0CF8
    out dx, eax
    mov dx, 0x0CFC
    in eax, dx
    cmp ax, 0x1234
    jne .pci_next
    shr eax, 16
    cmp ax, 0x1111
    jne .pci_next
    ; BAR0
    mov eax, ebx
    shl eax, 11
    or eax, 0x80000010
    mov dx, 0x0CF8
    out dx, eax
    mov dx, 0x0CFC
    in eax, dx
    and eax, 0xFFFFFFF0
    test eax, eax
    jz .pci_next
    mov [lfb_base], eax
    ; enable memory decode in PCI command register
    mov eax, ebx
    shl eax, 11
    or eax, 0x80000004
    mov dx, 0x0CF8
    out dx, eax
    mov dx, 0x0CFC
    in eax, dx
    or ax, 0x0002
    out dx, eax
    jmp .pci_done
.pci_next:
    inc ebx
    cmp ebx, 32
    jb .pci_dev
.pci_done:
    ret

; ---- 256-colour rainbow wheel as 0x00RRGGBB dwords ----
init_wheel32:
    xor ecx, ecx
.wheel:
    ; R
    mov eax, ecx
    and eax, 255
    movzx eax, byte [sine_u8+eax]
    sub eax, 128
    sar eax, 2
    add eax, 32
    shl eax, 2              ; 128..252
    shl eax, 16
    mov ebx, eax
    ; G
    lea edx, [ecx+85]
    and edx, 255
    movzx eax, byte [sine_u8+edx]
    sub eax, 128
    sar eax, 2
    add eax, 32
    shl eax, 2
    shl eax, 8
    or ebx, eax
    ; B
    lea edx, [ecx+170]
    and edx, 255
    movzx eax, byte [sine_u8+edx]
    sub eax, 128
    sar eax, 2
    add eax, 32
    shl eax, 2
    or ebx, eax
    mov [wheel32+ecx*4], ebx
    inc ecx
    cmp ecx, 256
    jb .wheel
    ret

; ---------------------------------------------------------------------
;  PIT channel 0: 60 Hz rate generator driving IRQ0. The IRQ0 handler
;  increments [ticks]; the GUI main loop sleeps in HLT and renders on
;  each new tick. (No PIO busy-wait: the CPU idles between events.)
; ---------------------------------------------------------------------
ticks       dd 0

init_timebase:
    mov al, 0x34            ; ch0, lobyte/hibyte, mode 2 (rate gen), binary
    out 0x43, al
    mov al, 0xAE            ; divisor 19886 = 0x4DAE -> 59.996 Hz
    out 0x40, al
    mov al, 0x4D
    out 0x40, al
    ret

; delay_ms(ms): hlt-based wait using the 60 Hz tick counter
delay_ms:
    push ebp
    mov ebp, esp
    push ebx
    push ecx
    push edx
    mov eax, [ebp+8]
    imul eax, eax, TICKS_HZ
    add eax, 999
    mov ecx, 1000
    xor edx, edx
    div ecx                 ; eax = ticks to wait (rounded up)
    add eax, [ticks]
    mov ebx, eax
.loop:
    cmp dword [ticks], ebx
    jae .done
    hlt
    jmp .loop
.done:
    pop edx
    pop ecx
    pop ebx
    pop ebp
    ret

; ---------------------------------------------------------------------
;  PC speaker chiptune engine (PIT channel 2)
; ---------------------------------------------------------------------
init_speaker:
    call stop_speaker
    ret

set_pit:                    ; EAX = divisor
    push eax
    mov al, 0xB6
    out 0x43, al
    pop eax
    out 0x42, al
    mov al, ah
    out 0x42, al
    in al, 0x61
    or al, 0x03
    out 0x61, al
    ret

stop_speaker:
    in al, 0x61
    and al, 0xFC
    out 0x61, al
    ret

; ---------------------------------------------------------------------
;  PS/2 input (polled, IF=0) + RTC clock
; ---------------------------------------------------------------------

; --- input state (used by gui) ---
mouse_x     dd 640
mouse_y     dd 400
mouse_lbtn  db 0
mouse_rbtn  db 0
mouse_lpress db 0         ; edge: 1 for one poll while left goes down
mouse_rpress db 0
mouse_mstate db 0         ; mouse packet collection: 0,1,2
mouse_pkt   db 0,0,0
kbd_scancode db 0         ; raw last scancode (keyboard later)
kbd_new     db 0
kbd_lshift  db 0
kbd_rshift  db 0
kbd_lctrl   db 0
kbd_lalt    db 0
kbd_caps    db 0
kbd_e0          db 0          ; E0 prefix seen: next byte is an extended make/break
win_key_pressed db 0          ; one-shot flag: Windows key pressed (consumed by main loop)
; keyboard ring queue filled by IRQ1. Each word:
;   bits 0..7 scancode | bit8 shift | bit9 caps | bit10 ctrl
KBD_Q_SIZE  equ 64
kbd_q       times KBD_Q_SIZE dw 0
kbd_q_head  dd 0
kbd_q_tail  dd 0
ps2_conf    db 0
dbg_bytes   dd 0          ; debug: total PS/2 bytes read
dbg_pkt     dd 0          ; debug: complete mouse packets
dbg_init    db 0          ; debug: 0xFF after init_mouse done
dbg_b0      db 0          ; debug: byte seen at state 0
dbg_h0      db 0          ; debug: last byte read
dbg_h1      db 0          ; debug: 2nd-last
dbg_h2      db 0          ; debug: 3rd-last
dbg_kbd     dd 0          ; debug: keyboard IRQ count
dbg_lastsc  db 0          ; debug: last keyboard scancode
; ---- VMware/QEMU vmmouse (absolute pointer, needs NO host grab) ----
vmm_active  db 0          ; 1 = vmmouse absolute mode active
vmm_seen    dd 0          ; packets processed (debug)

; vmport I/O helper: ECX = command, EBX = argument.
; Returns device outputs in EAX, EBX, ECX, EDX (clobbers EDX, DX).
vmport_in:
    mov eax, 0x564D5868
    mov dx, 0x5658
    in eax, dx
    ret

; vmm_init: probe the QEMU/VMware backdoor and switch the mouse to the
; absolute vmmouse device.  If unavailable, PS/2 IRQ12 stays in charge.
vmm_init:
    push eax
    push ebx
    push ecx
    push edx
    mov byte [vmm_active], 0
    mov dword [vmm_seen], 0
    ; GETVERSION: EBX returns the magic on success
    xor ebx, ebx
    mov ecx, 10
    call vmport_in
    cmp ebx, 0x564D5868
    jne .vi_fail
    ; VMMOUSE READ_ID (also sets status = 0)
    mov ecx, 41
    mov ebx, 0x45414552
    call vmport_in
    ; pop the queued id dword
    mov ecx, 39
    mov ebx, 1
    call vmport_in
    ; REQUEST_ABSOLUTE
    mov ecx, 41
    mov ebx, 0x53424152
    call vmport_in
    ; STATUS: EAX = (status << 16) | nb_queue ; status must be 0
    mov ecx, 40
    xor ebx, ebx
    call vmport_in
    test eax, 0xFFFF0000
    jnz .vi_fail
    mov byte [vmm_active], 1
    mov byte [mouse_mstate], 0
.vi_fail:
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; vmm_poll: drain all queued vmmouse packets, update mouse_x/mouse_y and
; button state/edges (same semantics as the PS/2 mouse handler).
; Packet: dword0 = flags (0x20 left, 0x10 right, 0x08 middle, 0x10000 rel)
;         dword1 = x (0..65535), dword2 = y (0..65535), dword3 = wheel.
vmm_poll:
    cmp byte [vmm_active], 0
    je .vp_ret
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov esi, 96                    ; safety cap of packets per poll
.vp_loop:
    mov ecx, 40                    ; VMMOUSE_STATUS
    xor ebx, ebx
    call vmport_in
    movzx edx, ax
    cmp edx, 4                     ; full 4-dword packet available?
    jb .vp_done
    mov ecx, 39                    ; VMMOUSE_DATA, 4 dwords
    mov ebx, 4
    call vmport_in
    inc dword [vmm_seen]
    test eax, 0x10000              ; relative packet (should not happen)
    jnz .vp_next
    ; --- x = raw_x * 1280 >> 16 ---
    mov edi, ebx
    imul edi, edi, SCREEN_W
    shr edi, 16
    cmp edi, SCREEN_W - 1
    jbe .vp_xok
    mov edi, SCREEN_W - 1
.vp_xok:
    mov [mouse_x], edi
    ; --- y = raw_y * 800 >> 16 ---
    mov edi, ecx
    imul edi, edi, SCREEN_H
    shr edi, 16
    cmp edi, SCREEN_H - 1
    jbe .vp_yok
    mov edi, SCREEN_H - 1
.vp_yok:
    mov [mouse_y], edi
    ; --- left button (0x20) with press edge ---
    mov dl, [mouse_lbtn]
    test eax, 0x20
    jz .vp_lup
    mov byte [mouse_lbtn], 1
    test dl, dl
    jnz .vp_l
    mov byte [mouse_lpress], 1
    jmp .vp_l
.vp_lup:
    mov byte [mouse_lbtn], 0
.vp_l:
    ; --- right button (0x10) with press edge ---
    mov dl, [mouse_rbtn]
    test eax, 0x10
    jz .vp_rup
    mov byte [mouse_rbtn], 1
    test dl, dl
    jnz .vp_r
    mov byte [mouse_rpress], 1
    jmp .vp_r
.vp_rup:
    mov byte [mouse_rbtn], 0
.vp_r:
.vp_next:
    dec esi
    jnz .vp_loop
.vp_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
.vp_ret:
    ret
rtc_h db 0
rtc_m db 0
rtc_s db 0
rtc_dom  db 0              ; day of month 1..31
rtc_mon  db 0              ; month 1..12
rtc_dow  db 0              ; weekday 1..7 (1 = Sunday)
rtc_year dw 0              ; full year, e.g. 2026

; wait until output buffer full (bit0 of 0x64), timeout-safe
ps2_wait_out:
    push ecx
    mov ecx, 200000
.w: in al, 0x64
    test al, 0x01
    jnz .got
    loop .w
.got:
    pop ecx
    ret

; wait until input buffer empty (bit1 of 0x64 clear), timeout-safe
ps2_wait_in:
    push ecx
    mov ecx, 200000
.w: in al, 0x64
    test al, 0x02
    jz .got
    loop .w
.got:
    pop ecx
    ret

init_mouse:
    ; enable aux port
    call ps2_wait_in
    mov al, 0xA8
    out 0x64, al
    ; read controller command byte
    call ps2_wait_in
    mov al, 0x20
    out 0x64, al
    call ps2_wait_out
    in al, 0x60
    and al, 0xDF              ; clear bit5 -> enable aux clock
    or al, 0x03               ; set bit0 (IRQ1 kbd) + bit1 (IRQ12 mouse)
    mov [ps2_conf], al
    ; write config byte back (command 0x60)
    call ps2_wait_in
    mov al, 0x60
    out 0x64, al
    call ps2_wait_in
    mov al, [ps2_conf]
    out 0x60, al
    call ps2_wait_out
    in al, 0x60               ; ACK
    ; enable mouse reporting: 0xD4 (next byte to mouse) then 0xF4
    call ps2_wait_in
    mov al, 0xD4
    out 0x64, al
    call ps2_wait_in
    mov al, 0xF4
    out 0x60, al
    call ps2_wait_out
    in al, 0x60               ; ACK
    ; reset cursor state
    mov dword [mouse_x], 640
    mov dword [mouse_y], 400
    mov byte [mouse_mstate], 0
    mov byte [dbg_init], 0xFF
    ret

; process all pending PS/2 bytes. Mouse packets update mouse_x/y/buttons.
; Non-mouse bytes are recorded as keyboard scancode (kbd_scancode/kbd_new).
poll_input:
    push eax
    push ebx
    push ecx
    push edx
.pi_loop:
    in al, 0x64
    test al, 0x01             ; output buffer full?
    jz .pi_done
    in al, 0x60               ; read byte
    inc dword [dbg_bytes]
    ; history shift: h0=new, h1=old h0, h2=old h1
    mov dl, [dbg_h1]
    mov [dbg_h2], dl
    mov dl, [dbg_h0]
    mov [dbg_h1], dl
    mov [dbg_h0], al
    cmp byte [mouse_mstate], 0
    jne .pi_mid
    ; expect a packet-start byte: bits 3,6,7 set
    mov [dbg_b0], al
    mov ah, al
    and ah, 0xC8
    cmp ah, 0xC8
    jne .pi_kbd
    mov [mouse_pkt], al
    mov byte [mouse_mstate], 1
    jmp .pi_loop
.pi_mid:
    cmp byte [mouse_mstate], 1
    jne .pi_b3
    mov [mouse_pkt+1], al
    inc byte [mouse_mstate]
    jmp .pi_loop
.pi_b3:
    mov [mouse_pkt+2], al
    mov byte [mouse_mstate], 0
    inc dword [dbg_pkt]
    ; --- process complete packet ---
    movzx eax, byte [mouse_pkt]     ; flags
    movsx ebx, byte [mouse_pkt+1]   ; dx (signed)
    movsx ecx, byte [mouse_pkt+2]   ; dy (signed)
    add [mouse_x], ebx
    sub [mouse_y], ecx              ; screen y is inverted
    ; clamp x
    cmp dword [mouse_x], 0
    jge .cx1
    mov dword [mouse_x], 0
.cx1:
    cmp dword [mouse_x], SCREEN_W-1
    jle .cx2
    mov dword [mouse_x], SCREEN_W-1
.cx2:
    cmp dword [mouse_y], 0
    jge .cy1
    mov dword [mouse_y], 0
.cy1:
    cmp dword [mouse_y], SCREEN_H-1
    jle .cy2
    mov dword [mouse_y], SCREEN_H-1
.cy2:
    ; left button
    mov dl, [mouse_lbtn]
    test eax, 0x01
    jz .l_up
    mov byte [mouse_lbtn], 1
    test dl, dl
    jnz .l_next
    mov byte [mouse_lpress], 1
    jmp .l_next
.l_up:
    mov byte [mouse_lbtn], 0
.l_next:
    ; right button
    mov dl, [mouse_rbtn]
    test eax, 0x02
    jz .r_up
    mov byte [mouse_rbtn], 1
    test dl, dl
    jnz .r_next
    mov byte [mouse_rpress], 1
    jmp .r_next
.r_up:
    mov byte [mouse_rbtn], 0
.r_next:
    jmp .pi_loop
.pi_kbd:
    ; keyboard scancode (set-1). Record it.
    mov [kbd_scancode], al
    mov byte [kbd_new], 1
    jmp .pi_loop
.pi_done:
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; clear one-shot button edges (call once per frame after handling)
input_clear_edges:
    mov byte [mouse_lpress], 0
    mov byte [mouse_rpress], 0
    mov byte [kbd_new], 0
    ret

; ---------------------------------------------------------------------
; kbd_next_key: pop one queued scancode and translate it to ASCII/special.
;   Returns EAX = key code, or -1 when the queue is empty.
;   Special codes: 8 BS, 9 TAB, 10 ENTER, 27 ESC, 128..131 arrows.
;   Clobbers EAX, ECX, EDX only.
; ---------------------------------------------------------------------
kbd_next_key:
    mov eax, [kbd_q_tail]
    cmp eax, [kbd_q_head]
    je .knk_empty
    movzx ecx, word [kbd_q + eax*2]
    inc eax
    and eax, KBD_Q_SIZE - 1
    mov [kbd_q_tail], eax
    mov eax, ecx
    and eax, 0x7F                ; scancode 0..127
    cmp eax, 128
    jae .knk_empty
    test ecx, 0x100              ; shift held?
    jnz .knk_shift
    movzx edx, byte [keymap_norm + eax]
    test ecx, 0x200              ; caps lock?
    jz .knk_ret_edx
    cmp dl, 'a'
    jb .knk_ret_edx
    cmp dl, 'z'
    ja .knk_ret_edx
    sub dl, 32
.knk_ret_edx:
    mov eax, edx
    ret
.knk_shift:
    movzx eax, byte [keymap_shift + eax]
    test ecx, 0x200              ; caps + shift cancels for letters
    jz .knk_ret
    cmp al, 'A'
    jb .knk_ret
    cmp al, 'Z'
    ja .knk_ret
    add al, 32
.knk_ret:
    movzx eax, al
    ret
.knk_empty:
    mov eax, -1
    ret

; --- RTC clock ---
; read CMOS register AL (index) with NMI disabled during access
cmos_read:                    ; AL=index -> AL=value
    push edx
    or al, 0x80               ; disable NMI during access
    mov dx, 0x70
    out dx, al
    mov dx, 0x71
    in al, dx
    pop edx
    ret

bcd2:                         ; AL=BCD byte -> AL=binary
    push ecx
    mov ecx, eax
    and ecx, 0x0F
    shr eax, 4
    and eax, 0x0F
    imul eax, eax, 10
    add eax, ecx
    pop ecx
    ret

read_rtc:
    push ebx
    ; QEMU's MC146818 emulation reports DM=1 (binary) in register B but
    ; still returns BCD values in ALL time/date registers, so always
    ; decode them as BCD (verified: host 18:55 -> regs 0x11/0x55/0x54).
    ; wait until the RTC is not mid-update (register A bit 7 = UIP)
    mov ecx, 200000
.uip_wait:
    mov al, 0x0A
    call cmos_read
    test al, 0x80
    jz .uip_ok
    dec ecx
    jnz .uip_wait
.uip_ok:
    ; hours (register 0x04)
    mov al, 0x04
    call cmos_read
    and al, 0x7F              ; strip PM bit just in case
    call bcd2
    mov [rtc_h], al
    ; minutes (0x02)
    mov al, 0x02
    call cmos_read
    call bcd2
    mov [rtc_m], al
    ; seconds (0x00)
    mov al, 0x00
    call cmos_read
    call bcd2
    mov [rtc_s], al
    ; Date registers (0x07 day, 0x08 month, 0x09 year) are BCD too.
    ; day of month (register 0x07)
    mov al, 0x07
    call cmos_read
    call bcd2
    mov [rtc_dom], al
    ; month (register 0x08)
    mov al, 0x08
    call cmos_read
    call bcd2
    mov [rtc_mon], al
    ; weekday (register 0x06): 1..7 (identical in BCD/binary)
    mov al, 0x06
    call cmos_read
    and al, 0x07
    mov [rtc_dow], al
    ; year (register 0x09): 00..99 -> 2000..2099
    mov al, 0x09
    call cmos_read
    call bcd2
    movzx eax, al
    add eax, 2000
    mov [rtc_year], ax
    pop ebx
    ret
