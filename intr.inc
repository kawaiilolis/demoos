; =====================================================================
;  DemoOS 2.2 - Interrupt-driven PS/2 input
;  IDT + 8259 PIC + IRQ1 (keyboard) / IRQ12 (mouse) handlers.
;  Removes the mouse/keyboard ambiguity and the 1-byte-buffer drops of
;  polling: each PS/2 byte arrives as its own interrupt on the right line.
; =====================================================================

; ---- IDT storage (256 entries x 8 bytes) ----
align 16
idt_table:    times 256*8 db 0
idtp:         dw 256*8 - 1
              dd idt_table

; ---------------------------------------------------------------------
;  set_gate: EAX = handler offset, EDI = entry address. Preserves EAX.
; ---------------------------------------------------------------------
set_gate:
    push ecx
    push edx
    mov ecx, eax
    mov [edi], ax            ; offset[15:0]
    shr ecx, 16
    mov [edi+6], cx          ; offset[31:16]
    mov word [edi+2], 0x08   ; selector = flat code
    mov word [edi+4], 0x8E00 ; present, DPL0, 32-bit interrupt gate
    pop edx
    pop ecx
    ret

; ---------------------------------------------------------------------
;  init_idt: point every vector at dummy, then wire IRQ1/IRQ12.
; ---------------------------------------------------------------------
init_idt:
    mov edi, idt_table
    mov eax, dummy_handler
    mov ecx, 256
.idt_fill:
    call set_gate
    add edi, 8
    dec ecx
    jnz .idt_fill
    ; timer: vector 0x20
    mov edi, idt_table
    add edi, 0x20*8
    mov eax, irq0_handler
    call set_gate
    ; keyboard: vector 0x21
    mov edi, idt_table
    add edi, 0x21*8
    mov eax, kbd_handler
    call set_gate
    ; mouse: vector 0x2C  (slave IRQ4)
    mov edi, idt_table
    add edi, 0x2C*8
    mov eax, mouse_handler
    call set_gate
    lidt [idtp]
    ret

; ---------------------------------------------------------------------
;  init_pic: program both 8259s. Master base 0x20, slave base 0x28.
;  Enable IRQ1 (kbd) + IRQ2 (cascade); mask the rest incl. IRQ0 (PIT).
;  Slave: enable IRQ4 (=IRQ12 mouse); mask the rest.
; ---------------------------------------------------------------------
init_pic:
    mov al, 0x11
    out 0x20, al
    jmp $+2
    mov al, 0x20
    out 0x21, al
    jmp $+2
    mov al, 0x04
    out 0x21, al
    jmp $+2
    mov al, 0x01
    out 0x21, al
    jmp $+2
    mov al, 0xF8             ; mask: enable IRQ0 (timer) + IRQ1 + IRQ2 only
    out 0x21, al

    mov al, 0x11
    out 0xA0, al
    jmp $+2
    mov al, 0x28
    out 0xA1, al
    jmp $+2
    mov al, 0x02
    out 0xA1, al
    jmp $+2
    mov al, 0x01
    out 0xA1, al
    jmp $+2
    mov al, 0xEF             ; mask: enable IRQ4 (mouse) only
    out 0xA1, al
    ret

; ---------------------------------------------------------------------
;  init_interrupts: IDT + PIC + sti
; ---------------------------------------------------------------------
init_interrupts:
    call init_idt
    call init_pic
    sti
    ret

; ---------------------------------------------------------------------
;  dummy_handler: unexpected interrupt - EOI master and return.
; ---------------------------------------------------------------------
dummy_handler:
    push eax
    mov al, 0x20
    out 0x20, al
    pop eax
    iret

; ---------------------------------------------------------------------
;  irq0_handler (IRQ0 / vector 0x20): 60 Hz timer tick.
; ---------------------------------------------------------------------
irq0_handler:
    push eax
    inc dword [ticks]
    mov al, 0x20
    out 0x20, al
    pop eax
    iret

; ---------------------------------------------------------------------
;  kbd_handler (IRQ1 / vector 0x21)
;  Reads scancode from 0x60, updates modifiers, queues printable keys.
; ---------------------------------------------------------------------
kbd_handler:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    in al, 0x60
    inc dword [dbg_kbd]
    mov [dbg_lastsc], al
    movzx eax, al
    ; --- E0 prefix (extended keys: arrows, Windows, ...) ---
    cmp al, 0xE0
    jne .ke_notE0
    mov byte [kbd_e0], 1
    jmp .keoi
.ke_notE0:
    cmp byte [kbd_e0], 0
    je .ks_mod                ; ordinary byte -> normal modifier/enqueue path
    mov byte [kbd_e0], 0      ; consume the prefix
    test eax, 0x80
    jnz .ke_e0brk             ; extended break code
    cmp al, 0x5B              ; left Windows  (make E0 5B)
    je .ke_win
    cmp al, 0x5C              ; right Windows (make E0 5C)
    je .ke_win
    cmp al, 0x1D              ; right Ctrl make (E0 1D)
    jne .ke_e0chk
    mov byte [kbd_lctrl], 1
    jmp .keoi
.ke_e0chk:
    cmp al, 0x53              ; E0 53 = Del make (QEMU sends Delete extended):
    jne .ke_psc               ; Ctrl+Alt+Del must work through this path too
    cmp byte [kbd_lctrl], 0
    je .ks_enq
    cmp byte [kbd_lalt], 0
    je .ks_enq
    mov byte [sec_hotkey], 1
    jmp .keoi
.ke_psc:
    cmp al, 0x2A              ; PrintScreen prefix (E0 2A E0 37): fake LShift,
    je .keoi                  ; not a real key - ignore (no stuck shift)
    cmp al, 0x37
    je .keoi
    jmp .ks_enq               ; other extended key (arrows etc.) -> enqueue
.ke_e0brk:
    cmp al, 0x9D              ; right Ctrl break (E0 9D)
    jne .keoi                 ; other extended breaks -> ignore (also E0 AA
    mov byte [kbd_lctrl], 0   ; fake-Shift release of PrintScreen: no stuck)
    jmp .keoi
.ke_win:
    mov byte [win_key_pressed], 1
    jmp .keoi
    ; --- modifiers (set-1 scancodes) ---
.ks_mod:
    cmp eax, 0x2A             ; LShift make
    jne .ks1
    mov byte [kbd_lshift], 1
    jmp .keoi
.ks1:
    cmp eax, 0xAA             ; LShift break
    jne .ks2
    mov byte [kbd_lshift], 0
    jmp .keoi
.ks2:
    cmp eax, 0x36             ; RShift make
    jne .ks3
    mov byte [kbd_rshift], 1
    jmp .keoi
.ks3:
    cmp eax, 0xB6             ; RShift break
    jne .ks4
    mov byte [kbd_rshift], 0
    jmp .keoi
.ks4:
    cmp eax, 0x1D             ; LCtrl make
    jne .ks5
    mov byte [kbd_lctrl], 1
    jmp .keoi
.ks5:
    cmp eax, 0x9D             ; LCtrl break
    jne .ks5a
    mov byte [kbd_lctrl], 0
    jmp .keoi
.ks5a:
    cmp eax, 0x38             ; LAlt make
    jne .ks5b
    mov byte [kbd_lalt], 1
    jmp .keoi
.ks5b:
    cmp eax, 0xB8             ; LAlt break
    jne .ks6
    mov byte [kbd_lalt], 0
    jmp .keoi
.ks6:
    cmp eax, 0x3A             ; Caps Lock make (toggle)
    jne .ks7
    xor byte [kbd_caps], 1
    jmp .keoi
.ks7:
    test eax, 0x80            ; ignore key release codes
    jnz .keoi
    ; --- security hotkeys: Ctrl+Alt+Del / Ctrl+Shift+Esc ---
    cmp al, 0x53              ; Del
    jne .ks_esc_hk
    cmp byte [kbd_lctrl], 0
    je .ks_enq
    cmp byte [kbd_lalt], 0
    je .ks_enq
    mov byte [sec_hotkey], 1  ; consumed by the main loop, not enqueued
    jmp .keoi
.ks_esc_hk:
    cmp al, 0x01              ; Esc
    jne .ks_enq
    cmp byte [kbd_lctrl], 0
    je .ks_enq
    cmp byte [kbd_lshift], 0
    je .ks_enq
    mov byte [sec_hotkey], 1
    jmp .keoi
.ks_enq:
    ; --- printable/special make code: enqueue with modifier snapshot ---
    mov ebx, eax
    mov ecx, [kbd_q_head]
    lea edx, [ecx + 1]
    and edx, KBD_Q_SIZE - 1
    cmp edx, [kbd_q_tail]
    je .keoi                  ; queue full: drop
    movzx esi, byte [kbd_lshift]
    movzx edx, byte [kbd_rshift]
    or esi, edx
    shl esi, 8
    or ebx, esi
    movzx esi, byte [kbd_caps]
    shl esi, 9
    or ebx, esi
    movzx esi, byte [kbd_lctrl]
    shl esi, 10
    or ebx, esi
    mov [kbd_q + ecx*2], bx
    inc ecx
    and ecx, KBD_Q_SIZE - 1
    mov [kbd_q_head], ecx
.keoi:
    mov al, 0x20
    out 0x20, al
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    iret

; ---------------------------------------------------------------------
;  mouse_handler (IRQ12 / vector 0x2C)
;  Each interrupt = one PS/2 byte. Assemble 3-byte packets, then move.
;  No packet-start heuristic needed: this line is *only* the mouse.
; ---------------------------------------------------------------------
mouse_handler:
    push eax
    push ebx
    push ecx
    push edx
    in al, 0x60
    inc dword [dbg_bytes]
    cmp byte [vmm_active], 0     ; absolute vmmouse mode: PS/2 bytes are
    jne .mh_eoi                  ; just wake-up notifications, ignore them
    cmp byte [mouse_mstate], 0
    jne .mh_mid
    mov [mouse_pkt], al          ; byte 1 = flags
    mov byte [mouse_mstate], 1
    jmp .mh_eoi
.mh_mid:
    cmp byte [mouse_mstate], 1
    jne .mh_b3
    mov [mouse_pkt+1], al        ; byte 2 = dx
    inc byte [mouse_mstate]
    jmp .mh_eoi
.mh_b3:
    mov [mouse_pkt+2], al        ; byte 3 = dy
    mov byte [mouse_mstate], 0
    inc dword [dbg_pkt]
    ; --- process packet ---
    movzx eax, byte [mouse_pkt]      ; flags
    movsx ebx, byte [mouse_pkt+1]    ; dx (two's complement)
    movsx ecx, byte [mouse_pkt+2]    ; dy (two's complement)
    add [mouse_x], ebx
    sub [mouse_y], ecx               ; screen Y grows downward
    ; clamp X
    cmp dword [mouse_x], 0
    jge .mx1
    mov dword [mouse_x], 0
.mx1:
    cmp dword [mouse_x], SCREEN_W-1
    jle .mx2
    mov dword [mouse_x], SCREEN_W-1
.mx2:
    ; clamp Y
    cmp dword [mouse_y], 0
    jge .my1
    mov dword [mouse_y], 0
.my1:
    cmp dword [mouse_y], SCREEN_H-1
    jle .my2
    mov dword [mouse_y], SCREEN_H-1
.my2:
    ; left button edge
    mov dl, [mouse_lbtn]
    test eax, 0x01
    jz .mb_up
    mov byte [mouse_lbtn], 1
    test dl, dl
    jnz .mb_l
    mov byte [mouse_lpress], 1
    jmp .mb_l
.mb_up:
    mov byte [mouse_lbtn], 0
.mb_l:
    ; right button edge
    mov dl, [mouse_rbtn]
    test eax, 0x02
    jz .mb_rup
    mov byte [mouse_rbtn], 1
    test dl, dl
    jnz .mb_r
    mov byte [mouse_rpress], 1
    jmp .mb_r
.mb_rup:
    mov byte [mouse_rbtn], 0
.mb_r:
.mh_eoi:
    mov al, 0x20
    out 0xA0, al            ; slave EOI
    out 0x20, al            ; master EOI
    pop edx
    pop ecx
    pop ebx
    pop eax
    iret
