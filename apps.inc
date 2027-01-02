; =====================================================================
;  DemoOS 2.2 apps: content rendered into each window's offscreen buffer.
;  render_window(buf, bw, bh, app_id)  -- cdecl 4 args
;  Each app_X(buf, bw, bh)             -- cdecl 3 args
; =====================================================================

render_window:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    movzx eax, byte [ebp+20]      ; app_id
    cmp eax, APP_ABOUT
    je .rw_about
    cmp eax, APP_DEMOS
    je .rw_demos
    cmp eax, APP_MUSIC
    je .rw_music
    cmp eax, APP_PAINT
    je .rw_paint
    cmp eax, APP_TERM
    je .rw_term
    cmp eax, APP_SETTINGS
    je .rw_settings
    cmp eax, APP_CALC
    je .rw_calc
    cmp eax, APP_CAL
    je .rw_cal
    cmp eax, APP_SNAKE
    je .rw_snake
    cmp eax, APP_TMGR
    je .rw_tmgr
    jmp .rw_placeholder
.rw_term:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_term
    add esp, 12
    jmp .rw_done
.rw_settings:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_settings
    add esp, 12
    jmp .rw_done
.rw_paint:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_paint
    add esp, 12
    jmp .rw_done
.rw_about:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_about
    add esp, 12
    jmp .rw_done
.rw_demos:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_demos
    add esp, 12
    jmp .rw_done
.rw_music:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_music
    add esp, 12
    jmp .rw_done
.rw_calc:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_calc
    add esp, 12
    jmp .rw_done
.rw_cal:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_cal
    add esp, 12
    jmp .rw_done
.rw_snake:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_snake
    add esp, 12
    jmp .rw_done
.rw_tmgr:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_tmgr
    add esp, 12
    jmp .rw_done
.rw_placeholder:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_placeholder
    add esp, 12
.rw_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; =====================================================================
;  Snake (APP_SNAKE) - ring-buffer snake on a 40x25 grid of 16px cells
;  filling the 640x400 content area.  Arrow keys steer (one buffered turn
;  per step, no instant reversal), food grows + scores, wall/self ends the
;  game, any key or click restarts.  Driven by update_anim_windows via
;  app_snake_anim, which only redraws on a step that changed the board.
; =====================================================================
SNAKE_CELL   equ 16
SNAKE_GW     equ 40              ; 640 / 16
SNAKE_GH     equ 25              ; 400 / 16
SNAKE_SPEED  equ 9               ; timer ticks per step (~10 moves/sec at 93 Hz)
MAXSNK       equ 256             ; ring size, power of two -> wraps at 256

snk_body    times MAXSNK dw 0    ; cell = cx | (cy << 8)
snk_head    db 0                 ; ring index of the head
snk_len     db 0
snk_dx      db 1                 ; committed direction (signed -1/0/1)
snk_dy      db 0
snk_nx      db 1                 ; buffered direction from the keyboard
snk_ny      db 0
snk_fx      db 0                 ; food cell
snk_fy      db 0
snk_score   dd 0
snk_over    db 0
snk_started db 0
snk_moved   db 0                 ; set by snk_step when the board changed
snk_tcnt    dd 0
snk_rng     dd 0x2545F491
snk_init    db 0
snk_sbuf    times 40 db 0        ; "Score: N"
snk_itmp    times 24 db 0        ; itoa digit scratch
snk_lbl     dd 0
snk_tx      dd 0
snk_ty      dd 0
snk_buf     dd 0
snk_bw      dd 0
snk_bh      dd 0
snk_iba     dd 0
snk_ibn     dd 0
snk_ct_str  dd 0
snk_ct_y    dd 0
snk_ct_col  dd 0
snk_ct_x    dd 0
snk_ct_y2   dd 0
s_snk_score:   db "Score: ", 0
s_snk_over:    db "Game Over", 0
s_snk_restart: db "Press any key to restart", 0
s_snk_intro:   db "Press an arrow key or click to start", 0

snk_reset:
    mov byte [snk_len], 3
    mov byte [snk_head], 2
    mov esi, snk_body
    mov word [esi + 2*2], 20 | (12 << 8)     ; head (20,12)
    mov word [esi + 1*2], 19 | (12 << 8)
    mov word [esi + 0*2], 18 | (12 << 8)
    mov byte [snk_dx], 1
    mov byte [snk_dy], 0
    mov byte [snk_nx], 1
    mov byte [snk_ny], 0
    mov dword [snk_score], 0
    mov byte [snk_over], 0
    mov byte [snk_started], 0
    mov byte [snk_moved], 0
    mov dword [snk_tcnt], 0
    call snk_newfood
    mov byte [snk_init], 1
    ret

; snk_newfood: pick a random cell that is not occupied by the snake
; (rejection sampling; the 40x25 grid always has a free cell since len <= 255)
snk_newfood:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
.nf_try:
    mov eax, [snk_rng]
    imul eax, eax, 1103515245
    add eax, 12345
    mov [snk_rng], eax
    shr eax, 16
    xor edx, edx
    mov ecx, SNAKE_GW
    div ecx
    mov [snk_fx], dl
    mov eax, [snk_rng]
    shr eax, 8
    xor edx, edx
    mov ecx, SNAKE_GH
    div ecx
    mov [snk_fy], dl
    ; candidate cell in EAX
    movzx eax, byte [snk_fx]
    movzx edx, byte [snk_fy]
    shl edx, 8
    or eax, edx
    ; scan the body ring (head backwards, len entries)
    mov esi, snk_body
    movzx ecx, byte [snk_head]
    movzx ebx, byte [snk_len]
.nf_chk:
    test ebx, ebx
    jz .nf_ok
    movzx edx, word [esi + ecx*2]
    cmp edx, eax
    je .nf_try
    dec ecx
    jns .nf_chkx
    mov ecx, 255
.nf_chkx:
    dec ebx
    jmp .nf_chk
.nf_ok:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; snk_step: advance one cell every SNAKE_SPEED ticks; sets snk_moved.
snk_step:
    mov byte [snk_moved], 0
    cmp byte [snk_over], 0
    jne .ss_ret
    cmp byte [snk_started], 0
    je .ss_ret
    inc dword [snk_tcnt]
    cmp dword [snk_tcnt], SNAKE_SPEED
    jb .ss_ret
    mov dword [snk_tcnt], 0
    movzx eax, byte [snk_nx]              ; commit buffered direction
    mov [snk_dx], al
    movzx eax, byte [snk_ny]
    mov [snk_dy], al
    mov esi, snk_body
    movzx eax, byte [snk_head]
    movzx edx, word [esi + eax*2]         ; head cell
    movzx ecx, dl                         ; cx
    movzx edx, dh                         ; cy
    movsx eax, byte [snk_dx]
    add ecx, eax
    movsx eax, byte [snk_dy]
    add edx, eax
    cmp ecx, SNAKE_GW                     ; wall (catches <0 too, unsigned)
    jae .ss_over
    cmp edx, SNAKE_GH
    jae .ss_over
    shl edx, 8
    or  edx, ecx                          ; edx = new cell
    ; classic rule: the current tail cell vacates this step, so moving into
    ; it is legal (the food never spawns on the body, so it is not food)
    movzx ecx, byte [snk_head]
    movzx ebx, byte [snk_len]
    mov eax, ecx
    sub eax, ebx
    inc eax
    and eax, 255
    movzx eax, word [esi + eax*2]         ; tail cell
    cmp eax, edx
    je .ss_move
    ; self collision against every segment
.ss_col:
    test ebx, ebx
    jz .ss_nocol
    movzx eax, word [esi + ecx*2]
    cmp eax, edx
    je .ss_over
    dec ecx
    jns .ss_colx
    mov ecx, 255
.ss_colx:
    dec ebx
    jnz .ss_col
.ss_nocol:
    movzx eax, byte [snk_fx]              ; food?
    movzx ebx, byte [snk_fy]
    shl ebx, 8
    or  eax, ebx
    cmp eax, edx
    je .ss_eat
.ss_move:
    inc byte [snk_head]                   ; byte wraps 255 -> 0
    movzx ecx, byte [snk_head]
    mov [esi + ecx*2], dx
    mov byte [snk_moved], 1
    jmp .ss_done
.ss_eat:
    inc dword [snk_score]
    push edx                      ; snk_newfood clobbers EAX/ECX/EDX - keep
    call snk_newfood              ; the new head cell in EDX
    pop edx
    movzx eax, byte [snk_len]
    cmp eax, MAXSNK - 1           ; len is a byte: cap at 255 (was: cap at
    jae .ss_move                  ; 256, which never triggers -> wrap to 0)
    inc byte [snk_len]
    jmp .ss_move
.ss_over:
    mov byte [snk_over], 1
    mov byte [snk_moved], 1
.ss_done:
.ss_ret:
    ret

; snk_itoa: decimal of [snk_ibn] -> NUL-terminated at [snk_iba]
snk_itoa:
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov edi, [snk_iba]
    mov eax, [snk_ibn]
    test eax, eax
    jnz .it_nz
    mov byte [edi], '0'
    inc edi
    mov byte [edi], 0
    jmp .it_done
.it_nz:
    lea esi, [snk_itmp + 20]
.it_loop:
    xor edx, edx
    mov ecx, 10
    div ecx
    add dl, '0'
    dec esi
    mov [esi], dl
    test eax, eax
    jnz .it_loop
.it_copy:
    mov al, [esi]
    inc esi
    mov [edi], al
    test al, al
    jz .it_done
    inc edi
    jmp .it_copy
.it_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret

; snk_fmt_score: build "Score: N" into snk_sbuf
snk_fmt_score:
    push eax
    push esi
    push edi
    mov esi, s_snk_score
    mov edi, snk_sbuf
.fs_cp:
    lodsb
    test al, al
    jz .fs_cpd
    stosb
    jmp .fs_cp
.fs_cpd:
    mov [snk_iba], edi
    mov eax, [snk_score]
    mov [snk_ibn], eax
    call snk_itoa
    pop edi
    pop esi
    pop eax
    ret

; snk_center_text: draw [snk_ct_str] centred horizontally at y=[snk_ct_y]
snk_center_text:
    push eax
    push ebx
    push ecx
    push edx
    push dword [snk_ct_str]
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, [snk_bw]
    sub ecx, eax
    sar ecx, 1
    mov [snk_ct_x], ecx
    mov eax, [snk_ct_y]
    mov [snk_ct_y2], eax
    draw_text_call font_ui, [snk_buf], [snk_bw], [snk_bh], [snk_ct_x], [snk_ct_y2], [snk_ct_col], [snk_ct_str]
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_snake(buf, bw, bh)
app_snake:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp byte [snk_init], 0
    jne .as_initd
    call snk_reset
.as_initd:
    mov eax, [ebp+8]
    mov [snk_buf], eax
    mov eax, [ebp+12]
    mov [snk_bw], eax
    mov eax, [ebp+16]
    mov [snk_bh], eax
    fill_rect_call [snk_buf], [snk_bw], [snk_bh], 0, 0, [snk_bw], [snk_bh], 0x0A0F1A
    ; food
    movzx eax, byte [snk_fx]
    imul eax, eax, SNAKE_CELL
    add eax, 2
    mov [snk_tx], eax
    movzx eax, byte [snk_fy]
    imul eax, eax, SNAKE_CELL
    add eax, 2
    mov [snk_ty], eax
    fill_rect_call [snk_buf], [snk_bw], [snk_bh], [snk_tx], [snk_ty], 12, 12, 0xFF5F6D
    ; snake: head then body
    mov esi, snk_body
    movzx ecx, byte [snk_head]
    movzx edx, word [esi + ecx*2]
    movzx ebx, dl
    movzx edi, dh
    imul ebx, ebx, SNAKE_CELL
    add ebx, 1
    imul edi, edi, SNAKE_CELL
    add edi, 1
    mov [snk_tx], ebx
    mov [snk_ty], edi
    fill_rect_call [snk_buf], [snk_bw], [snk_bh], [snk_tx], [snk_ty], 14, 14, 0x7CFC9A
    ; RELOAD the ring index: the head's fill_rect_call clobbered ECX (it only
    ; preserves EBX/ESI/EDI/EBP).  Without this the body loop starts at a
    ; garbage index and reads past the ring -> segments at cell (0,0).
    movzx ecx, byte [snk_head]
    movzx edx, byte [snk_len]
    cmp edx, 1
    jbe .as_nosnake              ; len <= 1: head only (guards dec underflow)
    dec edx
.as_body:
    dec ecx
    jns .as_bw
    mov ecx, 255
.as_bw:
    movzx eax, word [esi + ecx*2]
    movzx ebx, al
    movzx edi, ah
    imul ebx, ebx, SNAKE_CELL
    add ebx, 1
    imul edi, edi, SNAKE_CELL
    add edi, 1
    mov [snk_tx], ebx
    mov [snk_ty], edi
    ; fill_rect clobbers EAX/ECX/EDX (keeps only EBX/ESI/EDI/EBP) - the ring
    ; index (ECX) and the segment counter (EDX) are loop-carried, so they
    ; must survive the call.  (Losing them made the loop spin forever on
    ; garbage cell values - the original Snake freeze.)
    push ecx
    push edx
    fill_rect_call [snk_buf], [snk_bw], [snk_bh], [snk_tx], [snk_ty], 14, 14, 0x4CAF50
    pop edx
    pop ecx
    dec edx
    jnz .as_body
.as_nosnake:
    ; score
    call snk_fmt_score
    mov eax, snk_sbuf
    mov [snk_lbl], eax
    draw_text_call font_ui, [snk_buf], [snk_bw], [snk_bh], 10, 8, 0x009FB4D6, [snk_lbl]
    ; overlays
    cmp byte [snk_over], 0
    je .as_intro_chk
    fill_rect_call [snk_buf], [snk_bw], [snk_bh], 0, 0, [snk_bw], [snk_bh], 0x0A0F1A
    mov dword [snk_ct_str], s_snk_over
    mov dword [snk_ct_y], 150
    mov dword [snk_ct_col], 0x00FF6B6B
    call snk_center_text
    ; final score (the board wipe above also removed the top-left label)
    call snk_fmt_score
    mov dword [snk_ct_str], snk_sbuf
    mov dword [snk_ct_y], 184
    mov dword [snk_ct_col], 0x009FB4D6
    call snk_center_text
    mov dword [snk_ct_str], s_snk_restart
    mov dword [snk_ct_y], 234
    mov dword [snk_ct_col], 0x009FB4D6
    call snk_center_text
    jmp .as_done
.as_intro_chk:
    cmp byte [snk_started], 0
    je .as_intro
    jmp .as_done
.as_intro:
    mov dword [snk_ct_str], s_snk_intro
    mov dword [snk_ct_y], 260      ; below the starting row (y=192..208) so the
    mov dword [snk_ct_col], 0x009FB4D6  ; prompt never paints over the snake
    call snk_center_text
.as_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_snake_key: EAX = key code (128 up, 129 down, 130 left, 131 right)
app_snake_key:
    cmp byte [snk_over], 0
    je .ask_alive
    call snk_reset                 ; any key restarts after a game over
    mov byte [snk_started], 1
    ret
.ask_alive:
    cmp eax, 128
    je .ask_up
    cmp eax, 129
    je .ask_down
    cmp eax, 130
    je .ask_left
    cmp eax, 131
    je .ask_right
    ret
.ask_up:                           ; reject if opposite to the buffered dir OR
    cmp byte [snk_nx], 0               ; to the committed dir (so UP then DOWN inside
    jne .ask_upc                       ; one step is refused, and so is a buffered
    cmp byte [snk_ny], 1               ; turn that would reverse the committed one)
    je .ask_ret
.ask_upc:
    cmp byte [snk_dx], 0
    jne .ask_upok
    cmp byte [snk_dy], 1
    je .ask_ret
.ask_upok:
    mov byte [snk_nx], 0
    mov byte [snk_ny], -1
    mov byte [snk_started], 1
    ret
.ask_down:
    cmp byte [snk_nx], 0
    jne .ask_dnc
    cmp byte [snk_ny], -1
    je .ask_ret
.ask_dnc:
    cmp byte [snk_dx], 0
    jne .ask_dnok
    cmp byte [snk_dy], -1
    je .ask_ret
.ask_dnok:
    mov byte [snk_nx], 0
    mov byte [snk_ny], 1
    mov byte [snk_started], 1
    ret
.ask_left:
    cmp byte [snk_nx], 1
    jne .ask_lfc
    cmp byte [snk_ny], 0
    je .ask_ret
.ask_lfc:
    cmp byte [snk_dx], 1
    jne .ask_lfok
    cmp byte [snk_dy], 0
    je .ask_ret
.ask_lfok:
    mov byte [snk_nx], -1
    mov byte [snk_ny], 0
    mov byte [snk_started], 1
    ret
.ask_right:
    cmp byte [snk_nx], -1
    jne .ask_rtc
    cmp byte [snk_ny], 0
    je .ask_ret
.ask_rtc:
    cmp byte [snk_dx], -1
    jne .ask_rtok
    cmp byte [snk_dy], 0
    je .ask_ret
.ask_rtok:
    mov byte [snk_nx], 1
    mov byte [snk_ny], 0
    mov byte [snk_started], 1
    ret
.ask_ret:
    ret

; app_snake_click: click starts / restarts
app_snake_click:
    cmp byte [snk_over], 0
    je .clk_live
    call snk_reset
    mov byte [snk_started], 1
    ret
.clk_live:
    mov byte [snk_started], 1
    ret

; app_snake_anim(buf, bw, bh) -> EAX=1 when the board changed this tick
app_snake_anim:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp byte [snk_init], 0
    jne .asa_go
    call snk_reset
.asa_go:
    call snk_step
    cmp byte [snk_moved], 0
    je .asa_nodraw
    mov eax, [ebp+16]
    push eax
    mov eax, [ebp+12]
    push eax
    mov eax, [ebp+8]
    push eax
    call app_snake
    add esp, 12
    mov eax, 1
    jmp .asa_ret
.asa_nodraw:
    xor eax, eax
.asa_ret:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; =====================================================================
;  Task Manager (APP_TMGR) - "real OS" feature (v2.2).
;  Two animated meters (CPU / Memory, triangle-wave pseudo load updated
;  every 4th tick) + a process list: 3 fixed system processes on top,
;  then every open window in win_table slot order.  Click a row to
;  select it, then End Task closes that window.  System processes and
;  Task Manager itself cannot be killed.
; =====================================================================
TMG_ROW_Y0   equ 152
TMG_ROW_H    equ 24
TMG_ROW_X    equ 16
TMG_ROW_W    equ 608
TMG_SYS_N    equ 3
TMG_BTN_X    equ 496
TMG_BTN_Y    equ 370
TMG_BTN_W    equ 128
TMG_BTN_H    equ 26

tmgr_sel      dd -1               ; selected row (-1 = none)
tmgr_sel_id   dd -1               ; stable W_ID of the selected window (-1 = none)
tmgr_ctr      dd 0                ; animation tick counter
tmgr_cpu      dd 12               ; current fake CPU %
tmgr_mem      dd 38               ; current fake memory %
tmgr_f        dd 0                ; scratch: total rows (3 + open windows)
tmgr_g        dd 0                ; scratch: bool
tmgr_i2       dd 0                ; scratch: button colour
tmgr_w        dd 0                ; scratch: text / bar width
tmgr_x        dd 0                ; scratch: x coord
tmgr_y        dd 0                ; scratch: row y
tmgr_ty       dd 0                ; scratch: text y
tmgr_a        dd 0                ; buf
tmgr_b        dd 0                ; bw
tmgr_c        dd 0                ; bh
tmgr_lbl      dd 0                ; scratch: name string ptr
tmgr_lbl2     dd 0                ; scratch: memory string ptr
tmgr_nbuf     times 12 db 0
tmgr_sysmem   dd 1204, 868, 312
s_tm_sysnames dd s_tm_sys, s_tm_desk, s_tm_input

; tmgr_count_wins: tmgr_f = TMG_SYS_N + number of open windows.
; Uses EDX (NOT EDI): callers like app_tmgr_click are called from
; handle_input with EDI = the clicked window struct and must keep it.
tmgr_count_wins:
    push ebx
    push esi
    xor ebx, ebx
    xor esi, esi
.tc_w:
    cmp esi, MAX_WIN
    jae .tc_wd
    mov edx, esi
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_OPEN], 0
    je .tc_wn
    inc ebx
.tc_wn:
    inc esi
    jmp .tc_w
.tc_wd:
    add ebx, TMG_SYS_N
    mov [tmgr_f], ebx
    pop esi
    pop ebx
    ret

; tmgr_find_win: ECX = k-th open window (0-based) -> EDI = struct, 0 if none
tmgr_find_win:
    push ebx
    push esi
    xor esi, esi
    xor ebx, ebx
.tf_w:
    cmp esi, MAX_WIN
    jae .tf_none
    mov edi, esi
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .tf_n
    cmp ebx, ecx
    je .tf_ok
    inc ebx
.tf_n:
    inc esi
    jmp .tf_w
.tf_none:
    xor edi, edi
    pop esi
    pop ebx
    ret
.tf_ok:
    pop esi
    pop ebx
    ret

; tmgr_sel_validate: drop the Task Manager selection when the selected window
; is gone or the list shifted under it (another window closed, so row indices
; moved).  The row index alone is not stable, so the selection also remembers
; the window's stable W_ID.  Clobbers EAX/ECX/EDX/EDI (callers must save EDI).
tmgr_sel_validate:
    cmp dword [tmgr_sel], TMG_SYS_N - 1
    jle .tsv_ret                  ; -1 or a system row: nothing to validate
    mov ecx, [tmgr_sel]
    sub ecx, TMG_SYS_N
    call tmgr_find_win            ; EDI = k-th open window, or 0
    test edi, edi
    jz .tsv_drop
    mov eax, [edi + W_ID]
    cmp eax, [tmgr_sel_id]
    je .tsv_ret
.tsv_drop:
    mov dword [tmgr_sel], -1
    mov dword [tmgr_sel_id], -1
.tsv_ret:
    ret

; tmgr_itoa: EAX = 0..99999 -> decimal string in tmgr_nbuf; EAX = pointer
tmgr_itoa:
    mov edi, tmgr_nbuf + 10
    mov byte [edi], 0
    dec edi
    mov ecx, 10
.ti_l:
    xor edx, edx
    div ecx
    add dl, '0'
    mov [edi], dl
    dec edi
    test eax, eax
    jnz .ti_l
    inc edi
    mov eax, edi
    ret

; app_tmgr(buf, bw, bh)
app_tmgr:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    call tmgr_sel_validate        ; stale selection -> cleared before drawing
    mov eax, [ebp+8]
    mov [tmgr_a], eax
    mov eax, [ebp+12]
    mov [tmgr_b], eax
    mov eax, [ebp+16]
    mov [tmgr_c], eax
    call tmgr_count_wins
    ; background
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 0, 0, [tmgr_b], [tmgr_c], 0x0F172A
    ; ---- CPU meter ----
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 16, 14, 296, 96, 0x16233F
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 16, 14, 3, 96, 0x38BDF8
    mov dword [tmgr_lbl], s_tm_cpu
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 30, 24, 0x9FB4D6, [tmgr_lbl]
    mov eax, [tmgr_cpu]
    call tmgr_itoa
    mov [tmgr_lbl], eax
    push dword [tmgr_lbl]
    push dword font_ui
    call text_width
    add esp, 8
    mov [tmgr_w], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 224, 18, 0xF8FAFC, [tmgr_lbl]
    mov eax, [tmgr_w]
    add eax, 228
    mov [tmgr_x], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], [tmgr_x], 18, 0x9FB4D6, s_tm_pct
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 30, 66, 268, 16, 0x0A1428
    mov eax, [tmgr_cpu]
    imul eax, eax, 268
    mov ecx, 100
    xor edx, edx
    div ecx
    test eax, eax
    jz .tmg_cpb
    mov [tmgr_w], eax
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 30, 66, [tmgr_w], 16, 0x38BDF8
.tmg_cpb:
    ; ---- MEM meter ----
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 328, 14, 296, 96, 0x16233F
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 328, 14, 3, 96, 0x4CAF50
    mov dword [tmgr_lbl], s_tm_mem
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 342, 24, 0x9FB4D6, [tmgr_lbl]
    mov eax, [tmgr_mem]
    call tmgr_itoa
    mov [tmgr_lbl], eax
    push dword [tmgr_lbl]
    push dword font_ui
    call text_width
    add esp, 8
    mov [tmgr_w], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 536, 18, 0xF8FAFC, [tmgr_lbl]
    mov eax, [tmgr_w]
    add eax, 540
    mov [tmgr_x], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], [tmgr_x], 18, 0x9FB4D6, s_tm_pct
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 342, 66, 268, 16, 0x0A1428
    mov eax, [tmgr_mem]
    imul eax, eax, 268
    mov ecx, 100
    xor edx, edx
    div ecx
    test eax, eax
    jz .tmg_mpb
    mov [tmgr_w], eax
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 342, 66, [tmgr_w], 16, 0x4CAF50
.tmg_mpb:
    ; ---- list header ----
    mov dword [tmgr_lbl], s_tm_col_name
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 28, 124, 0x6B7C99, [tmgr_lbl]
    mov dword [tmgr_lbl], s_tm_col_stat
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 330, 124, 0x6B7C99, [tmgr_lbl]
    mov dword [tmgr_lbl], s_tm_col_mem
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 488, 124, 0x6B7C99, [tmgr_lbl]
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], 16, 146, 608, 1, 0x2E3D5A
    ; ---- rows ----
    xor ebx, ebx
.tmg_row:
    cmp ebx, [tmgr_f]
    jae .tmg_rows_done
    mov eax, ebx
    imul eax, eax, TMG_ROW_H
    add eax, TMG_ROW_Y0
    mov [tmgr_y], eax
    cmp ebx, [tmgr_sel]
    jne .tmg_nohl
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], TMG_ROW_X, [tmgr_y], TMG_ROW_W, TMG_ROW_H, 0x223558
.tmg_nohl:
    cmp ebx, TMG_SYS_N
    jae .tmg_wrow
    ; system row: name + fixed memory value
    mov eax, ebx
    shl eax, 2
    add eax, s_tm_sysnames
    mov eax, [eax]
    mov [tmgr_lbl], eax
    mov eax, ebx
    shl eax, 2
    add eax, tmgr_sysmem
    mov eax, [eax]
    call tmgr_itoa
    mov [tmgr_lbl2], eax
    mov eax, [tmgr_y]
    add eax, 4
    mov [tmgr_ty], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 28, [tmgr_ty], 0x9FB4D6, [tmgr_lbl]
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 330, [tmgr_ty], 0x4CAF50, s_tm_run
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 488, [tmgr_ty], 0x9FB4D6, [tmgr_lbl2]
    jmp .tmg_row_next
.tmg_wrow:
    mov eax, ebx
    sub eax, TMG_SYS_N
    mov ecx, eax
    call tmgr_find_win
    test edi, edi
    jz .tmg_row_next
    movzx eax, byte [edi + W_APP]
    call app_title_ptr
    mov [tmgr_lbl], eax
    mov eax, [edi + W_ID]
    imul eax, eax, 137
    mov ecx, 4096
    xor edx, edx
    div ecx
    add edx, 512
    mov eax, edx
    call tmgr_itoa
    mov [tmgr_lbl2], eax
    mov eax, [tmgr_y]
    add eax, 4
    mov [tmgr_ty], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 28, [tmgr_ty], 0xE8EDF5, [tmgr_lbl]
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 330, [tmgr_ty], 0x4CAF50, s_tm_run
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], 488, [tmgr_ty], 0x9FB4D6, [tmgr_lbl2]
.tmg_row_next:
    inc ebx
    jmp .tmg_row
.tmg_rows_done:
    ; ---- End Task button (dimmed when the selection is not killable) ----
    mov dword [tmgr_g], 0
    cmp dword [tmgr_sel], TMG_SYS_N - 1
    jle .tmg_btn
    mov eax, [tmgr_sel]
    sub eax, TMG_SYS_N
    mov ecx, eax
    call tmgr_find_win
    test edi, edi
    jz .tmg_btn
    cmp byte [edi + W_APP], APP_TMGR
    je .tmg_btn
    mov dword [tmgr_g], 1
.tmg_btn:
    mov dword [tmgr_i2], 0x4A2028
    cmp dword [tmgr_g], 0
    je .tmg_btn1
    mov dword [tmgr_i2], 0xDC2626
.tmg_btn1:
    fill_rect_call [tmgr_a], [tmgr_b], [tmgr_c], TMG_BTN_X, TMG_BTN_Y, TMG_BTN_W, TMG_BTN_H, [tmgr_i2]
    push dword s_tm_end
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, TMG_BTN_W
    sub ecx, eax
    sar ecx, 1
    add ecx, TMG_BTN_X
    mov [tmgr_x], ecx
    mov dword [tmgr_i2], 0x8A93A6
    cmp dword [tmgr_g], 0
    je .tmg_btn2
    mov dword [tmgr_i2], 0xF8FAFC
.tmg_btn2:
    mov eax, TMG_BTN_Y
    add eax, 5
    mov [tmgr_ty], eax
    draw_text_call font_ui, [tmgr_a], [tmgr_b], [tmgr_c], [tmgr_x], [tmgr_ty], [tmgr_i2], s_tm_end
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_tmgr_click: uses click_lx / click_ly (content-local coords).
; Preserves EDI: handle_input (.hc_tmgr) re-renders into [edi + W_BUF]
; right after this call, and tmgr_find_win / close_window use EDI as
; their window-struct argument.
app_tmgr_click:
    push edi
    call tmgr_sel_validate        ; stale selection must not act on End Task
    call tmgr_count_wins
    ; --- row hit? ---
    mov eax, [click_lx]
    cmp eax, TMG_ROW_X
    jb .tmg_ck_btn
    cmp eax, TMG_ROW_X + TMG_ROW_W
    jae .tmg_ck_btn
    mov eax, [click_ly]
    sub eax, TMG_ROW_Y0
    jl .tmg_ck_btn
    mov ecx, TMG_ROW_H
    xor edx, edx
    div ecx
    cmp eax, [tmgr_f]
    jae .tmg_ck_btn
    mov [tmgr_sel], eax
    ; remember the selected window's stable id (tmgr_sel_validate drops the
    ; selection if the window list shifts under this row index later)
    cmp eax, TMG_SYS_N - 1
    jle .tmg_ck_done
    mov ecx, eax
    sub ecx, TMG_SYS_N
    call tmgr_find_win            ; the row exists, so a window is there
    mov eax, [edi + W_ID]
    mov [tmgr_sel_id], eax
    jmp .tmg_ck_done
.tmg_ck_btn:
    mov eax, [click_lx]
    cmp eax, TMG_BTN_X
    jb .tmg_ck_done
    cmp eax, TMG_BTN_X + TMG_BTN_W
    jae .tmg_ck_done
    mov eax, [click_ly]
    cmp eax, TMG_BTN_Y
    jb .tmg_ck_done
    cmp eax, TMG_BTN_Y + TMG_BTN_H
    jae .tmg_ck_done
    cmp dword [tmgr_sel], TMG_SYS_N - 1
    jle .tmg_ck_done
    mov eax, [tmgr_sel]
    sub eax, TMG_SYS_N
    mov ecx, eax
    call tmgr_find_win
    test edi, edi
    jz .tmg_ck_done
    cmp byte [edi + W_APP], APP_TMGR
    je .tmg_ck_done
    call close_window               ; preserves EDI
    mov dword [tmgr_sel], -1
.tmg_ck_done:
    pop edi
    ret

; app_tmgr_anim(buf, bw, bh) -> EAX=1 when the meters were redrawn this tick
app_tmgr_anim:
    push ebp
    mov ebp, esp
    inc dword [tmgr_ctr]
    mov eax, [tmgr_ctr]
    and eax, 3
    jnz .taa_no
    ; CPU triangle wave 6..68 over a 64-tick period
    mov eax, [tmgr_ctr]
    mov ecx, 64
    xor edx, edx
    div ecx
    cmp edx, 32
    jae .taa_ch
    mov eax, edx
    shl eax, 1
    add eax, 6
    jmp .taa_c
.taa_ch:
    mov eax, 63
    sub eax, edx
    shl eax, 1
    add eax, 6
.taa_c:
    mov [tmgr_cpu], eax
    ; Memory triangle wave 30..54 over a 48-tick period
    mov eax, [tmgr_ctr]
    mov ecx, 48
    xor edx, edx
    div ecx
    cmp edx, 24
    jae .taa_mh
    add edx, 30
    mov [tmgr_mem], edx
    jmp .taa_draw
.taa_mh:
    mov eax, 48
    sub eax, edx
    add eax, 30
    mov [tmgr_mem], eax
.taa_draw:
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call app_tmgr
    add esp, 12
    mov eax, 1
    pop ebp
    ret
.taa_no:
    xor eax, eax
    pop ebp
    ret

; ---------------------------------------------------------------------
;  app_about(buf, bw, bh)
; ---------------------------------------------------------------------
app_about:
    push ebp
    mov ebp, esp
    ; background
    push dword 0x000F172A
    push dword [ebp+16]
    push dword [ebp+12]
    push dword 0
    push dword 0
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call fill_rect
    add esp, 32
    ; big title
    push dword s_ab_title
    push dword 0x00FFE066
    push dword 34
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_big
    call draw_text
    add esp, 32
    ; accent line under title
    push dword 0x0038BDF8
    push dword 3
    push dword 360
    push dword 84
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call fill_rect
    add esp, 32
    ; subtitle
    push dword s_ab_sub
    push dword 0x007DD3FC
    push dword 104
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_ui
    call draw_text
    add esp, 32
    ; body lines
    push dword s_ab_l3
    push dword 0x00CBD5E1
    push dword 140
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_mono
    call draw_text
    add esp, 32
    push dword s_ab_l4
    push dword 0x00CBD5E1
    push dword 162
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_mono
    call draw_text
    add esp, 32
    push dword s_ab_l5
    push dword 0x0094A3B8
    push dword 198
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_ui
    call draw_text
    add esp, 32
    ; separator + what's-new block
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 34, 240, 420, 1, 0x001E293B
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], 34, 252, 0x0038BDF8, s_ab_newh
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], 34, 282, 0x00CBD5E1, s_ab_n1
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], 34, 306, 0x00CBD5E1, s_ab_n2
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], 34, 330, 0x00CBD5E1, s_ab_n3
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], 34, 354, 0x00CBD5E1, s_ab_n4
    pop ebp
    ret

; ---------------------------------------------------------------------
;  app_demos(buf, bw, bh): initial frame (init state once, then render)
; ---------------------------------------------------------------------
app_demos:
    push ebp
    mov ebp, esp
    mov eax, [ebp+8]
    mov [pd_buf], eax
    call demos_init_state
    call demos_render
    pop ebp
    ret

; ---------------------------------------------------------------------
;  app_placeholder(buf, bw, bh): generic "app" screen
; ---------------------------------------------------------------------
app_placeholder:
    push ebp
    mov ebp, esp
    push dword 0x00111827
    push dword [ebp+16]
    push dword [ebp+12]
    push dword 0
    push dword 0
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call fill_rect
    add esp, 32
    push dword s_ph_txt
    push dword 0x0064748B
    push dword 180
    push dword 30
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_ui
    call draw_text
    add esp, 32
    pop ebp
    ret

; ---- new-app state flags ----
calc_inited db 0
cal_inited  db 0

; ---- app strings ----
s_ab_title:  db "DemoOS 2.2", 0
s_ab_sub:    db "Retro Art & Sound - 32-bit VBE edition", 0
s_ab_l3:     db "Video : VBE Linear 1280x800x32", 0
s_ab_l4:     db "Input : PS/2 IRQ1 + IRQ12 + VMMouse", 0
s_ab_newh:   db "NEW IN 2.2", 0
s_ab_n1:     db "- Task Manager with live CPU/memory meters", 0
s_ab_n2:     db "- Ctrl+Alt+Del security screen + lock screen", 0
s_ab_n3:     db "- Snake game, Paint v2, right-click menus", 0
s_ab_n4:     db "- Crisp anti-aliased fonts, SSE2 compositor", 0
s_ab_l5:     db "A tiny protected-mode desktop in NASM.", 0
s_demo_cap:  db "Demo Gallery - stars, plasma, bouncy balls, tunnel", 0
s_mu_title:  db "Music Player", 0
s_mu_sub:    db "Chiptune engine (PIT channel 2)", 0
s_ph_txt:    db "Coming soon", 0

; =====================================================================
;  PAINT app
; =====================================================================
PAINT_TB_H   equ 40                 ; toolbar height
PT_CLR_X     equ 372                ; CLR button
PT_CLR_W     equ 40
PT_UND_X     equ 418                ; UNDO button
PT_UND_W     equ 54
PT_TOOL_X0   equ 476                ; tool buttons P/E/L/R/F
PT_TOOL_ST   equ 32
PT_TOOL_SZ   equ 28
PT_BTN_Y     equ 7                  ; swatch / CLR / UNDO row
PT_BTN_H     equ 26
PT_TOOL_Y    equ 6                  ; tool button row
PT_CANVAS    equ 0x00F8FAFC         ; canvas white
paint_color  dd 0x00111827
paint_sel    db 0
paint_dirty  db 0
paint_buf    dd 0
paint_bw     dd 640
paint_bh     dd 400
pt_sx        dd 0
pt_col       dd 0
; --- Paint v2 state ---
paint_tool   dd 0                   ; 0 pencil, 1 eraser, 2 line, 3 rect, 4 fill
pt_down      db 0                   ; stroke in progress (LMB held on canvas)
pt_px        dd 0                   ; previous point (pencil/eraser interpolation)
pt_py        dd 0
pt_lx        dd 0                   ; last drawn point (move-skip optimisation)
pt_ly        dd 0
pt_stx       dd 0                   ; stroke start (line/rect preview anchor)
pt_sty       dd 0
undo_valid   db 0                   ; UNDO_BASE holds a restorable snapshot
undo_shown   db 0                   ; undo_valid the toolbar UNDO label shows
pt_qh        dd 0                   ; flood queue head/tail
pt_qt        dd 0
pt_fx        dd 0                   ; flood span left / row y
pt_fy        dd 0
pt_fx1       dd 0                   ; flood span right
pt_ftarget   dd 0                   ; flood target colour
pt_fpaint    dd 0                   ; flood paint colour
pt_runl      dd 0                   ; scanline scratch
pt_runr      dd 0
pt_scany     dd 0
pt_scanx     dd 0
pt_rowbase   dd 0
pt_mx        dd 0                   ; tick: current mouse (content coords)
pt_my        dd 0
pt_str       dd 0                   ; scratch: string pointer
; pt_hline memory args + DDA scratch
pt_hx0       dd 0
pt_hy0       dd 0
pt_hx1       dd 0
pt_hy1       dd 0
pt_hbr       dd 6
pt_hcol      dd 0
pt_hdx       dd 0
pt_hdy       dd 0
pt_hn        dd 0
pt_hincx     dd 0
pt_hincy     dd 0
pt_hxacc     dd 0
pt_hyacc     dd 0
pt_hi        dd 0
pt_r0x       dd 0                   ; pt_rect2 scratch
pt_r0y       dd 0
pt_r1x       dd 0
pt_r1y       dd 0

paint_palette:
    dd 0x00111827, 0x00DC2626, 0x00EA580C, 0x00D97706
    dd 0x0016A34A, 0x000D9488, 0x002563EB, 0x004F46E5
    dd 0x009333EA, 0x00DB2777, 0x0092400E, 0x00FFFFFF

; ---------------------------------------------------------------------
;  pt_snapshot / pt_restore: copy the whole 640x400 canvas between
;  paint_buf and UNDO_BASE (rep movsd, 640*400 = 256000 dwords).  Callers
;  must preserve ESI/EDI (they push them before calling).
; ---------------------------------------------------------------------
pt_snapshot:
    mov esi, [paint_buf]
    mov edi, UNDO_BASE
    mov ecx, [paint_bw]
    imul ecx, [paint_bh]       ; pixels == dwords (1 px = 4 B = 1 dword);
    rep movsd                  ; do NOT shr 2 here - that copied only 1/4
    ret                        ; of the canvas (the undo "no-op" bug)

pt_restore:
    mov esi, UNDO_BASE
    mov edi, [paint_buf]
    mov ecx, [paint_bw]
    imul ecx, [paint_bh]
    rep movsd
    ret

; ---------------------------------------------------------------------
;  pt_hline: DDA line from (pt_hx0,pt_hy0) to (pt_hx1,pt_hy1) plotting a
;  pt_hbr x pt_hbr brush in pt_hcol at every step.  Plots are clamped to
;  the canvas; the toolbar strip (y < PAINT_TB_H) is never painted.
;  Clobbers EAX/ECX/EDX/ESI/EDI (callers push them).
; ---------------------------------------------------------------------
pt_hline:
    ; dx SIGNED (a line may run right->left / bottom->top; storing |dx| made
    ; such strokes mirror or fall off the canvas)
    mov eax, [pt_hx1]
    sub eax, [pt_hx0]
    mov [pt_hdx], eax
    test eax, eax
    jns .ph1adx
    neg eax
.ph1adx:
    mov ecx, eax                    ; |dx|
    mov eax, [pt_hy1]
    sub eax, [pt_hy0]
    mov [pt_hdy], eax
    test eax, eax
    jns .ph1ady
    neg eax
.ph1ady:
    cmp ecx, eax                    ; n = max(|dx|,|dy|) + 1
    jae .ph1an
    mov ecx, eax
.ph1an:
    inc ecx
    mov [pt_hn], ecx
    mov eax, [pt_hdx]               ; inc_x = (dx<<16) / n  (SIGNED)
    shl eax, 16
    cdq
    idiv ecx
    mov [pt_hincx], eax
    mov eax, [pt_hdy]               ; inc_y = (dy<<16) / n  (SIGNED)
    shl eax, 16
    cdq
    idiv ecx
    mov [pt_hincy], eax
    mov eax, [pt_hx0]
    shl eax, 16
    mov [pt_hxacc], eax
    mov eax, [pt_hy0]
    shl eax, 16
    mov [pt_hyacc], eax
    mov dword [pt_hi], 0
.ph4:
    mov eax, [pt_hxacc]
    shr eax, 16                     ; x
    mov ecx, [pt_hyacc]
    shr ecx, 16                     ; y
    cmp eax, 0                      ; clamp x to [0, bw-br]
    jge .ph5
    xor eax, eax
.ph5:
    mov edx, [paint_bw]
    sub edx, [pt_hbr]
    cmp eax, edx
    jle .ph6
    mov eax, edx
.ph6:
    cmp ecx, PAINT_TB_H             ; clamp y to [TBH, bh-br]
    jge .ph7
    mov ecx, PAINT_TB_H
.ph7:
    mov edx, [paint_bh]
    sub edx, [pt_hbr]
    cmp ecx, edx
    jle .ph8
    mov ecx, edx
.ph8:
    mov edx, [paint_bw]             ; base = paint_buf + (y*bw + x)*4
    imul edx, ecx
    add edx, eax
    shl edx, 2
    add edx, [paint_buf]
    mov edi, [pt_hcol]              ; colour
    mov esi, [pt_hbr]               ; rows
.phrow:
    mov ecx, [pt_hbr]               ; cols per row - RELOADED each row!
    ; (an empty .phrow label falling through to .phpix left ECX=0 from the
    ;  previous row -> dec wrapped to 4 billion iterations = the freeze)
.phpix:
    mov [edx], edi
    add edx, 4
    dec ecx
    jnz .phpix
    mov eax, [paint_bw]             ; next row: skip (bw - br) pixels
    sub eax, [pt_hbr]
    shl eax, 2
    add edx, eax
    dec esi
    jnz .phrow
    mov eax, [pt_hxacc]
    add eax, [pt_hincx]
    mov [pt_hxacc], eax
    mov eax, [pt_hyacc]
    add eax, [pt_hincy]
    mov [pt_hyacc], eax
    inc dword [pt_hi]
    mov eax, [pt_hi]
    cmp eax, [pt_hn]
    jb .ph4
    ret

; pt_rect2: 2px-ish outline (brush pt_hbr) of the rectangle
; (pt_hx0,pt_hy0)-(pt_hx1,pt_hy1).  Clobbers like pt_hline.
pt_rect2:
    mov eax, [pt_hx0]
    mov [pt_r0x], eax
    mov eax, [pt_hy0]
    mov [pt_r0y], eax
    mov eax, [pt_hx1]
    mov [pt_r1x], eax
    mov eax, [pt_hy1]
    mov [pt_r1y], eax
    ; top edge
    mov eax, [pt_r0x]
    mov [pt_hx0], eax
    mov eax, [pt_r0y]
    mov [pt_hy0], eax
    mov eax, [pt_r1x]
    mov [pt_hx1], eax
    mov eax, [pt_r0y]
    mov [pt_hy1], eax
    call pt_hline
    ; bottom edge
    mov eax, [pt_r0x]
    mov [pt_hx0], eax
    mov eax, [pt_r1y]
    mov [pt_hy0], eax
    mov eax, [pt_r1x]
    mov [pt_hx1], eax
    mov eax, [pt_r1y]
    mov [pt_hy1], eax
    call pt_hline
    ; left edge
    mov eax, [pt_r0x]
    mov [pt_hx0], eax
    mov eax, [pt_r0y]
    mov [pt_hy0], eax
    mov eax, [pt_r0x]
    mov [pt_hx1], eax
    mov eax, [pt_r1y]
    mov [pt_hy1], eax
    call pt_hline
    ; right edge
    mov eax, [pt_r1x]
    mov [pt_hx0], eax
    mov eax, [pt_r0y]
    mov [pt_hy0], eax
    mov eax, [pt_r1x]
    mov [pt_hx1], eax
    mov eax, [pt_r1y]
    mov [pt_hy1], eax
    call pt_hline
    ret

; ---------------------------------------------------------------------
;  pt_fill: SCANLINE flood fill from (EAX=x, ECX=y) with paint_color over
;  the target-coloured region.  Whole horizontal runs are painted and
;  queued at once: FLOODQ_BASE holds packed spans
;  x0 | x1<<10 | y<<20 (x0/x1 < 640, y < 400), so a full 640x400 canvas
;  only needs a few hundred queue entries and the fill is several times
;  faster than the per-pixel BFS it replaces (which froze the UI ~0.6s
;  on a full canvas).  A run is painted when queued, so no cell is
;  visited twice.  The toolbar strip (y < PAINT_TB_H) is protected.
;  Clobbers EAX/ECX/EDX/EBX/ESI/EDI.
; ---------------------------------------------------------------------
pt_fill:
    push ebx
    push esi
    push edi
    cmp ecx, PAINT_TB_H
    jb .pf_ret                      ; toolbar: refuse
    cmp eax, [paint_bw]
    jae .pf_ret                     ; out of range (unsigned catches <0)
    cmp ecx, [paint_bh]
    jae .pf_ret
    mov edx, ecx
    imul edx, [paint_bw]
    add edx, eax
    shl edx, 2
    add edx, [paint_buf]
    mov ebx, [edx]                  ; target colour
    mov esi, [paint_color]
    cmp ebx, esi
    je .pf_ret                      ; already the paint colour
    mov [pt_ftarget], ebx
    mov [pt_fpaint], esi
    mov [pt_fy], ecx
    ; ---- seed row: extend left / right, paint it, queue the span ----
    mov edi, ecx
    imul edi, [paint_bw]
    shl edi, 2
    add edi, [paint_buf]            ; row base
    mov [pt_fx], eax
.pf_l:
    mov ecx, [pt_fx]
    test ecx, ecx
    jz .pf_l_done
    cmp [edi + ecx*4 - 4], ebx
    jne .pf_l_done
    dec ecx
    mov [pt_fx], ecx
    jmp .pf_l
.pf_l_done:
    mov eax, [pt_fx]
.pf_r:
    inc eax
    cmp eax, [paint_bw]
    jae .pf_r_done
    cmp [edi + eax*4], ebx
    je .pf_r
.pf_r_done:
    dec eax
    mov [pt_fx1], eax
    ; paint the seed span
    mov edx, [pt_fx]
    lea edi, [edi + edx*4]
    mov ecx, eax
    sub ecx, edx
    inc ecx
    mov eax, [pt_fpaint]
    rep stosd
    ; queue starts empty: push the seed span
    mov dword [pt_qh], 0
    mov dword [pt_qt], 1
    mov eax, [pt_fx]
    mov ecx, [pt_fx1]
    shl ecx, 10
    or  eax, ecx
    mov ecx, [pt_fy]
    shl ecx, 20
    or  eax, ecx
    mov [FLOODQ_BASE], eax
    ; ---- main loop: pop a span, scan the rows above and below it ----
.pf_loop:
    mov eax, [pt_qh]
    cmp eax, [pt_qt]
    jae .pf_ret
    mov edx, [FLOODQ_BASE + eax*4]
    inc dword [pt_qh]
    mov ecx, edx
    and ecx, 0x3FF                  ; x0
    mov [pt_fx], ecx
    mov ecx, edx
    shr ecx, 10
    and ecx, 0x3FF                  ; x1
    mov [pt_fx1], ecx
    shr edx, 20                     ; y
    mov [pt_fy], edx
    ; row above (y-1): skipped when it would reach the toolbar
    mov ecx, edx
    dec ecx
    cmp ecx, PAINT_TB_H
    jb .pf_above_done               ; unsigned: also catches y == 0
    call pf_scan_row
.pf_above_done:
    mov ecx, [pt_fy]
    inc ecx
    cmp ecx, [paint_bh]
    jae .pf_loop
    call pf_scan_row
    jmp .pf_loop
.pf_ret:
    pop edi
    pop esi
    pop ebx
    ret

; pf_scan_row: ECX = row y.  Scan x in [pt_fx .. pt_fx1]; every run of
; target colour (EBX) is extended over its whole length, painted and
; queued as a span.  Preserves EBX; clobbers EAX/ECX/EDX/ESI/EDI.
pf_scan_row:
    mov [pt_scany], ecx
    mov eax, ecx
    imul eax, [paint_bw]
    shl eax, 2
    add eax, [paint_buf]
    mov [pt_rowbase], eax
    mov eax, [pt_fx]
    mov [pt_scanx], eax
.sr_loop:
    mov ecx, [pt_scanx]
    cmp ecx, [pt_fx1]
    ja .sr_done
    mov esi, [pt_rowbase]
    cmp [esi + ecx*4], ebx
    je .sr_run
    inc ecx
    mov [pt_scanx], ecx
    jmp .sr_loop
.sr_run:
    ; extend left from x
    mov edx, ecx
.sr_l:
    test edx, edx
    jz .sr_l_done
    cmp [esi + edx*4 - 4], ebx
    jne .sr_l_done
    dec edx
    jmp .sr_l
.sr_l_done:
    mov [pt_runl], edx
    ; extend right from x
    mov eax, ecx
.sr_r:
    inc eax
    cmp eax, [paint_bw]
    jae .sr_r_done
    cmp [esi + eax*4], ebx
    je .sr_r
.sr_r_done:
    dec eax
    mov [pt_runr], eax
    ; paint the run
    mov ecx, eax
    sub ecx, edx
    inc ecx
    lea edi, [esi + edx*4]
    mov eax, [pt_fpaint]
    rep stosd
    ; queue the span: x0 | x1<<10 | y<<20
    mov eax, [pt_runl]
    mov ecx, [pt_runr]
    shl ecx, 10
    or  eax, ecx
    mov ecx, [pt_scany]
    shl ecx, 20
    or  eax, ecx
    mov ecx, [pt_qt]
    mov [FLOODQ_BASE + ecx*4], eax
    inc ecx
    mov [pt_qt], ecx
    ; continue scanning right after this run
    mov eax, [pt_runr]
    inc eax
    mov [pt_scanx], eax
    jmp .sr_loop
.sr_done:
    ret

; app_paint(buf, bw, bh): initial render (white canvas + toolbar)
app_paint:
    push ebp
    mov ebp, esp
    mov byte [undo_valid], 0        ; fresh canvas: no undo history
    mov byte [undo_shown], 0        ; toolbar UNDO label already matches
    mov eax, [ebp+8]
    mov [paint_buf], eax
    mov eax, [ebp+12]
    mov [paint_bw], eax
    mov eax, [ebp+16]
    mov [paint_bh], eax
    ; white canvas over whole buffer
    push dword 0x00F8FAFC
    push dword [ebp+16]
    push dword [ebp+12]
    push dword 0
    push dword 0
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    call fill_rect
    add esp, 32
    call app_paint_toolbar
    pop ebp
    ret

; app_paint_toolbar(): repaint the toolbar strip (swatches + CLR) into paint_buf
app_paint_toolbar:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    ; toolbar background
    push dword 0x001E293B
    push dword PAINT_TB_H
    push dword [paint_bw]
    push dword 0
    push dword 0
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    ; 12 swatches
    xor ebx, ebx
.pt_sw:
    cmp ebx, 12
    jae .pt_clr
    mov eax, ebx
    imul eax, eax, 30
    add eax, 8
    mov [pt_sx], eax
    ; selection border (2px accent) if this swatch is selected
    movzx ecx, byte [paint_sel]
    cmp ebx, ecx
    jne .pt_nosel
    push dword 0x0038BDF8
    push dword 30
    push dword 30
    push dword 5
    mov eax, [pt_sx]
    sub eax, 2
    push eax
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
.pt_nosel:
    ; swatch 26x26
    mov eax, ebx
    shl eax, 2
    add eax, paint_palette
    mov eax, [eax]
    mov [pt_col], eax
    push dword [pt_col]
    push dword 26
    push dword 26
    push dword 7
    push dword [pt_sx]
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    inc ebx
    jmp .pt_sw
.pt_clr:
    ; --- CLR button ---
    push dword 0x00334155
    push dword PT_BTN_H
    push dword PT_CLR_W
    push dword PT_BTN_Y
    push dword PT_CLR_X
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    push dword s_paint_clr
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, PT_CLR_W
    sub ecx, eax
    sar ecx, 1
    add ecx, PT_CLR_X
    push dword s_paint_clr
    push dword 0x00E5E7EB
    push dword 9
    push ecx
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    push dword font_ui
    call draw_text
    add esp, 32
    ; --- UNDO button (text dimmed while no snapshot) ---
    push dword 0x00334155
    push dword PT_BTN_H
    push dword PT_UND_W
    push dword PT_BTN_Y
    push dword PT_UND_X
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    mov eax, 0x0064748B
    cmp byte [undo_valid], 0
    je .pt_und_txt
    mov eax, 0x00E5E7EB
.pt_und_txt:
    mov [pt_col], eax
    push dword s_paint_und
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, PT_UND_W
    sub ecx, eax
    sar ecx, 1
    add ecx, PT_UND_X
    push dword s_paint_und
    push dword [pt_col]
    push dword 9
    push ecx
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    push dword font_ui
    call draw_text
    add esp, 32
    ; --- 5 tool buttons P/E/L/R/F ---
    xor ebx, ebx
.pt_tool:
    cmp ebx, 5
    jae .pt_tools_done
    mov eax, ebx
    imul eax, eax, PT_TOOL_ST
    add eax, PT_TOOL_X0
    mov [pt_sx], eax
    movzx ecx, byte [paint_tool]
    cmp ebx, ecx
    jne .pt_tnosel
    ; selected: 2px accent border (accent box under the button face)
    mov eax, [pt_sx]
    sub eax, 2
    push dword 0x0038BDF8
    push dword PT_TOOL_SZ + 4
    push dword PT_TOOL_SZ + 4
    push dword PT_TOOL_Y - 2
    push eax
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
.pt_tnosel:
    push dword 0x00334155
    push dword PT_TOOL_SZ
    push dword PT_TOOL_SZ
    push dword PT_TOOL_Y
    push dword [pt_sx]
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    ; letter centred
    lea eax, [s_pt_tool + ebx*2]
    mov [pt_str], eax
    push dword [pt_str]
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, PT_TOOL_SZ
    sub ecx, eax
    sar ecx, 1
    add ecx, [pt_sx]
    push dword [pt_str]
    push dword 0x00E5E7EB
    push dword 9
    push ecx
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    push dword font_ui
    call draw_text
    add esp, 32
    inc ebx
    jmp .pt_tool
.pt_tools_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_paint_tick(EDI=window): stroke engine, runs every main-loop
; iteration.  Preserves EBX/ESI/EDI (paint_wake keeps EDI = window).
app_paint_tick:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp byte [pt_down], 0
    je .ptk_done
    cmp byte [mouse_lbtn], 0
    je .ptk_release               ; LMB released: stroke ends
    ; current mouse position in content coordinates
    mov eax, [mouse_x]
    sub eax, [edi + W_X]
    mov [pt_mx], eax
    mov eax, [mouse_y]
    sub eax, [edi + W_Y]
    sub eax, TITLE_H
    mov [pt_my], eax
    ; bounds: must be inside the canvas
    cmp dword [pt_mx], 0
    jl .ptk_done
    mov eax, [paint_bw]
    cmp dword [pt_mx], eax
    jge .ptk_done
    cmp dword [pt_my], PAINT_TB_H
    jl .ptk_done
    mov eax, [paint_bh]
    cmp dword [pt_my], eax
    jge .ptk_done
    ; skip when the mouse has not moved since the last drawn point
    mov eax, [pt_mx]
    cmp eax, [pt_lx]
    jne .ptk_draw
    mov eax, [pt_my]
    cmp eax, [pt_ly]
    je .ptk_done
.ptk_draw:
    movzx eax, byte [paint_tool]
    cmp eax, 4
    je .ptk_done                   ; fill: nothing happens while dragging
    cmp eax, 2
    jae .ptk_geo                   ; line (2) / rect (3): preview over the snapshot
    ; --- pencil (0) / eraser (1): interpolate from the previous point ---
    cli                         ; same atomic arg-handoff guard as .ptk_geo
    mov dword [pt_hbr], 6
    cmp eax, 1
    jne .ptk_pe_col
    mov eax, PT_CANVAS
    jmp .ptk_pe_set
.ptk_pe_col:
    mov eax, [paint_color]
.ptk_pe_set:
    mov [pt_hcol], eax
    mov eax, [pt_px]
    mov [pt_hx0], eax
    mov eax, [pt_py]
    mov [pt_hy0], eax
    mov eax, [pt_mx]
    mov [pt_hx1], eax
    mov eax, [pt_my]
    mov [pt_hy1], eax
    call pt_hline
    sti
    mov eax, [pt_mx]
    mov [pt_px], eax
    mov eax, [pt_my]
    mov [pt_py], eax
    mov eax, [pt_mx]
    mov [pt_lx], eax
    mov eax, [pt_my]
    mov [pt_ly], eax
    mov byte [paint_dirty], 1
    jmp .ptk_done
.ptk_geo:
    call pt_restore                ; canvas = pre-stroke snapshot
    ; cli around the arg handoff: an intermittent corruption was observed
    ; between writing the pt_h* args and pt_hline reading them (the debug
    ; build with extra `out` instructions "fixed" it by shifting timing).
    ; The window is ~10 instructions + the pt_hline/pt_rect2 call (~1-4 us),
    ; so blocking IRQs here is cheap and makes the handoff atomic.
    cli
    mov dword [pt_hbr], 2
    mov eax, [paint_color]
    mov [pt_hcol], eax
    mov eax, [pt_stx]
    mov [pt_hx0], eax
    mov eax, [pt_sty]
    mov [pt_hy0], eax
    mov eax, [pt_mx]
    mov [pt_hx1], eax
    mov eax, [pt_my]
    mov [pt_hy1], eax
    cmp byte [paint_tool], 3
    je .ptk_rect
    call pt_hline
    jmp .ptk_geo_done
.ptk_rect:
    call pt_rect2
.ptk_geo_done:
    sti
    mov eax, [pt_mx]
    mov [pt_lx], eax
    mov eax, [pt_my]
    mov [pt_ly], eax
    mov byte [paint_dirty], 1
    jmp .ptk_done
.ptk_release:
    mov byte [pt_down], 0
.ptk_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_paint_click(): handle toolbar + canvas clicks (click_lx/click_ly are
; window-content coordinates; toolbar = y < PAINT_TB_H)
app_paint_click:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp dword [click_ly], PAINT_TB_H
    jae .ptc_canvas
    ; ---------- toolbar: swatches ----------
    xor ebx, ebx
.ptc_sw:
    cmp ebx, 12
    jae .ptc_btns
    mov eax, ebx
    imul eax, eax, 30
    add eax, 8
    mov ecx, [click_lx]
    sub ecx, eax
    jl .ptc_swnext
    cmp ecx, 26
    jge .ptc_swnext
    mov ecx, [click_ly]
    sub ecx, PT_BTN_Y
    jl .ptc_swnext
    cmp ecx, PT_BTN_H
    jge .ptc_swnext
    mov byte [paint_sel], bl
    mov eax, ebx
    shl eax, 2
    add eax, paint_palette
    mov eax, [eax]
    mov [paint_color], eax
    call app_paint_toolbar
    mov byte [paint_dirty], 1
    jmp .ptc_done
.ptc_swnext:
    inc ebx
    jmp .ptc_sw
    ; ---------- toolbar: CLR (undoable) ----------
.ptc_btns:
    mov ecx, [click_lx]
    sub ecx, PT_CLR_X
    jl .ptc_undo
    cmp ecx, PT_CLR_W
    jge .ptc_undo
    mov ecx, [click_ly]
    sub ecx, PT_BTN_Y
    jl .ptc_tools
    cmp ecx, PT_BTN_H
    jge .ptc_tools
    call pt_snapshot
    mov byte [undo_valid], 1
    push dword PT_CANVAS
    mov eax, [paint_bh]
    sub eax, PAINT_TB_H
    push eax
    push dword [paint_bw]
    push dword PAINT_TB_H
    push dword 0
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    mov byte [paint_dirty], 1
    jmp .ptc_done
    ; ---------- toolbar: UNDO ----------
.ptc_undo:
    mov ecx, [click_lx]
    sub ecx, PT_UND_X
    jl .ptc_tools
    cmp ecx, PT_UND_W
    jge .ptc_tools
    mov ecx, [click_ly]
    sub ecx, PT_BTN_Y
    jl .ptc_tools
    cmp ecx, PT_BTN_H
    jge .ptc_tools
    cmp byte [undo_valid], 0
    je .ptc_done
    call pt_restore
    call app_paint_toolbar          ; refresh selection highlights
    mov byte [undo_valid], 0
    mov byte [paint_dirty], 1
    jmp .ptc_done
    ; ---------- toolbar: tool buttons P/E/L/R/F ----------
.ptc_tools:
    mov ecx, [click_lx]
    sub ecx, PT_TOOL_X0
    jl .ptc_done
    cmp ecx, 5 * PT_TOOL_ST
    jge .ptc_done
    mov eax, ecx
    xor edx, edx
    mov ecx, PT_TOOL_ST
    div ecx                         ; eax = index, edx = offset within cell
    cmp edx, PT_TOOL_SZ
    jae .ptc_done                   ; gap between buttons
    mov byte [paint_tool], al
    call app_paint_toolbar
    mov byte [paint_dirty], 1
    jmp .ptc_done
    ; ---------- canvas ----------
.ptc_canvas:
    movzx eax, byte [paint_tool]
    cmp eax, 4
    je .ptc_fill
    ; stroke tools (pencil/eraser/line/rect): snapshot + begin stroke
    call pt_snapshot
    mov byte [undo_valid], 1
    mov byte [pt_down], 1
    mov eax, [click_lx]
    mov [pt_px], eax
    mov [pt_stx], eax
    mov [pt_lx], eax
    mov eax, [click_ly]
    mov [pt_py], eax
    mov [pt_sty], eax
    mov [pt_ly], eax
    ; initial mark at the click point
    mov eax, [click_lx]
    mov [pt_hx0], eax
    mov [pt_hx1], eax
    mov eax, [click_ly]
    mov [pt_hy0], eax
    mov [pt_hy1], eax
    cmp byte [paint_tool], 2
    jae .ptc_init_thin
    mov dword [pt_hbr], 6           ; pencil/eraser: fat brush
    cmp byte [paint_tool], 1
    jne .ptc_init_col
    mov eax, PT_CANVAS              ; eraser paints the canvas white
    jmp .ptc_init_setcol
.ptc_init_col:
    mov eax, [paint_color]
.ptc_init_setcol:
    mov [pt_hcol], eax
    call pt_hline
    mov byte [paint_dirty], 1
    jmp .ptc_done
.ptc_init_thin:
    mov dword [pt_hbr], 2           ; line: 2px; rect: degenerate box = dot
    mov eax, [paint_color]
    mov [pt_hcol], eax
    call pt_hline
    mov byte [paint_dirty], 1
    jmp .ptc_done
.ptc_fill:
    ; clicking a pixel that already is the paint colour is a no-op: don't
    ; arm UNDO for it (nothing would change)
    mov eax, [click_ly]
    imul eax, [paint_bw]
    add eax, [click_lx]
    shl eax, 2
    add eax, [paint_buf]
    mov eax, [eax]
    cmp eax, [paint_color]
    je .ptc_done
    call pt_snapshot
    mov byte [undo_valid], 1
    mov eax, [click_lx]
    mov ecx, [click_ly]
    call pt_fill
    mov byte [paint_dirty], 1
    jmp .ptc_done
.ptc_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

s_paint_clr: db "CLR", 0
s_paint_und: db "UNDO", 0
s_pt_tool:   db "P", 0
             db "E", 0
             db "L", 0
             db "R", 0
             db "F", 0

; =====================================================================
;  DEMOS app - animated scenes: starfield / plasma / bouncing balls
;  Scene area 640x368 (y 0..367); selector bar y 368..400.
;  All painters draw into pd_buf (the window's W_BUF, stride 640).
; =====================================================================
PD_BW   equ 640
PD_BH   equ 400

demos_scene db 0
demos_init  db 0
demos_seed  dd 0x1A2B3C4D

stars     times 300*8 db 0         ; per star: angle(dw @0), radius(dw @4)
balls     times 6*20 db 0          ; x,y,vx,vy,color
ball_hw   times 15 dd 0            ; circle half-width for dy=0..14 (r=14)
ball_cols dd 0x00EF4444,0x00F97316,0x00EAB308,0x0022C55E,0x0006B6D4,0x00D946EF
ball_vxs  dd 10,-12,8,-14,12,-10
ball_vys  dd 8,10,-12,8,-10,12

; demos scratch
pd_buf  dd 0
pd_t    dd 0
pd_qy   dd 0
pd_py   dd 0
pd_qx   dd 0
pd_s1   dd 0
pd_s2   dd 0
pd_s3   dd 0
pd_qcolors times 160 dd 0
; plasma fast tables: per-frame sine strips + 768-entry colour LUT
pl_s1x  times 160 db 0
pl_s3k  times 256 db 0
pl_lut  times 768 dd 0
; tunnel scene: precomputed quarter-res phase per cell (160*92)
tunnel_base times 160*92 db 0
demos_tbl_ready db 0
demos_force db 0
; stars/balls/bar scratch
rs_sx dd 0
rs_sy dd 0
rs_size dd 0
rs_col dd 0
rs_sin dd 0
rs_cos dd 0
rb_bx dd 0
rb_by dd 0
rb_col dd 0
rb_dy dd 0
drb_bx dd 0
drb_bgcol dd 0
drb_txcol dd 0
drb_lbl dd 0
drb_tx dd 0
demo_btn_lbl dd s_demo_stars, s_demo_plasma, s_demo_balls, s_demo_tunnel

; isqrt: EAX=n(>=0) -> EAX=floor(sqrt(n))
isqrt:
    push ebx
    xor ebx, ebx
.is_l:
    mov edx, ebx
    inc edx
    imul edx, edx
    cmp edx, eax
    jg .is_d
    inc ebx
    jmp .is_l
.is_d:
    mov eax, ebx
    pop ebx
    ret

; demos_build_tables: plasma colour LUT + tunnel phase map (once).
;   Preserves ebx/ecx/edx/esi/edi/ebp.
demos_build_tables:
    push ebx
    push ecx
    push edx
    push esi
    push edi
    ; plasma LUT: sum 0..765 -> wheel32[((sum*85)>>8) & 255]
    xor ecx, ecx
.dbt_lut:
    mov eax, ecx
    imul eax, eax, 85
    shr eax, 8
    and eax, 255
    mov eax, [wheel32 + eax*4]
    mov [pl_lut + ecx*4], eax
    inc ecx
    cmp ecx, 768
    jb .dbt_lut
    ; tunnel phase map: 160 x 92 quarter-res cells
    xor ebx, ebx                 ; qy
.dbt_ty:
    cmp ebx, 92
    jae .dbt_done
    xor ecx, ecx                 ; qx
.dbt_tx:
    ; dx = qx*2 - 159 ; dy = qy*2 - 91
    mov eax, ecx
    add eax, eax
    sub eax, 159
    mov [dbt_dx], eax
    imul eax, eax                ; dx*dx
    mov edx, ebx
    add edx, edx
    sub edx, 91
    mov [dbt_dy], edx
    imul edx, edx                ; dy*dy
    add eax, edx                 ; r^2
    call isqrt                   ; eax = r
    imul eax, eax, 6             ; ring phase 6*r
    ; spiral angle: atan2(dy, dx) * 256/(2*pi)  (x87, init only)
    fild dword [dbt_dy]
    fild dword [dbt_dx]
    fpatan
    fmul dword [dbt_k]
    fistp dword [dbt_ang]
    add eax, [dbt_ang]
    and eax, 255
    mov edi, ebx
    imul edi, edi, 160
    add edi, ecx
    mov [tunnel_base + edi], al
    inc ecx
    cmp ecx, 160
    jb .dbt_tx
    inc ebx
    jmp .dbt_ty
.dbt_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret
dbt_k   dd 40.7436654
dbt_ang dd 0
dbt_dx  dd 0
dbt_dy  dd 0

; lfsr_next -> EAX pseudorandom
lfsr_next:
    mov eax, [demos_seed]
    imul eax, eax, 1103515245
    add eax, 12345
    mov [demos_seed], eax
    ret

; demos_init_state: build ball_hw, stars, balls once
demos_init_state:
    cmp byte [demos_init], 0
    jne .di_done
    cmp byte [demos_tbl_ready], 0
    jne .di_tblok
    call demos_build_tables
    mov byte [demos_tbl_ready], 1
.di_tblok:
    push ebx
    push esi
    xor ebx, ebx
.di_hw:
    mov eax, ebx
    imul eax, eax
    mov edx, 196
    sub edx, eax
    mov eax, edx
    call isqrt
    mov esi, ebx
    shl esi, 2
    add esi, ball_hw
    mov [esi], eax
    inc ebx
    cmp ebx, 15
    jb .di_hw
    xor ebx, ebx
.di_star:
    call lfsr_next
    and eax, 255
    mov esi, ebx
    imul esi, esi, 8
    add esi, stars
    mov [esi], eax              ; angle 0..255
    call lfsr_next
    and eax, 399
    add eax, 8
    mov [esi+4], eax            ; radius 8..407
    inc ebx
    cmp ebx, 300
    jb .di_star
    xor ebx, ebx
.di_ball:
    mov esi, ebx
    imul esi, esi, 20
    add esi, balls
    mov eax, ebx
    imul eax, eax, 95
    add eax, 60
    mov [esi+0], eax
    mov eax, ebx
    imul eax, eax, 45
    add eax, 50
    mov [esi+4], eax
    mov eax, ebx
    shl eax, 2
    add eax, ball_vxs
    mov eax, [eax]
    mov [esi+8], eax
    mov eax, ebx
    shl eax, 2
    add eax, ball_vys
    mov eax, [eax]
    mov [esi+12], eax
    mov eax, ebx
    shl eax, 2
    add eax, ball_cols
    mov eax, [eax]
    mov [esi+16], eax
    inc ebx
    cmp ebx, 6
    jb .di_ball
    mov byte [demos_init], 1
.di_done:
    pop esi
    pop ebx
    ret

; demos_advance: step star/ball state
demos_advance:
    cmp byte [demos_scene], 0
    je .adv_stars
    cmp byte [demos_scene], 2
    je .adv_balls
    ret
.adv_stars:
    push ebx
    push esi
    xor ebx, ebx
.as:
    mov esi, ebx
    imul esi, esi, 8
    add esi, stars
    mov eax, [esi+4]            ; radius
    mov edx, eax
    shr edx, 3
    add edx, 2                  ; 30 Hz speed = (radius>>3)+2 (accelerates outward)
    add eax, edx
    cmp eax, 375
    jg .as_respawn
    mov [esi+4], eax
    jmp .as_next
.as_respawn:
    call lfsr_next
    and eax, 255
    mov [esi], eax              ; new angle
    mov dword [esi+4], 8        ; respawn near centre
.as_next:
    inc ebx
    cmp ebx, 300
    jb .as
    pop esi
    pop ebx
    ret
.adv_balls:
    push ebx
    push esi
    xor ebx, ebx
.ab:
    mov esi, ebx
    imul esi, esi, 20
    add esi, balls
    mov eax, [esi]
    add eax, [esi+8]
    mov [esi], eax
    mov eax, [esi+4]
    add eax, [esi+12]
    mov [esi+4], eax
    cmp dword [esi], 14
    jge .abx2
    mov dword [esi], 14
    neg dword [esi+8]
.abx2:
    cmp dword [esi], 626
    jle .aby1
    mov dword [esi], 626
    neg dword [esi+8]
.aby1:
    cmp dword [esi+4], 14
    jge .aby2
    mov dword [esi+4], 14
    neg dword [esi+12]
.aby2:
    cmp dword [esi+4], 354
    jle .abn
    mov dword [esi+4], 354
    neg dword [esi+12]
.abn:
    inc ebx
    cmp ebx, 6
    jb .ab
    pop esi
    pop ebx
    ret

; demos_render: scene + selector bar
demos_render:
    call demos_render_scene
    call demos_render_bar
    ret

demos_render_scene:
    cmp byte [demos_scene], 0
    je .rs0
    cmp byte [demos_scene], 1
    je .rs1
    cmp byte [demos_scene], 2
    je .rs2
    jmp .rs3
.rs0: call demos_render_stars
    ret
.rs1: call demos_render_plasma
    ret
.rs2: call demos_render_balls
    ret
.rs3: call demos_render_tunnel
    ret

; ---- starfield ----
demos_render_stars:
    push ebx
    push esi
    push edi
    fill_rect_call [pd_buf], PD_BW, PD_BH, 0, 0, DS_W, DS_H, 0x0005060F
    xor ebx, ebx
.rs:
    cmp ebx, 300
    jae .rs_done
    mov esi, ebx
    imul esi, esi, 8
    add esi, stars
    movzx eax, byte [esi]        ; angle 0..255
    mov edx, [esi+4]             ; radius
    ; sin_c = sine_u8[angle] - 128
    mov ecx, eax
    and ecx, 255
    movzx ecx, byte [sine_u8+ecx]
    sub ecx, 128
    mov [rs_sin], ecx
    ; cos_c = sine_u8[(angle+64) & 255] - 128
    mov ecx, eax
    add ecx, 64
    and ecx, 255
    movzx ecx, byte [sine_u8+ecx]
    sub ecx, 128
    mov [rs_cos], ecx
    ; sx = 320 + ((radius*cos_c) >> 7)
    mov eax, edx
    imul eax, [rs_cos]
    sar eax, 7
    add eax, 320
    cmp eax, 0
    jl .rs_next
    cmp eax, DS_W
    jge .rs_next
    mov [rs_sx], eax
    ; sy = 184 + ((radius*sin_c) >> 7)
    mov eax, edx
    imul eax, [rs_sin]
    sar eax, 7
    add eax, 184
    cmp eax, 0
    jl .rs_next
    cmp eax, DS_H
    jge .rs_next
    mov [rs_sy], eax
    ; size by radius (large radius = near viewer = big)
    mov dword [rs_size], 1
    cmp edx, 50
    jl .rs_col
    mov dword [rs_size], 2
    cmp edx, 180
    jl .rs_col
    mov dword [rs_size], 3
.rs_col:
    ; brightness by radius (near = bright white)
    mov dword [rs_col], 0x00475569
    cmp edx, 80
    jl .rs_draw
    mov dword [rs_col], 0x00BFDBFE
    cmp edx, 220
    jl .rs_draw
    mov dword [rs_col], 0x00FFFFFF
.rs_draw:
    ; clamp so the star square stays inside the scene
    mov eax, [rs_size]
    mov ecx, DS_W
    sub ecx, eax
    cmp dword [rs_sx], ecx
    jle .rs_cx
    mov [rs_sx], ecx
.rs_cx:
    mov ecx, DS_H
    sub ecx, eax
    cmp dword [rs_sy], ecx
    jle .rs_cy
    mov [rs_sy], ecx
.rs_cy:
    mov edx, [rs_sy]
    imul edx, PD_BW
    add edx, [rs_sx]
    shl edx, 2
    add edx, [pd_buf]
    mov eax, [rs_col]
    cmp dword [rs_size], 1
    jne .rs_big
    mov [edx], eax
    jmp .rs_next
.rs_big:
    cmp dword [rs_size], 2
    jne .rs_3x3
    mov [edx], eax
    mov [edx+4], eax
    mov [edx+PD_BW*4], eax
    mov [edx+PD_BW*4+4], eax
    jmp .rs_next
.rs_3x3:
    mov [edx], eax
    mov [edx+4], eax
    mov [edx+8], eax
    mov [edx+PD_BW*4], eax
    mov [edx+PD_BW*4+4], eax
    mov [edx+PD_BW*4+8], eax
    mov [edx+PD_BW*8], eax
    mov [edx+PD_BW*8+4], eax
    mov [edx+PD_BW*8+8], eax
.rs_next:
    inc ebx
    jmp .rs
.rs_done:
    pop edi
    pop esi
    pop ebx
    ret

; ---- plasma (quarter-res 160x92, 4x4 blocks) ----
; Table-driven: per frame two short sine strips are built once, then every
; cell is just s1[x] + s2[y] + s3[x+y] -> 768-entry colour LUT.  Runs at
; 30 Hz (every 2nd tick) which is plenty smooth and keeps the mouse fluid.
demos_render_plasma:
    push ebx
    push esi
    push edi
    push ebp
    mov eax, [frame_cnt]
    shr eax, 1
    mov [pd_t], eax            ; t in 30 Hz units
    ; s1x[x] = sine_u8[(x*8 + 2t) & 2047]
    mov edx, eax
    add edx, edx
    xor ecx, ecx
.pl_s1:
    mov eax, ecx
    shl eax, 3
    add eax, edx
    and eax, 2047
    movzx eax, byte [sine_u8+eax]
    mov [pl_s1x+ecx], al
    inc ecx
    cmp ecx, 160
    jb .pl_s1
    ; s3k[k] = sine_u8[(k*5 + 6t) & 2047], k = 0..255
    mov edx, [pd_t]
    imul edx, edx, 6
    xor ecx, ecx
.pl_s3:
    mov eax, ecx
    imul eax, eax, 5
    add eax, edx
    and eax, 2047
    movzx eax, byte [sine_u8+eax]
    mov [pl_s3k+ecx], al
    inc ecx
    cmp ecx, 256
    jb .pl_s3
    ; quarter rows
    mov dword [pd_qy], 0
.pl_qy:
    mov ebx, [pd_qy]
    cmp ebx, 92
    jae .pl_expand
    ; s2 = sine_u8[(qy*8 - 4t) & 2047]
    mov eax, ebx
    shl eax, 3
    mov edx, [pd_t]
    shl edx, 2
    sub eax, edx
    and eax, 2047
    movzx eax, byte [sine_u8+eax]
    mov edx, eax               ; edx = s2
    mov esi, pl_s3k
    add esi, ebx               ; &s3k[qy]
    mov edi, pd_qcolors
    xor ecx, ecx
.pl_qx:
    movzx eax, byte [pl_s1x+ecx]
    add eax, edx
    movzx ebp, byte [esi+ecx]
    add eax, ebp
    mov eax, [pl_lut+eax*4]
    mov [edi], eax
    add edi, 4
    inc ecx
    cmp ecx, 160
    jb .pl_qx
    call demos_expand_row
    inc dword [pd_qy]
    jmp .pl_qy
.pl_expand:
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

; demos_expand_row: expand pd_qcolors (160 dwords) into a 4-pixel-tall
;   band at quarter-row pd_qy in [pd_buf].  Preserves ebx/esi/edi/edx/ebp.
demos_expand_row:
    push ebx
    push esi
    push edi
    push edx
    mov eax, [pd_qy]
    imul eax, eax, 10240        ; qy * 4 rows * 640 px * 4 bytes
    add eax, [pd_buf]
    mov edi, eax
    mov esi, pd_qcolors
    mov ecx, 160
.exr_qx:
    mov eax, [esi]
    mov [edi], eax
    mov [edi+4], eax
    mov [edi+8], eax
    mov [edi+12], eax
    add edi, 16
    add esi, 4
    dec ecx
    jnz .exr_qx
    ; copy the row just written into the 3 rows below it
    mov esi, edi
    sub esi, PD_BW*4
    mov edx, 3
.exr_copy:
    push esi
    push edi
    mov ecx, PD_BW
    rep movsd
    pop edi
    pop esi
    add edi, PD_BW*4
    dec edx
    jnz .exr_copy
    pop edx
    pop edi
    pop esi
    pop ebx
    ret

; ---- tunnel: precomputed phase map + rotating rainbow wheel ----
demos_render_tunnel:
    push ebx
    push esi
    push edi
    mov edx, [frame_cnt]
    add edx, edx
    and edx, 255               ; colour rotation phase
    mov dword [pd_qy], 0
.tu_qy:
    mov ebx, [pd_qy]
    cmp ebx, 92
    jae .tu_expand
    mov esi, ebx
    imul esi, esi, 160
    add esi, tunnel_base
    mov edi, pd_qcolors
    xor ecx, ecx
.tu_qx:
    movzx eax, byte [esi+ecx]
    add eax, edx
    and eax, 255
    mov eax, [wheel32+eax*4]
    mov [edi], eax
    add edi, 4
    inc ecx
    cmp ecx, 160
    jb .tu_qx
    call demos_expand_row
    inc dword [pd_qy]
    jmp .tu_qy
.tu_expand:
    pop edi
    pop esi
    pop ebx
    ret

; ---- bouncing balls ----
demos_render_balls:
    push ebx
    push esi
    push edi
    fill_rect_call [pd_buf], PD_BW, PD_BH, 0, 0, DS_W, DS_H, 0x000A0A1A
    xor ebx, ebx
.rb:
    cmp ebx, 6
    jae .rb_done
    mov esi, ebx
    imul esi, esi, 20
    add esi, balls
    mov eax, [esi]
    mov [rb_bx], eax
    mov eax, [esi+4]
    mov [rb_by], eax
    mov eax, [esi+16]
    mov [rb_col], eax
    mov dword [rb_dy], -14
.rb_dy:
    mov eax, [rb_dy]
    cmp eax, 14
    jg .rb_dydone
    ; y = by + dy
    mov edx, [rb_by]
    add edx, eax
    cmp edx, 0
    jl .rb_dynext
    cmp edx, DS_H
    jge .rb_dynext
    ; hw = ball_hw[|dy|]
    mov ecx, eax
    sar ecx, 31
    xor eax, ecx
    sub eax, ecx
    mov ecx, [ball_hw + eax*4]
    ; x0 = bx - hw, x1 = bx + hw (inclusive), clipped
    mov edi, [rb_bx]
    sub edi, ecx
    mov eax, [rb_bx]
    add eax, ecx
    cmp edi, 0
    jge .rb_x0
    xor edi, edi
.rb_x0:
    cmp eax, DS_W-1
    jl .rb_x1
    mov eax, DS_W-1
.rb_x1:
    cmp edi, eax
    jg .rb_dynext
    sub eax, edi
    inc eax                    ; width
    ; ptr = pd_buf + (y*640 + x0)*4
    imul edx, PD_BW
    add edx, edi
    shl edx, 2
    add edx, [pd_buf]
    mov edi, edx
    mov ecx, eax
    mov eax, [rb_col]
    rep stosd
.rb_dynext:
    inc dword [rb_dy]
    jmp .rb_dy
.rb_dydone:
    ; glossy highlight 4x4 near the top-left
    mov eax, [rb_by]
    sub eax, 6
    mov edx, [rb_bx]
    sub edx, 6
    cmp eax, 0
    jl .rb_hi_done
    cmp eax, DS_H-4
    jge .rb_hi_done
    cmp edx, 0
    jl .rb_hi_done
    cmp edx, DS_W-4
    jge .rb_hi_done
    imul eax, PD_BW
    add eax, edx
    shl eax, 2
    add eax, [pd_buf]
    mov edi, eax
    mov eax, 0x00FFFFFF
    mov [edi], eax
    mov [edi+4], eax
    mov [edi+8], eax
    mov [edi+12], eax
    mov [edi+PD_BW*4], eax
    mov [edi+PD_BW*4+4], eax
    mov [edi+PD_BW*4+8], eax
    mov [edi+PD_BW*4+12], eax
    mov [edi+PD_BW*8], eax
    mov [edi+PD_BW*8+4], eax
    mov [edi+PD_BW*8+8], eax
    mov [edi+PD_BW*8+12], eax
    mov [edi+PD_BW*12], eax
    mov [edi+PD_BW*12+4], eax
    mov [edi+PD_BW*12+8], eax
    mov [edi+PD_BW*12+12], eax
.rb_hi_done:
    inc ebx
    jmp .rb
.rb_done:
    pop edi
    pop esi
    pop ebx
    ret

; ---- selector bar (4 scene buttons) ----
DRB_N   equ 4
DRB_W   equ 132
DRB_GAP equ 16
DRB_X0  equ 32
demos_render_bar:
    push ebx
    fill_rect_call [pd_buf], PD_BW, PD_BH, 0, DS_H, DS_W, 32, 0x000F172A
    xor ebx, ebx
.drb:
    cmp ebx, DRB_N
    jae .drb_done
    mov eax, ebx
    imul eax, eax, DRB_W + DRB_GAP
    add eax, DRB_X0
    mov [drb_bx], eax
    movzx ecx, byte [demos_scene]
    cmp ebx, ecx
    jne .drb_bg
    mov dword [drb_bgcol], 0x0038BDF8
    mov dword [drb_txcol], 0x000F172A
    jmp .drb_fill
.drb_bg:
    mov dword [drb_bgcol], 0x001E293B
    mov dword [drb_txcol], 0x00E5E7EB
.drb_fill:
    fill_rect_call [pd_buf], PD_BW, PD_BH, [drb_bx], DS_H + 4, DRB_W, 24, [drb_bgcol]
    mov eax, ebx
    shl eax, 2
    add eax, demo_btn_lbl
    mov eax, [eax]
    mov [drb_lbl], eax
    push eax
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, DRB_W
    sub ecx, eax
    sar ecx, 1
    add ecx, [drb_bx]
    mov [drb_tx], ecx
    draw_text_call font_ui, [pd_buf], PD_BW, PD_BH, [drb_tx], DS_H + 5, [drb_txcol], [drb_lbl]
    inc ebx
    jmp .drb
.drb_done:
    pop ebx
    ret

; app_demos_anim(buf,bw,bh): advance + render scene at 30 Hz (every 2nd
; tick) -> EAX=1 when redrawn, 0 when skipped.  A click forces a frame.
app_demos_anim:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+8]
    mov [pd_buf], eax
    cmp byte [demos_force], 0
    jne .ad_go
    test dword [frame_cnt], 1
    jz .ad_go
    xor eax, eax
    jmp .ad_ret
.ad_go:
    mov byte [demos_force], 0
    call demos_advance
    call demos_render_scene
    mov eax, 1
.ad_ret:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_demos_click(): scene button hit-test (4 buttons)
app_demos_click:
    cmp dword [click_ly], DS_H
    jl .adc_done
    mov eax, [click_lx]
    sub eax, DRB_X0
    jl .adc_done
    xor edx, edx
    mov ecx, DRB_W + DRB_GAP
    div ecx                     ; eax = button index, edx = offset in cell
    cmp eax, DRB_N
    jae .adc_done
    cmp edx, DRB_W
    jge .adc_done
    cmp al, [demos_scene]
    je .adc_done
    mov [demos_scene], al
    mov byte [demos_force], 1
    call demos_render_bar
.adc_done:
    ret

s_demo_stars:  db "STARS", 0
s_demo_plasma: db "PLASMA", 0
s_demo_balls:  db "BALLS", 0
s_demo_tunnel: db "TUNNEL", 0

; =====================================================================
;  MUSIC app - chiptune player (PIT ch2) + selectable playlist
; =====================================================================
MBW equ 640
MBH equ 400

MUS_SONGS    equ 4
MUS_LIST_X   equ 16
MUS_LIST_Y   equ 58
MUS_LIST_W   equ 608
MUS_ROW_STEP equ 52
MUS_ROW_H    equ 48

mus_on        db 0
mus_song      db 0
mus_pos       dw 0
mus_note_ctr  dw 0
cur_div       dw 0
m_buf         dd 0
mr_en   dd 0
mr_bgc  dd 0
mr_txc  dd 0
mr_lbl  dd 0
mr_lx   dd 0
mr_h    dd 0
mr_x    dd 0
mr_col  dd 0
mr_rowy dd 0
mr_sel  dd 0
mr_bg   dd 0
mr_fg   dd 0
mr_dfg  dd 0
mr_num  dd 0
mr_nstr dd 0
mr_ty   dd 0
mr_dy   dd 0
mr_ny   dd 0

; app_music(buf,bw,bh): initial render (auto-play from song 0)
app_music:
    push ebp
    mov ebp, esp
    mov byte [mus_on], 1
    mov byte [mus_song], 0
    mov word [mus_pos], 0
    mov word [mus_note_ctr], 0
    mov word [cur_div], 0
    mov eax, [ebp+8]
    mov [m_buf], eax
    call music_render
    pop ebp
    ret

; app_music_anim(buf,bw,bh): per-frame render (preserves ebx/esi/edi)
app_music_anim:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+8]
    mov [m_buf], eax
    call music_render
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_music_tick(): advance melody one frame (PIT ch2)
app_music_tick:
    push ebx
    push ecx
    push edx
    cmp byte [mus_on], 0
    jne .mt1
    call stop_speaker
    jmp .mt_done
.mt1:
    mov ax, [mus_note_ctr]
    test ax, ax
    jnz .mt_dec
    ; fetch next note from the selected song's loop
    movzx ebx, byte [mus_song]
    and ebx, MUS_SONGS - 1
    mov edx, [song_data + ebx*4]
    mov ecx, [song_lens + ebx*4]      ; loop length in bytes
    movzx eax, word [mus_pos]
    cmp eax, ecx
    jb .mt_got
    mov word [mus_pos], 0
    xor eax, eax
.mt_got:
    lea ebx, [edx + eax]              ; entry: dw divisor, db frames, db 0
    movzx eax, word [ebx]             ; divisor
    mov [cur_div], ax
    movzx ecx, byte [ebx+2]           ; length in 60 Hz frames
    mov [mus_note_ctr], cx
    add word [mus_pos], 4
    test eax, eax
    jz .mt_rest
    call set_pit                      ; EAX = divisor
    jmp .mt_done
.mt_rest:
    call stop_speaker
    jmp .mt_done
.mt_dec:
    dec word [mus_note_ctr]
.mt_done:
    pop edx
    pop ecx
    pop ebx
    ret

; app_music_click(): prev / play-pause / next buttons + playlist row hit-test
app_music_click:
    mov eax, [click_ly]
    cmp eax, 12
    jl .mc_list
    cmp eax, 42
    jge .mc_list
    mov eax, [click_lx]
    cmp eax, 424
    jl .mc_list
    cmp eax, 468
    jl .mc_prev
    cmp eax, 476
    jl .mc_done
    cmp eax, 576
    jl .mc_toggle
    cmp eax, 584
    jl .mc_done
    cmp eax, 628
    jl .mc_next
    jmp .mc_list
.mc_prev:
    movzx eax, byte [mus_song]
    dec eax
    and eax, MUS_SONGS-1
    jmp .mc_switch
.mc_next:
    movzx eax, byte [mus_song]
    inc eax
    and eax, MUS_SONGS-1
.mc_switch:
    mov [mus_song], al
    mov word [mus_pos], 0
    mov word [mus_note_ctr], 0
    mov word [cur_div], 0
    mov byte [mus_on], 1
    jmp .mc_done
.mc_toggle:
    cmp byte [mus_on], 0
    je .mc_on
    mov byte [mus_on], 0
    call stop_speaker
    jmp .mc_done
.mc_on:
    mov byte [mus_on], 1
    jmp .mc_done
.mc_list:
    mov eax, [click_lx]
    cmp eax, MUS_LIST_X
    jl .mc_done
    cmp eax, MUS_LIST_X + MUS_LIST_W
    jge .mc_done
    mov eax, [click_ly]
    cmp eax, MUS_LIST_Y
    jl .mc_done
    sub eax, MUS_LIST_Y
    xor edx, edx
    mov ecx, MUS_ROW_STEP
    div ecx                           ; eax = row, edx = offset in step
    cmp eax, MUS_SONGS
    jae .mc_done
    cmp edx, MUS_ROW_H
    jae .mc_done
    ; select this song and restart it from the first note
    mov [mus_song], al
    mov word [mus_pos], 0
    mov word [mus_note_ctr], 0
    mov word [cur_div], 0
    mov byte [mus_on], 1
.mc_done:
    ret

; music_render(): background + header + playlist (full render; on state changes)
music_render:
    push ebx
    fill_rect_call [m_buf], MBW, MBH, 0, 0, MBW, MBH, 0x001A1030
    ; title
    draw_text_call font_bold, [m_buf], MBW, MBH, 20, 10, 0x00F0ABFC, s_mu_title
    ; status text, right-aligned before the transport buttons
    cmp byte [mus_on], 0
    je .mr_stat_off
    mov dword [mr_fg], 0x00A7F3D0
    mov eax, s_mu_status_on
    jmp .mr_stat
.mr_stat_off:
    mov dword [mr_fg], 0x0094A3B8
    mov eax, s_mu_status_off
.mr_stat:
    mov [mr_lbl], eax
    push eax
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 412
    sub ecx, eax
    mov [mr_lx], ecx
    draw_text_call font_ui, [m_buf], MBW, MBH, [mr_lx], 14, [mr_fg], [mr_lbl]
    ; transport buttons: PREV (424..468), PLAY/PAUSE (476..576), NEXT (584..628)
    fill_rect_call [m_buf], MBW, MBH, 424, 12, 44, 30, 0x00334155
    push dword s_mu_prev
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, 44
    sub ecx, eax
    sar ecx, 1
    add ecx, 424
    mov [mr_lx], ecx
    draw_text_call font_bold, [m_buf], MBW, MBH, [mr_lx], 13, 0x00E5E7EB, s_mu_prev
    fill_rect_call [m_buf], MBW, MBH, 584, 12, 44, 30, 0x00334155
    push dword s_mu_next
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, 44
    sub ecx, eax
    sar ecx, 1
    add ecx, 584
    mov [mr_lx], ecx
    draw_text_call font_bold, [m_buf], MBW, MBH, [mr_lx], 13, 0x00E5E7EB, s_mu_next
    ; play/pause button (476..576)
    cmp byte [mus_on], 0
    je .mr_btnoff
    mov dword [mr_bgc], 0x00F0ABFC
    mov dword [mr_txc], 0x001A1030
    mov eax, s_mu_pause
    jmp .mr_btn
.mr_btnoff:
    mov dword [mr_bgc], 0x00334155
    mov dword [mr_txc], 0x00E5E7EB
    mov eax, s_mu_play
.mr_btn:
    mov [mr_lbl], eax
    fill_rect_call [m_buf], MBW, MBH, 476, 12, 100, 30, [mr_bgc]
    push dword [mr_lbl]
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 100
    sub ecx, eax
    sar ecx, 1
    add ecx, 476
    mov [mr_lx], ecx
    draw_text_call font_ui, [m_buf], MBW, MBH, [mr_lx], 17, [mr_txc], [mr_lbl]
    ; ---- playlist rows ----
    xor ebx, ebx
.mr_rows:
    cmp ebx, MUS_SONGS
    jae .mr_rows_done
    mov eax, ebx
    imul eax, eax, MUS_ROW_STEP
    add eax, MUS_LIST_Y
    mov [mr_rowy], eax
    xor ecx, ecx
    cmp bl, [mus_song]
    jne .mr_notsel
    mov ecx, 1
.mr_notsel:
    mov [mr_sel], ecx
    test ecx, ecx
    jz .mr_col_unsel
    mov dword [mr_bg], 0x003B2065
    mov dword [mr_fg], 0x00FFFFFF
    mov dword [mr_dfg], 0x00E9D5FF
    mov dword [mr_num], 0x00F0ABFC
    jmp .mr_fill
.mr_col_unsel:
    mov dword [mr_bg], 0x00231949
    mov dword [mr_fg], 0x00E9D5FF
    mov dword [mr_dfg], 0x008F7DC0
    mov dword [mr_num], 0x009381C9
.mr_fill:
    fill_rect_call [m_buf], MBW, MBH, MUS_LIST_X, [mr_rowy], MUS_LIST_W, MUS_ROW_H, [mr_bg]
    cmp dword [mr_sel], 0
    je .mr_nobar
    fill_rect_call [m_buf], MBW, MBH, MUS_LIST_X, [mr_rowy], 4, MUS_ROW_H, 0x00F0ABFC
.mr_nobar:
    mov eax, [mr_rowy]
    add eax, 9
    mov [mr_ny], eax
    mov eax, [mr_rowy]
    add eax, 2
    mov [mr_ty], eax
    mov eax, [mr_rowy]
    add eax, 24
    mov [mr_dy], eax
    ; index number
    mov eax, ebx
    shl eax, 2
    add eax, song_nums
    mov eax, [eax]
    mov [mr_nstr], eax
    draw_text_call font_bold, [m_buf], MBW, MBH, MUS_LIST_X + 22, [mr_ny], [mr_num], [mr_nstr]
    ; title
    mov eax, ebx
    shl eax, 2
    add eax, song_titles
    mov eax, [eax]
    mov [mr_lbl], eax
    draw_text_call font_bold, [m_buf], MBW, MBH, MUS_LIST_X + 52, [mr_ty], [mr_fg], [mr_lbl]
    ; description
    mov eax, ebx
    shl eax, 2
    add eax, song_descs
    mov eax, [eax]
    mov [mr_lbl], eax
    draw_text_call font_ui, [m_buf], MBW, MBH, MUS_LIST_X + 52, [mr_dy], [mr_dfg], [mr_lbl]
    inc ebx
    jmp .mr_rows
.mr_rows_done:
    call music_render_bars
    pop ebx
    ret

; app_music_anim_bars(buf,bw,bh): fast per-tick redraw of the visualiser only
app_music_anim_bars:
    push ebp
    mov ebp, esp
    mov eax, [ebp+8]
    mov [m_buf], eax
    call music_render_bars
    pop ebp
    ret

; music_render_bars(): clear the visualiser strip (y 276..400) and draw 32 bars
music_render_bars:
    push ebx
    fill_rect_call [m_buf], MBW, MBH, 0, MUS_BARS_Y, MBW, MUS_BARS_H, 0x001A1030
    ; energy from current note divisor
    mov eax, [mus_on]
    test eax, eax
    jz .mrb_lo
    movzx eax, word [cur_div]
    test eax, eax
    jz .mrb_lo
    mov edx, 3000
    sub edx, eax
    shr edx, 3
    cmp edx, 250
    jle .mrb_en
    mov edx, 250
    jmp .mrb_en
.mrb_lo:
    mov edx, 18
.mrb_en:
    mov [mr_en], edx
    xor ebx, ebx
.mr_bar:
    cmp ebx, 32
    jae .mr_bdone
    mov eax, [frame_cnt]
    imul eax, eax, 5
    mov edx, ebx
    imul edx, edx, 73
    add eax, edx
    and eax, 2047
    movzx eax, byte [sine_u8 + eax]
    sub eax, 128
    mov edx, eax
    sar edx, 31
    xor eax, edx
    sub eax, edx                      ; v = |sine - 128|
    mov edx, eax
    imul edx, [mr_en]
    shr edx, 8
    add edx, 6
    cmp edx, 88
    jle .mr_hh
    mov edx, 88
.mr_hh:
    mov [mr_h], edx
    mov eax, ebx
    imul eax, eax, 9
    mov edx, [frame_cnt]
    add edx, edx
    add edx, [frame_cnt]
    add eax, edx
    and eax, 255
    shl eax, 2
    add eax, wheel32
    mov eax, [eax]
    mov [mr_col], eax
    mov eax, ebx
    imul eax, eax, 19
    add eax, 17
    mov [mr_x], eax
    mov eax, 386
    sub eax, [mr_h]
    fill_rect_call [m_buf], MBW, MBH, [mr_x], eax, 16, [mr_h], [mr_col]
    inc ebx
    jmp .mr_bar
.mr_bdone:
    pop ebx
    ret

s_mu_prev:       db "|<", 0
s_mu_next:       db ">|", 0
s_mu_play:       db "PLAY", 0
s_mu_pause:      db "PAUSE", 0
s_mu_status_on:  db "Playing", 0
s_mu_status_off: db "Paused", 0

song_titles: dd s_song0_t, s_song1_t, s_song2_t, s_song3_t
song_descs:  dd s_song0_d, s_song1_d, s_song2_d, s_song3_d
song_nums:   dd s_sn1, s_sn2, s_sn3, s_sn4
song_data:   dd m0_data, m1_data, m2_data, m3_data
song_lens:   dd m0_end - m0_data, m1_end - m1_data, m2_end - m2_data, m3_end - m3_data

s_song0_t: db "Sunrise", 0
s_song0_d: db "Cheerful C major chiptune", 0
s_song1_t: db "Moonlight", 0
s_song1_d: db "Slow A minor lullaby", 0
s_song2_t: db "Neon Drive", 0
s_song2_d: db "Fast E minor arpeggio", 0
s_song3_t: db "Lullaby", 0
s_song3_d: db "Gentle waltz in C major", 0
s_sn1: db "1", 0
s_sn2: db "2", 0
s_sn3: db "3", 0
s_sn4: db "4", 0

; Melody entry: dw PIT divisor (0 = rest), db length in 60 Hz frames, db 0.
%macro NOTE 2
    dw %1
    db %2, 0
%endmacro

; --- Song 1: Sunrise (C major, bright) ---
m0_data:
    NOTE 2281, 6      ; C5
    NOTE 1810, 6      ; E5
    NOTE 1522, 6      ; G5
    NOTE 1140, 6      ; C6
    NOTE 905, 12      ; E6
    NOTE 1140, 6
    NOTE 1522, 6
    NOTE 2712, 6      ; A4
    NOTE 2281, 6
    NOTE 1810, 6
    NOTE 1356, 6      ; A5
    NOTE 1140, 12
    NOTE 1356, 6
    NOTE 0, 6
    NOTE 1709, 6      ; F5
    NOTE 1356, 6
    NOTE 1140, 6
    NOTE 854, 6       ; F6? (actually G#6-ish) keep cheerful
    NOTE 1140, 12
    NOTE 1356, 6
    NOTE 1709, 6
    NOTE 3044, 6      ; G4
    NOTE 2415, 6      ; B4
    NOTE 2033, 6      ; D5
    NOTE 1522, 6      ; G5
    NOTE 2033, 12
    NOTE 2415, 6
    NOTE 3044, 6
    NOTE 2281, 6
    NOTE 1810, 6
    NOTE 1522, 6
    NOTE 1140, 6
    NOTE 905, 12
    NOTE 1140, 6
    NOTE 1522, 6
    NOTE 2712, 6
    NOTE 2281, 6
    NOTE 1810, 6
    NOTE 1356, 6
    NOTE 1140, 12
    NOTE 1356, 6
    NOTE 0, 6
    NOTE 1709, 6
    NOTE 1356, 6
    NOTE 1140, 6
    NOTE 854, 6
    NOTE 1140, 12
    NOTE 1356, 6
    NOTE 1709, 6
    NOTE 3044, 6
    NOTE 2415, 6
    NOTE 2033, 6
    NOTE 1522, 6
    NOTE 2033, 6
    NOTE 2415, 6
    NOTE 2281, 12
m0_end:

; --- Song 2: Moonlight (A minor, slow) ---
m1_data:
    NOTE 2712, 12     ; A4
    NOTE 2281, 12     ; C5
    NOTE 1810, 12     ; E5
    NOTE 2033, 12     ; D5
    NOTE 2281, 12     ; C5
    NOTE 2415, 12     ; B4
    NOTE 2712, 24     ; A4
    NOTE 0, 12
    NOTE 3619, 12     ; E4? (actually ~A4 lower) warm
    NOTE 2712, 12
    NOTE 2281, 12
    NOTE 1810, 12
    NOTE 1522, 12     ; G5
    NOTE 1709, 12     ; F5
    NOTE 1810, 12     ; E5
    NOTE 2712, 24     ; A4
    NOTE 0, 12
m1_end:

; --- Song 3: Neon Drive (fast arpeggio) ---
m2_data:
    NOTE 1810, 6      ; E5
    NOTE 1208, 6      ; B5
    NOTE 905, 6       ; E6
    NOTE 1208, 6
    NOTE 2033, 6      ; D5
    NOTE 1356, 6      ; A5
    NOTE 1016, 6      ; D6
    NOTE 1356, 6
    NOTE 2281, 6      ; C5
    NOTE 1522, 6      ; G5
    NOTE 1140, 6      ; C6
    NOTE 1522, 6
    NOTE 2415, 6      ; B4
    NOTE 1522, 6
    NOTE 1208, 6      ; B5
    NOTE 1522, 6
    NOTE 1810, 6
    NOTE 1208, 6
    NOTE 905, 6
    NOTE 1208, 6
    NOTE 2033, 6
    NOTE 1356, 6
    NOTE 1016, 6
    NOTE 1356, 6
    NOTE 2281, 6
    NOTE 1522, 6
    NOTE 1140, 6
    NOTE 1522, 6
    NOTE 2415, 6
    NOTE 1522, 6
    NOTE 1208, 6
    NOTE 905, 6
m2_end:

; --- Song 4: Lullaby (gentle, slow) ---
m3_data:
    NOTE 2281, 18     ; C5
    NOTE 1810, 12     ; E5
    NOTE 1522, 12     ; G5
    NOTE 1810, 18     ; E5
    NOTE 1709, 12     ; F5
    NOTE 2033, 12     ; D5
    NOTE 2281, 24     ; C5
    NOTE 0, 12
    NOTE 2712, 12     ; A4
    NOTE 2281, 12     ; C5
    NOTE 1709, 12     ; F5
    NOTE 1810, 18     ; E5
    NOTE 2033, 12     ; D5
    NOTE 3044, 12     ; G4
    NOTE 2281, 30     ; C5
    NOTE 0, 12
m3_end:

; =====================================================================
;  TERMINAL app - text grid (60x20), command line, command execution
; =====================================================================
TERM_COLS   equ 60
TERM_ROWS   equ 20
TERM_LINE_H equ 17
TERM_X      equ 20
TERM_Y      equ 10

term_ready     db 0
term_do_reboot db 0
term_open_app   db 0              ; deferred app launch: app_id+1 (0 = none), opened by handle_keys after the key pass
term_row       dw 0
term_col       dw 0
term_inlen     db 0
term_cmd       times 64 db 0
term_orig      times 64 db 0
te_orig        dd 0
term_tmp       times 16 db 0
term_grid      times TERM_ROWS*64 db 0
tm_buf         dd 0
tm_bw          dd 0
tm_bh          dd 0
tm_y           dd 0
tm_str         dd 0

s_term_prompt:  db "demoos> ", 0
s_term_prompt7: db "demoos>", 0
s_tm_banner1:   db "DemoOS Terminal 2.2", 0
s_tm_banner2:   db "Type 'help' to see the available commands.", 0
s_tm_blank:     db 0

s_cmd_echo:   db "echo"
s_cmd_help:   db "help", 0
s_cmd_clear:  db "clear", 0
s_cmd_date:   db "date", 0
s_cmd_time:   db "time", 0
s_cmd_ver:    db "ver", 0
s_cmd_ls:     db "ls", 0
s_cmd_whoami: db "whoami", 0
s_cmd_uptime: db "uptime", 0
s_cmd_reboot: db "reboot", 0
s_cmd_paint:  db "paint", 0
s_cmd_music:  db "music", 0
s_cmd_demos:  db "demos", 0
s_cmd_calc:   db "calc", 0
s_cmd_cal:    db "cal", 0
s_cmd_sett:   db "settings", 0
s_cmd_about:  db "about", 0
s_cmd_snake:  db "snake", 0
s_cmd_tmgr:   db "tmgr", 0

s_tm_help:
    db "Available commands:", 10
    db "  help       show this help", 10
    db "  clear      clear the screen", 10
    db "  echo TEXT  print TEXT", 10
    db "  date       show the current date", 10
    db "  time       show the current time", 10
    db "  ver        show system version", 10
    db "  ls         list installed apps", 10
    db "  whoami     show the current user", 10
    db "  uptime     show seconds since boot", 10
    db "  reboot     restart the desktop", 10
    db "Open an app by name: paint, music, demos,", 10
    db "calc, cal, settings, about, snake, tmgr", 10, 0
s_tm_unk:   db "Unknown command: ", 0
s_tm_unk2:  db "Type 'help' for the list of commands.", 0
s_tm_ver1:  db "DemoOS 2.2 - 32-bit x86, NASM", 0
s_tm_ver2:  db "Display 1280x800x32 VBE - PS/2 mouse + keyboard", 0
s_tm_ls:    db "Terminal   Paint   Music   Demos", 0
s_tm_ls2:   db "Calculator   Calendar   Settings   About", 0
s_tm_ls3:   db "Snake   Task Manager", 0
s_tm_who:   db "user", 0
s_tm_up1:   db "Uptime: ", 0
s_tm_up2:   db " s (", 0
s_tm_up3:   db " ticks @ 60 Hz)", 0
s_tm_reboot: db "Restarting DemoOS...", 0

term_clear_grid:
    push eax
    push ecx
    push edi
    mov edi, term_grid
    mov ecx, (TERM_ROWS*64)/4
    xor eax, eax
    rep stosd
    mov word [term_row], 0
    mov word [term_col], 0
    mov byte [term_inlen], 0
    pop edi
    pop ecx
    pop eax
    ret

term_reset:
    call term_clear_grid
    mov byte [term_ready], 0
    mov byte [term_do_reboot], 0
    ret

term_prompt:
    push eax
    push ecx
    push esi
    push edi
    cmp word [term_col], 0        ; never overwrite a partial last line
    je .tpr_row
    call term_newline
.tpr_row:
    movzx eax, word [term_row]
    shl eax, 6
    mov edi, term_grid
    add edi, eax
    push edi
    mov ecx, 64
    xor eax, eax
    rep stosb
    pop edi
    mov esi, s_term_prompt
    mov ecx, 8
    rep movsb
    mov byte [term_inlen], 8
    mov word [term_col], 8
    pop edi
    pop esi
    pop ecx
    pop eax
    ret

term_scroll:
    push eax
    push ecx
    push esi
    push edi
    mov esi, term_grid + 64
    mov edi, term_grid
    mov ecx, ((TERM_ROWS-1)*64)/4
    rep movsd
    mov ecx, 16
    xor eax, eax
    rep stosd
    dec word [term_row]
    pop edi
    pop esi
    pop ecx
    pop eax
    ret

term_newline:
    push eax
    push ecx
    push edi
    mov word [term_col], 0
    inc word [term_row]
    cmp word [term_row], TERM_ROWS
    jb .tn_ok
    call term_scroll
.tn_ok:
    pop edi
    pop ecx
    pop eax
    ret

; term_putc: AL = character (10 = newline, wraps at TERM_COLS)
term_putc:
    push eax
    push ecx
    push edx
    push edi
    cmp al, 10
    jne .tp_char
    call term_newline
    jmp .tp_done
.tp_char:
    movzx ecx, byte [term_col]
    cmp ecx, TERM_COLS
    jb .tp_store
    call term_newline
    xor ecx, ecx
.tp_store:
    movzx edx, word [term_row]
    shl edx, 6
    mov edi, term_grid
    add edi, edx
    mov [edi + ecx], al
    inc ecx
    mov [term_col], cx
    cmp ecx, TERM_COLS
    jb .tp_done
    call term_newline
.tp_done:
    pop edi
    pop edx
    pop ecx
    pop eax
    ret

; term_puts: ESI = zero-terminated string
term_puts:
    push eax
    push esi
.tps_lp:
    lodsb
    test al, al
    jz .tps_done
    call term_putc
    jmp .tps_lp
.tps_done:
    pop esi
    pop eax
    ret

; term_line: ESI = string, printed followed by a newline
term_line:
    call term_puts
    mov al, 10
    call term_putc
    ret

; term_putdec: EAX = unsigned decimal
term_putdec:
    push eax
    push ebx
    push ecx
    push edx
    push edi
    mov ebx, 10
    mov edi, term_tmp + 15
    mov byte [edi], 0
    test eax, eax
    jnz .tpd_lp
    dec edi
    mov byte [edi], '0'
    jmp .tpd_out
.tpd_lp:
    test eax, eax
    jz .tpd_out
    xor edx, edx
    div ebx
    add dl, '0'
    dec edi
    mov [edi], dl
    jmp .tpd_lp
.tpd_out:
    mov esi, edi
    call term_puts
    pop edi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

term_boot:
    call term_clear_grid
    mov esi, s_tm_banner1
    call term_line
    mov esi, s_tm_banner2
    call term_line
    mov esi, s_tm_blank
    call term_line
    call term_prompt
    ret

%macro TEXACT 3
    mov esi, ebx
    mov edi, %2
    mov ecx, %3
    repe cmpsb
    jne %%no
    mov al, [ebx + %3]
    test al, al
    jz %1
    cmp al, ' '
    je %1
%%no:
%endmacro

; term_exec: EDI = command line (lowercase in term_cmd)
term_exec:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov esi, term_cmd
.tx_skip:
    cmp byte [esi], ' '
    jne .tx_s
    inc esi
    jmp .tx_skip
.tx_s:
    cmp byte [esi], 0
    je .tx_done
    mov ebx, esi
    mov eax, ebx
    sub eax, term_cmd
    add eax, term_orig
    mov [te_orig], eax
    ; "echo" command (bare or followed by text)
    mov esi, ebx
    mov edi, s_cmd_echo
    mov ecx, 4
    repe cmpsb
    jne .tx_cmds
    mov al, [ebx + 4]
    test al, al
    jz .tx_echo_blank
    cmp al, ' '
    je .tx_echo
.tx_cmds:
    TEXACT .tx_help, s_cmd_help, 4
    TEXACT .tx_clear, s_cmd_clear, 5
    TEXACT .tx_date, s_cmd_date, 4
    TEXACT .tx_time, s_cmd_time, 4
    TEXACT .tx_ver, s_cmd_ver, 3
    TEXACT .tx_ls, s_cmd_ls, 2
    TEXACT .tx_whoami, s_cmd_whoami, 6
    TEXACT .tx_uptime, s_cmd_uptime, 6
    TEXACT .tx_reboot, s_cmd_reboot, 6
    TEXACT .tx_paint, s_cmd_paint, 5
    TEXACT .tx_music, s_cmd_music, 5
    TEXACT .tx_demos, s_cmd_demos, 5
    TEXACT .tx_calc, s_cmd_calc, 4
    TEXACT .tx_cal, s_cmd_cal, 3
    TEXACT .tx_sett, s_cmd_sett, 8
    TEXACT .tx_about, s_cmd_about, 5
    TEXACT .tx_snake, s_cmd_snake, 5
    TEXACT .tx_tmgr, s_cmd_tmgr, 4
    ; unknown command
    mov esi, s_tm_unk
    call term_puts
    mov esi, [te_orig]
    call term_puts
    mov al, 10
    call term_putc
    mov esi, s_tm_unk2
    call term_line
    jmp .tx_done
.tx_echo_blank:
    mov esi, s_tm_blank
    call term_line
    jmp .tx_done
.tx_echo:
    mov esi, [te_orig]
    add esi, 5
    call term_line
    jmp .tx_done
.tx_help:
    mov esi, s_tm_help
    call term_puts
    jmp .tx_done
.tx_clear:
    call term_clear_grid
    jmp .tx_done
.tx_date:
    mov esi, datebuf
    call term_line
    jmp .tx_done
.tx_time:
    mov edi, term_tmp
    mov esi, clkbuf
    mov ecx, 5
    rep movsb
    mov byte [edi], ':'
    inc edi
    mov esi, sec_buf
    mov ecx, 2
    rep movsb
    mov byte [edi], 0
    mov esi, term_tmp
    call term_line
    jmp .tx_done
.tx_ver:
    mov esi, s_tm_ver1
    call term_line
    mov esi, s_tm_ver2
    call term_line
    jmp .tx_done
.tx_ls:
    mov esi, s_tm_ls
    call term_line
    mov esi, s_tm_ls2
    call term_line
    mov esi, s_tm_ls3
    call term_line
    jmp .tx_done
.tx_whoami:
    mov esi, s_tm_who
    call term_line
    jmp .tx_done
.tx_uptime:
    mov esi, s_tm_up1
    call term_puts
    mov eax, [ticks]
    xor edx, edx
    mov ecx, 60
    div ecx
    call term_putdec
    mov esi, s_tm_up2
    call term_puts
    mov eax, [ticks]
    call term_putdec
    mov esi, s_tm_up3
    call term_line
    jmp .tx_done
.tx_reboot:
    mov esi, s_tm_reboot
    call term_line
    mov byte [term_do_reboot], 1
    jmp .tx_done
.tx_paint:
    mov byte [term_open_app], APP_PAINT + 1
    jmp .tx_done
.tx_music:
    mov byte [term_open_app], APP_MUSIC + 1
    jmp .tx_done
.tx_demos:
    mov byte [term_open_app], APP_DEMOS + 1
    jmp .tx_done
.tx_calc:
    mov byte [term_open_app], APP_CALC + 1
    jmp .tx_done
.tx_cal:
    mov byte [term_open_app], APP_CAL + 1
    jmp .tx_done
.tx_sett:
    mov byte [term_open_app], APP_SETTINGS + 1
    jmp .tx_done
.tx_about:
    mov byte [term_open_app], APP_ABOUT + 1
    jmp .tx_done
.tx_snake:
    mov byte [term_open_app], APP_SNAKE + 1
    jmp .tx_done
.tx_tmgr:
    mov byte [term_open_app], APP_TMGR + 1
    jmp .tx_done
.tx_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_term_key: EAX = key code from kbd_next_key
app_term_key:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov ebx, eax
    cmp ebx, 8
    je .tk_bs
    cmp ebx, 10
    je .tk_enter
    cmp ebx, 32
    jb .tk_done
    cmp ebx, 126
    ja .tk_done
    ; printable: append to the command line
    movzx eax, byte [term_inlen]
    cmp eax, 51
    jae .tk_done
    movzx edx, word [term_row]
    shl edx, 6
    mov edi, term_grid
    add edi, edx
    add edi, eax
    mov [edi], bl
    mov byte [edi + 1], 0
    inc byte [term_inlen]
    jmp .tk_done
.tk_bs:
    movzx eax, byte [term_inlen]
    cmp eax, 8
    jbe .tk_done
    dec eax
    mov byte [term_inlen], al
    movzx edx, word [term_row]
    shl edx, 6
    mov edi, term_grid
    add edi, edx
    add edi, eax
    mov byte [edi], 0
    jmp .tk_done
.tk_enter:
    ; copy command text (after "demoos> ") to term_cmd, lowercased
    movzx ecx, byte [term_inlen]
    sub ecx, 8
    movzx edx, word [term_row]
    shl edx, 6
    mov esi, term_grid
    add esi, edx
    add esi, 8
    mov edi, term_cmd
.tk_cp:
    test ecx, ecx
    jz .tk_cpd
    mov al, [esi]
    inc esi
    cmp al, 'A'
    jb .tk_nolow
    cmp al, 'Z'
    ja .tk_nolow
    add al, 32
.tk_nolow:
    stosb
    dec ecx
    jmp .tk_cp
.tk_cpd:
    mov byte [edi], 0
    ; keep the original-case text too (used by echo / unknown command)
    movzx ecx, byte [term_inlen]
    sub ecx, 8
    movzx edx, word [term_row]
    shl edx, 6
    mov esi, term_grid
    add esi, edx
    add esi, 8
    mov edi, term_orig
.tk_ocp:
    test ecx, ecx
    jz .tk_ocpd
    mov al, [esi]
    inc esi
    stosb
    dec ecx
    jmp .tk_ocp
.tk_ocpd:
    mov byte [edi], 0
    call term_newline
    call term_exec
    cmp byte [term_do_reboot], 0
    jne .tk_done
    call term_prompt
.tk_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_term(buf, bw, bh)
app_term:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp byte [term_ready], 0
    jne .t_ready
    call term_boot
    mov byte [term_ready], 1
.t_ready:
    mov eax, [ebp+8]
    mov [tm_buf], eax
    mov eax, [ebp+12]
    mov [tm_bw], eax
    mov eax, [ebp+16]
    mov [tm_bh], eax
    fill_rect_call [tm_buf], [tm_bw], [tm_bh], 0, 0, [tm_bw], [tm_bh], 0x000A1020
    xor ebx, ebx
.t_row:
    cmp ebx, TERM_ROWS
    jae .t_rows_done
    mov eax, ebx
    shl eax, 6
    mov esi, term_grid
    add esi, eax
    cmp byte [esi], 0
    je .t_next
    mov eax, ebx
    imul eax, eax, TERM_LINE_H
    add eax, TERM_Y
    mov [tm_y], eax
    ; prompt rows ("demoos> ") get a green prompt + light command text
    cmp dword [esi], 0x6F6D6564
    jne .t_plain
    cmp word [esi+4], 0x736F
    jne .t_plain
    cmp byte [esi+6], '>'
    jne .t_plain
    cmp byte [esi+7], ' '
    jne .t_plain
    draw_text_call font_mono, [tm_buf], [tm_bw], [tm_bh], TERM_X, [tm_y], 0x00A7F3D0, s_term_prompt7
    add esi, 7
    mov [tm_str], esi
    draw_text_call font_mono, [tm_buf], [tm_bw], [tm_bh], TERM_X + 70, [tm_y], 0x00F1F5F9, [tm_str]
    jmp .t_next
.t_plain:
    mov [tm_str], esi
    draw_text_call font_mono, [tm_buf], [tm_bw], [tm_bh], TERM_X, [tm_y], 0x00D7E3F4, [tm_str]
.t_next:
    inc ebx
    jmp .t_row
.t_rows_done:
    ; input caret after the typed text
    movzx eax, word [term_row]
    imul eax, eax, TERM_LINE_H
    add eax, TERM_Y
    movzx ecx, byte [term_inlen]
    imul ecx, ecx, 10
    add ecx, TERM_X
    fill_rect_call [tm_buf], [tm_bw], [tm_bh], ecx, eax, 2, 15, 0x007DD3FC
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; =====================================================================
;  SETTINGS app - wallpaper, desktop clock, animations
; =====================================================================
SET_ROW_Y0   equ 84
SET_ROW_STEP equ 80
SET_CHIP_H   equ 44

st_buf  dd 0
st_bw   dd 0
st_bh   dd 0
sc_x    dd 0
sc_y    dd 0
sc_w    dd 0
sc_lbl  dd 0
sc_sel  dd 0
sc_bg   dd 0
sc_fg   dd 0
sc_font dd 0
sc_tx   dd 0
sc_ty   dd 0

s_set_title: db "Settings", 0
s_set_sub:   db "Personalise your desktop", 0
s_set_wall:  db "Wallpaper", 0
s_set_clock: db "Desktop clock", 0
s_set_anim:  db "Animations", 0
s_wall_mid:  db "Midnight", 0
s_wall_oce:  db "Ocean", 0
s_wall_sun:  db "Sunset", 0
s_wall_aur:  db "Aurora", 0
s_set_on:    db "On", 0
s_set_off:   db "Off", 0
s_set_hint:  db "Click an option, or use Up/Down to select and Left/Right to change.", 0
s_set_hint2: db "Changes apply immediately.", 0

; set_chip(x, y, w, label, sel)  cdecl
set_chip:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+8]
    mov [sc_x], eax
    mov eax, [ebp+12]
    mov [sc_y], eax
    mov eax, [ebp+16]
    mov [sc_w], eax
    mov eax, [ebp+20]
    mov [sc_lbl], eax
    mov eax, [ebp+24]
    mov [sc_sel], eax
    cmp dword [sc_sel], 0
    je .sc_off
    mov dword [sc_bg], 0x007DD3FC
    mov dword [sc_fg], 0x000F172A
    mov dword [sc_font], font_bold
    jmp .sc_draw
.sc_off:
    mov dword [sc_bg], 0x001E293B
    mov dword [sc_fg], 0x00C7D2E4
    mov dword [sc_font], font_ui
.sc_draw:
    fill_rect_call [st_buf], [st_bw], [st_bh], [sc_x], [sc_y], [sc_w], SET_CHIP_H, [sc_bg]
    push dword [sc_lbl]
    push dword [sc_font]
    call text_width
    add esp, 8
    mov ecx, [sc_w]
    sub ecx, eax
    sar ecx, 1
    add ecx, [sc_x]
    mov [sc_tx], ecx
    mov eax, [sc_y]
    add eax, 10
    mov [sc_ty], eax
    draw_text_call [sc_font], [st_buf], [st_bw], [st_bh], [sc_tx], [sc_ty], [sc_fg], [sc_lbl]
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; set_label(y, label, selected)
set_label:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+8]
    mov [sc_y], eax
    mov eax, [ebp+12]
    mov [sc_lbl], eax
    mov eax, [ebp+16]
    mov [sc_sel], eax
    cmp dword [sc_sel], 0
    je .sl_unsel
    mov dword [sc_fg], 0x00FFFFFF
    fill_rect_call [st_buf], [st_bw], [st_bh], 18, [sc_y], 3, 22, 0x007DD3FC
    jmp .sl_txt
.sl_unsel:
    mov dword [sc_fg], 0x00A9B7CC
    fill_rect_call [st_buf], [st_bw], [st_bh], 18, [sc_y], 3, 22, 0x001D2A44
.sl_txt:
    mov eax, [sc_y]
    add eax, 11
    mov [sc_ty], eax
    draw_text_call font_ui, [st_buf], [st_bw], [st_bh], 34, [sc_ty], [sc_fg], [sc_lbl]
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_settings(buf, bw, bh)
app_settings:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+8]
    mov [st_buf], eax
    mov eax, [ebp+12]
    mov [st_bw], eax
    mov eax, [ebp+16]
    mov [st_bh], eax
    fill_rect_call [st_buf], [st_bw], [st_bh], 0, 0, [st_bw], [st_bh], 0x000F172A
    draw_text_call font_bold, [st_buf], [st_bw], [st_bh], 28, 16, 0x007DD3FC, s_set_title
    draw_text_call font_ui, [st_buf], [st_bw], [st_bh], 28, 42, 0x008A9BB5, s_set_sub
    ; ---- row 0: wallpaper ----
    xor eax, eax
    cmp dword [settings_sel], 0
    jne .s_l0
    inc eax
.s_l0:
    push eax
    push dword s_set_wall
    push dword SET_ROW_Y0 + 10
    call set_label
    add esp, 12
    xor esi, esi
    cmp dword [g_wall], 0
    jne .s_w0
    inc esi
.s_w0:
    push esi
    push dword s_wall_mid
    push dword 112               ; chip width
    push dword SET_ROW_Y0
    push dword 124               ; chip x (clear of the "Wallpaper" label)
    call set_chip
    add esp, 20
    xor esi, esi
    cmp dword [g_wall], 1
    jne .s_w1
    inc esi
.s_w1:
    push esi
    push dword s_wall_oce
    push dword 88
    push dword SET_ROW_Y0
    push dword 244
    call set_chip
    add esp, 20
    xor esi, esi
    cmp dword [g_wall], 2
    jne .s_w2
    inc esi
.s_w2:
    push esi
    push dword s_wall_sun
    push dword 88
    push dword SET_ROW_Y0
    push dword 340
    call set_chip
    add esp, 20
    xor esi, esi
    cmp dword [g_wall], 3
    jne .s_w3
    inc esi
.s_w3:
    push esi
    push dword s_wall_aur
    push dword 88
    push dword SET_ROW_Y0
    push dword 436
    call set_chip
    add esp, 20
    fill_rect_call [st_buf], [st_bw], [st_bh], 28, SET_ROW_Y0 + 62, 584, 1, 0x00243450
    ; ---- row 1: desktop clock ----
    xor eax, eax
    cmp dword [settings_sel], 1
    jne .s_l1
    inc eax
.s_l1:
    push eax
    push dword s_set_clock
    push dword SET_ROW_Y0 + SET_ROW_STEP + 10
    call set_label
    add esp, 12
    xor esi, esi
    cmp byte [g_show_dclk], 0
    je .s_c1
    inc esi
.s_c1:
    push esi
    push dword s_set_on
    push dword 84
    push dword SET_ROW_Y0 + SET_ROW_STEP
    push dword 228
    call set_chip
    add esp, 20
    xor esi, esi
    cmp byte [g_show_dclk], 0
    jne .s_c2
    inc esi
.s_c2:
    push esi
    push dword s_set_off
    push dword 84
    push dword SET_ROW_Y0 + SET_ROW_STEP
    push dword 320
    call set_chip
    add esp, 20
    fill_rect_call [st_buf], [st_bw], [st_bh], 28, SET_ROW_Y0 + SET_ROW_STEP + 62, 584, 1, 0x00243450
    ; ---- row 2: animations ----
    xor eax, eax
    cmp dword [settings_sel], 2
    jne .s_l2
    inc eax
.s_l2:
    push eax
    push dword s_set_anim
    push dword SET_ROW_Y0 + SET_ROW_STEP*2 + 10
    call set_label
    add esp, 12
    xor esi, esi
    cmp byte [g_anim], 0
    je .s_a1
    inc esi
.s_a1:
    push esi
    push dword s_set_on
    push dword 84
    push dword SET_ROW_Y0 + SET_ROW_STEP*2
    push dword 228
    call set_chip
    add esp, 20
    xor esi, esi
    cmp byte [g_anim], 0
    jne .s_a2
    inc esi
.s_a2:
    push esi
    push dword s_set_off
    push dword 84
    push dword SET_ROW_Y0 + SET_ROW_STEP*2
    push dword 320
    call set_chip
    add esp, 20
    fill_rect_call [st_buf], [st_bw], [st_bh], 28, SET_ROW_Y0 + SET_ROW_STEP*2 + 62, 584, 1, 0x00243450
    ; ---- hints ----
    draw_text_call font_ui, [st_buf], [st_bw], [st_bh], 32, 334, 0x007C8BA3, s_set_hint
    draw_text_call font_ui, [st_buf], [st_bw], [st_bh], 32, 360, 0x007C8BA3, s_set_hint2
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; apply_wallpaper: rebuild BG layer for the selected theme + full repaint
apply_wallpaper:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    call gen_wallpaper
    ; NOTE: do NOT call draw_desktop_icons here: desktop icons are drawn
    ; dynamically by the compositor (draw_desktop_icons_rc) at their current
    ; (movable) positions.  Baking them into BG at the default column left
    ; ghost icons behind whenever an icon had been dragged away.
    call draw_panel_bg
    mov byte [dclk_dirty], 1
    call full_damage
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; apply_dclk: repaint the desktop clock region after toggling visibility
apply_dclk:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov byte [dclk_dirty], 1
    damage_call DCLK_X0, DCLK_Y0, DCLK_X0+DCLK_W, DCLK_Y0+DCLK_H
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_settings_click: uses click_lx / click_ly (content-local coords)
app_settings_click:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov eax, [click_ly]
    cmp eax, SET_ROW_Y0
    jl .sc_done
    cmp eax, SET_ROW_Y0 + SET_CHIP_H
    jge .sk_row1
    mov dword [settings_sel], 0
    mov eax, [click_lx]
    cmp eax, 124
    jl .sc_done
    cmp eax, 236
    jl .sk_w0
    cmp eax, 244
    jl .sc_done
    cmp eax, 332
    jl .sk_w1
    cmp eax, 340
    jl .sc_done
    cmp eax, 428
    jl .sk_w2
    cmp eax, 436
    jl .sc_done
    cmp eax, 524
    jge .sc_done
    mov dword [g_wall], 3
    jmp .sk_wall
.sk_w0:
    mov dword [g_wall], 0
    jmp .sk_wall
.sk_w1:
    mov dword [g_wall], 1
    jmp .sk_wall
.sk_w2:
    mov dword [g_wall], 2
.sk_wall:
    call apply_wallpaper
    jmp .sc_done
.sk_row1:
    cmp eax, SET_ROW_Y0 + SET_ROW_STEP
    jl .sc_done
    cmp eax, SET_ROW_Y0 + SET_ROW_STEP + SET_CHIP_H
    jge .sk_row2
    mov dword [settings_sel], 1
    mov eax, [click_lx]
    cmp eax, 228
    jl .sc_done
    cmp eax, 312
    jl .sk_on1
    cmp eax, 320
    jl .sc_done
    cmp eax, 404
    jl .sk_off1
    jmp .sc_done
.sk_on1:
    mov byte [g_show_dclk], 1
    jmp .sk_clk
.sk_off1:
    mov byte [g_show_dclk], 0
.sk_clk:
    call apply_dclk
    jmp .sc_done
.sk_row2:
    cmp eax, SET_ROW_Y0 + SET_ROW_STEP*2
    jl .sc_done
    cmp eax, SET_ROW_Y0 + SET_ROW_STEP*2 + SET_CHIP_H
    jge .sc_done
    mov dword [settings_sel], 2
    mov eax, [click_lx]
    cmp eax, 228
    jl .sc_done
    cmp eax, 312
    jl .sk_on2
    cmp eax, 320
    jl .sc_done
    cmp eax, 404
    jl .sk_off2
    jmp .sc_done
.sk_on2:
    mov byte [g_anim], 1
    jmp .sc_done
.sk_off2:
    mov byte [g_anim], 0
.sc_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_settings_key: EAX = key code (arrows: 128 up, 129 down, 130 left, 131 right)
app_settings_key:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    cmp eax, 128
    je .ky_up
    cmp eax, 129
    je .ky_down
    cmp eax, 130
    je .ky_left
    cmp eax, 131
    je .ky_right
    jmp .ky_done
.ky_up:
    cmp dword [settings_sel], 0
    je .ky_done
    dec dword [settings_sel]
    jmp .ky_done
.ky_down:
    cmp dword [settings_sel], 2
    jae .ky_done
    inc dword [settings_sel]
    jmp .ky_done
.ky_left:
    mov eax, -1
    jmp .ky_adj
.ky_right:
    mov eax, 1
.ky_adj:
    mov ecx, [settings_sel]
    cmp ecx, 0
    je .ky_wall
    cmp ecx, 1
    je .ky_clk
    xor byte [g_anim], 1
    jmp .ky_done
.ky_clk:
    xor byte [g_show_dclk], 1
    call apply_dclk
    jmp .ky_done
.ky_wall:
    mov edx, [g_wall]
    add edx, eax
    cmp edx, 0
    jge .ky_w1
    mov edx, 3
.ky_w1:
    cmp edx, 4
    jl .ky_w2
    xor edx, edx
.ky_w2:
    mov [g_wall], edx
    call apply_wallpaper
.ky_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; =====================================================================
;  CALCULATOR app (APP_CALC)
; =====================================================================
CALC_DISP_X  equ 20
CALC_DISP_Y  equ 14
CALC_DISP_W  equ 600
CALC_DISP_H  equ 92
CALC_BX0     equ 21
CALC_BY0     equ 116
CALC_BW      equ 142
CALC_BH      equ 46
CALC_BGAP    equ 10
CALC_RGAP    equ 8
CALC_STEPX   equ CALC_BW + CALC_BGAP
CALC_STEPY   equ CALC_BH + CALC_RGAP

calc_acc    dd 0
calc_cur    dd 0
calc_op     db 0
calc_new    db 0
calc_dec    db 0
calc_err    db 0
calc_100    dd 100
calc_maxf   dd 999999999.0
calc_dm     dd 0
calc_fr     dd 0
calc_tmp    times 16 db 0
calc_buf    times 32 db 0
calc_opbuf  db ' ', '?', 0
calc_opsym  db 0, '+', '-', 'x', '/'
calc_digits db 0,0,0,0, 7,8,9,0, 4,5,6,0, 1,2,3,0, 0,0,0
calc_digmap db 16,12,13,14,8,9,10,4,5,6
calc_keys:
    dd s_ck_c, s_ck_pm, s_ck_pct, s_ck_div
    dd s_ck_7, s_ck_8, s_ck_9, s_ck_mul
    dd s_ck_4, s_ck_5, s_ck_6, s_ck_sub
    dd s_ck_1, s_ck_2, s_ck_3, s_ck_add
    dd s_ck_0, s_ck_dot, s_ck_eq
calc_keybg:
    dd 0x004C1F28
    dd 0x001C2A4C, 0x001C2A4C, 0x001C2A4C
    dd 0x001E293B, 0x001E293B, 0x001E293B, 0x001C2A4C
    dd 0x001E293B, 0x001E293B, 0x001E293B, 0x001C2A4C
    dd 0x001E293B, 0x001E293B, 0x001E293B, 0x001C2A4C
    dd 0x001E293B, 0x001E293B, 0x0038BDF8
calc_keyfg:
    dd 0x00FCA5A5
    dd 0x007DD3FC, 0x007DD3FC, 0x007DD3FC
    dd 0x00F1F5F9, 0x00F1F5F9, 0x00F1F5F9, 0x007DD3FC
    dd 0x00F1F5F9, 0x00F1F5F9, 0x00F1F5F9, 0x007DD3FC
    dd 0x00F1F5F9, 0x00F1F5F9, 0x00F1F5F9, 0x007DD3FC
    dd 0x00F1F5F9, 0x00F1F5F9, 0x000A0F1E
calc_row   dd 0
calc_coli  dd 0
calc_kw    dd 0
calc_kx    dd 0
calc_ky    dd 0
calc_kbg   dd 0
calc_kfg   dd 0
calc_kstr  dd 0
calc_str   dd 0
calc_col   dd 0
calc_tw    dd 0
calc_tx    dd 0
calc_ty    dd 0

; calc_dec_for: EAX = scaled value -> ECX = display decimals (0, 2 or 3)
calc_dec_for:
    test eax, eax
    jns .cdf_p
    neg eax
.cdf_p:
    xor edx, edx
    mov ecx, 100
    div ecx
    test edx, edx
    jz .cdf_0
    mov eax, edx
    xor edx, edx
    mov ecx, 10
    div ecx
    test edx, edx
    jz .cdf_2
    mov ecx, 3
    ret
.cdf_2:
    mov ecx, 2
    ret
.cdf_0:
    xor ecx, ecx
    ret

; calc_fmt: EAX = scaled value, ECX = decimals (0,1,2,3) -> calc_buf
calc_fmt:
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov ebx, ecx
    mov edi, calc_buf
    test eax, eax
    jns .cf_pos
    mov byte [edi], '-'
    inc edi
    neg eax
.cf_pos:
    xor edx, edx
    mov ecx, 100
    div ecx
    mov [calc_fr], edx
    mov esi, calc_tmp + 15
    mov byte [esi], 0
    mov ecx, 10
.cf_iloop:
    xor edx, edx
    div ecx
    add dl, '0'
    dec esi
    mov [esi], dl
    test eax, eax
    jnz .cf_iloop
.cf_icopy:
    mov al, [esi]
    test al, al
    jz .cf_frac
    mov [edi], al
    inc edi
    inc esi
    jmp .cf_icopy
.cf_frac:
    test ebx, ebx
    jz .cf_end
    mov byte [edi], '.'
    inc edi
    cmp ebx, 2
    jb .cf_end
    mov eax, [calc_fr]
    xor edx, edx
    mov ecx, 10
    div ecx
    add al, '0'
    mov [edi], al
    inc edi
    cmp ebx, 3
    jb .cf_end
    add dl, '0'
    mov [edi], dl
    inc edi
.cf_end:
    mov byte [edi], 0
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret

; calc_do_op: compute calc_acc <op> calc_cur -> calc_cur (or set err)
calc_do_op:
    push ebx
    push ecx
    movzx ebx, byte [calc_op]
    cmp ebx, 1
    je .do_add
    cmp ebx, 2
    je .do_sub
    cmp ebx, 3
    je .do_mul
    cmp ebx, 4
    je .do_div
    jmp .do_done
.do_add:
    mov eax, [calc_acc]
    add eax, [calc_cur]
    jo .do_err
    jmp .do_range
.do_sub:
    mov eax, [calc_acc]
    sub eax, [calc_cur]
    jo .do_err
    jmp .do_range
.do_mul:
    fild dword [calc_acc]
    fild dword [calc_cur]
    fmulp st1, st0
    fidiv dword [calc_100]
    jmp .do_fin
.do_div:
    cmp dword [calc_cur], 0
    je .do_err
    fild dword [calc_acc]
    fimul dword [calc_100]
    fild dword [calc_cur]
    fdivp st1, st0
.do_fin:
    fabs
    fld dword [calc_maxf]
    fcomip st0, st1
    jb .do_ferr
    fistp dword [calc_cur]
    mov eax, [calc_cur]
.do_range:
    cmp eax, 999999999
    jg .do_err
    cmp eax, -999999999
    jl .do_err
    mov [calc_cur], eax
    jmp .do_done
.do_ferr:
    fstp st0
.do_err:
    mov byte [calc_err], 1
    mov dword [calc_cur], 0
.do_done:
    pop ecx
    pop ebx
    ret

; calc_apply: EAX = key index 0..18
calc_apply:
    push ebx
    push ecx
    push edx
    mov ebx, eax
    test ebx, ebx
    jnz .ca_notc
    mov dword [calc_acc], 0
    mov dword [calc_cur], 0
    mov byte [calc_op], 0
    mov byte [calc_new], 0
    mov byte [calc_dec], 0
    mov byte [calc_err], 0
    jmp .ca_done
.ca_notc:
    cmp byte [calc_err], 0
    jne .ca_done
    cmp ebx, 1
    je .ca_pm
    cmp ebx, 2
    je .ca_pct
    cmp ebx, 3
    je .ca_op
    cmp ebx, 7
    je .ca_op
    cmp ebx, 11
    je .ca_op
    cmp ebx, 15
    je .ca_op
    cmp ebx, 18
    je .ca_eq
    cmp ebx, 17
    je .ca_dot
    ; digit
    movzx edx, byte [calc_digits + ebx]
    cmp byte [calc_new], 0
    je .ca_dig_go
    mov dword [calc_cur], 0
    mov byte [calc_dec], 0
    mov byte [calc_new], 0
.ca_dig_go:
    movzx ecx, byte [calc_dec]
    test ecx, ecx
    jnz .ca_dig_frac
    mov eax, [calc_cur]
    test eax, eax
    jns .ca_ig_pos
    neg eax
.ca_ig_pos:
    cmp eax, 99999999
    jg .ca_done
    imul edx, edx, 100
    mov eax, [calc_cur]
    imul eax, eax, 10
    test eax, eax
    js .ca_ig_neg
    add eax, edx
    cmp eax, 999999999
    jg .ca_done
    jmp .ca_ig_set
.ca_ig_neg:
    sub eax, edx
    cmp eax, -999999999
    jl .ca_done
.ca_ig_set:
    mov [calc_cur], eax
    jmp .ca_done
.ca_dig_frac:
    cmp ecx, 3
    jae .ca_done
    imul edx, edx, 10
    cmp ecx, 2
    jne .ca_df_add
    movzx edx, byte [calc_digits + ebx]
.ca_df_add:
    mov eax, [calc_cur]
    test eax, eax
    js .ca_df_neg
    add eax, edx
    jmp .ca_df_set
.ca_df_neg:
    sub eax, edx
.ca_df_set:
    mov [calc_cur], eax
    inc byte [calc_dec]
    jmp .ca_done
.ca_pm:
    mov eax, [calc_cur]
    neg eax
    mov [calc_cur], eax
    jmp .ca_done
.ca_pct:
    mov eax, [calc_cur]
    mov ecx, 100
    cdq
    idiv ecx
    mov [calc_cur], eax
    call calc_dec_for
    mov [calc_dec], cl
    mov byte [calc_new], 0
    jmp .ca_done
.ca_dot:
    cmp byte [calc_new], 0
    je .ca_dot_n
    mov dword [calc_cur], 0
    mov byte [calc_dec], 0
    mov byte [calc_new], 0
.ca_dot_n:
    cmp byte [calc_dec], 0
    jne .ca_done
    mov byte [calc_dec], 1
    jmp .ca_done
.ca_op:
    cmp byte [calc_op], 0
    je .ca_op_store_acc
    cmp byte [calc_new], 0
    je .ca_op_chain
    jmp .ca_op_set
.ca_op_chain:
    call calc_do_op
    cmp byte [calc_err], 0
    jne .ca_done
    mov eax, [calc_cur]
    mov [calc_acc], eax
    call calc_dec_for
    mov [calc_dec], cl
    jmp .ca_op_set
.ca_op_store_acc:
    mov eax, [calc_cur]
    mov [calc_acc], eax
.ca_op_set:
    mov eax, 1
    cmp ebx, 15
    je .ca_op_s
    mov eax, 2
    cmp ebx, 11
    je .ca_op_s
    mov eax, 3
    cmp ebx, 7
    je .ca_op_s
    mov eax, 4
.ca_op_s:
    mov [calc_op], al
    mov byte [calc_new], 1
    jmp .ca_done
.ca_eq:
    cmp byte [calc_op], 0
    je .ca_eq_n
    call calc_do_op
    cmp byte [calc_err], 0
    jne .ca_done
    mov byte [calc_op], 0
    mov byte [calc_new], 1
    mov eax, [calc_cur]
    call calc_dec_for
    mov [calc_dec], cl
    jmp .ca_done
.ca_eq_n:
    mov byte [calc_new], 1
.ca_done:
    pop edx
    pop ecx
    pop ebx
    ret

; app_calc(buf, bw, bh)
app_calc:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 0, 0, 640, 400, 0x000F172A
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], CALC_DISP_X, CALC_DISP_Y, CALC_DISP_W, CALC_DISP_H, 0x00131C33
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], CALC_DISP_X, CALC_DISP_Y, 4, CALC_DISP_H, 0x0038BDF8
    ; history: acc + pending op
    cmp byte [calc_op], 0
    je .ac_nohist
    cmp byte [calc_err], 0
    jne .ac_nohist
    mov eax, [calc_acc]
    call calc_dec_for
    mov eax, [calc_acc]         ; calc_dec_for clobbers EAX: reload the value
    call calc_fmt
    push dword calc_buf
    push dword font_ui
    call text_width
    add esp, 8
    mov [calc_tw], eax
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], CALC_DISP_X+22, CALC_DISP_Y+8, 0x0094A3B8, calc_buf
    movzx edx, byte [calc_op]
    mov al, [calc_opsym + edx]
    mov [calc_opbuf+1], al
    mov eax, CALC_DISP_X + 22
    add eax, [calc_tw]
    add eax, 8
    mov [calc_tx], eax
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], [calc_tx], CALC_DISP_Y+8, 0x007DD3FC, calc_opbuf
.ac_nohist:
    cmp byte [calc_err], 0
    je .ac_val
    mov dword [calc_str], s_ck_err
    mov dword [calc_col], 0x00FCA5A5
    jmp .ac_valdraw
.ac_val:
    mov eax, [calc_cur]
    movzx ecx, byte [calc_dec]
    call calc_fmt
    mov dword [calc_str], calc_buf
    mov dword [calc_col], 0x00F8FAFC
.ac_valdraw:
    push dword [calc_str]
    push dword font_big
    call text_width
    add esp, 8
    mov ecx, CALC_DISP_X + CALC_DISP_W - 20
    sub ecx, eax
    mov [calc_tx], ecx
    draw_text_call font_big, [ebp+8], [ebp+12], [ebp+16], [calc_tx], CALC_DISP_Y+42, [calc_col], [calc_str]
    ; keypad
    xor ebx, ebx
.ac_key:
    cmp ebx, 19
    jae .ac_done
    cmp ebx, 16
    jae .ac_lastrow
    mov eax, ebx
    shr eax, 2
    mov [calc_row], eax
    mov eax, ebx
    and eax, 3
    mov [calc_coli], eax
    mov dword [calc_kw], CALC_BW
    jmp .ac_geo
.ac_lastrow:
    mov dword [calc_row], 4
    mov eax, ebx
    sub eax, 16
    mov [calc_coli], eax
    mov dword [calc_kw], CALC_BW
    cmp ebx, 18
    jne .ac_geo
    mov dword [calc_kw], CALC_BW*2 + CALC_BGAP
.ac_geo:
    mov eax, [calc_coli]
    imul eax, eax, CALC_STEPX
    add eax, CALC_BX0
    mov [calc_kx], eax
    mov eax, [calc_row]
    imul eax, eax, CALC_STEPY
    add eax, CALC_BY0
    mov [calc_ky], eax
    mov eax, ebx
    shl eax, 2
    mov edx, [calc_keybg + eax]
    mov [calc_kbg], edx
    mov edx, [calc_keyfg + eax]
    mov [calc_kfg], edx
    mov edx, [calc_keys + eax]
    mov [calc_kstr], edx
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], [calc_kx], [calc_ky], [calc_kw], CALC_BH, [calc_kbg]
    ; 1px top highlight
    mov eax, [calc_ky]
    mov [calc_ty], eax
    mov dword [calc_col], 0x002D3F61
    cmp ebx, 18
    jne .ac_hl
    mov dword [calc_col], 0x007DD3FC
.ac_hl:
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], [calc_kx], [calc_ty], [calc_kw], 1, [calc_col]
    push dword [calc_kstr]
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, [calc_kw]
    sub ecx, eax
    shr ecx, 1
    add ecx, [calc_kx]
    mov [calc_tx], ecx
    mov eax, [calc_ky]
    add eax, 10
    mov [calc_ty], eax
    draw_text_call font_bold, [ebp+8], [ebp+12], [ebp+16], [calc_tx], [calc_ty], [calc_kfg], [calc_kstr]
    inc ebx
    jmp .ac_key
.ac_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_calc_click: uses click_lx / click_ly
app_calc_click:
    push eax
    push ebx
    push ecx
    push edx
    mov eax, [click_ly]
    sub eax, CALC_BY0
    js .acc_ret
    cmp eax, 5*CALC_BH + 4*CALC_RGAP
    jae .acc_ret
    xor edx, edx
    mov ecx, CALC_STEPY
    div ecx
    mov ebx, eax
    cmp edx, CALC_BH
    jae .acc_ret
    mov eax, [click_lx]
    sub eax, CALC_BX0
    js .acc_ret
    cmp eax, 4*CALC_BW + 3*CALC_BGAP
    jae .acc_ret
    xor edx, edx
    mov ecx, CALC_STEPX
    div ecx
    mov ecx, eax
    cmp ebx, 4
    jne .acc_narrow
    cmp ecx, 2
    jb .acc_row4
    ; "=" spans the col-2 and col-3 cells (wide key)
    cmp edx, CALC_BW*2 + CALC_BGAP
    jae .acc_ret
    mov ebx, 18
    jmp .acc_go
.acc_narrow:
    cmp edx, CALC_BW
    jae .acc_ret
    cmp ebx, 4
    jae .acc_row4
    shl ebx, 2
    add ebx, ecx
    jmp .acc_go
.acc_row4:
    add ecx, 16
    mov ebx, ecx
.acc_go:
    mov eax, ebx
    call calc_apply
.acc_ret:
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_calc_key: EAX = key code
app_calc_key:
    push ebx
    push ecx
    push edx
    mov ebx, eax
    cmp ebx, 10
    je .ck_eq
    cmp ebx, 8
    je .ck_back
    cmp ebx, 27
    je .ck_clear
    cmp ebx, '.'
    je .ck_dot
    cmp ebx, '+'
    je .ck_add
    cmp ebx, '-'
    je .ck_sub
    cmp ebx, '*'
    je .ck_mul
    cmp ebx, 'x'
    je .ck_mul
    cmp ebx, 'X'
    je .ck_mul
    cmp ebx, '/'
    je .ck_div
    cmp ebx, '='
    je .ck_eq
    cmp ebx, '%'
    je .ck_pct
    cmp ebx, 'c'
    je .ck_clear
    cmp ebx, 'C'
    je .ck_clear
    cmp ebx, '0'
    jb .ck_done
    cmp ebx, '9'
    ja .ck_done
    sub ebx, '0'
    movzx eax, byte [calc_digmap + ebx]
    call calc_apply
    jmp .ck_done
.ck_dot:
    mov eax, 17
    call calc_apply
    jmp .ck_done
.ck_add:
    mov eax, 15
    call calc_apply
    jmp .ck_done
.ck_sub:
    mov eax, 11
    call calc_apply
    jmp .ck_done
.ck_mul:
    mov eax, 7
    call calc_apply
    jmp .ck_done
.ck_div:
    mov eax, 3
    call calc_apply
    jmp .ck_done
.ck_eq:
    mov eax, 18
    call calc_apply
    jmp .ck_done
.ck_pct:
    mov eax, 2
    call calc_apply
    jmp .ck_done
.ck_clear:
    xor eax, eax
    call calc_apply
    jmp .ck_done
; Backspace: drop the last digit (or the decimal point) while typing
.ck_back:
    cmp byte [calc_err], 0
    jne .ck_done
    cmp byte [calc_new], 0
    jne .ck_done
    movzx ecx, byte [calc_dec]
    test ecx, ecx
    jz .ckb_int
    cmp ecx, 1
    je .ckb_dot
    cmp ecx, 2
    je .ckb_d1
    ; 2 fractional digits -> 1 fractional digit
    mov eax, [calc_cur]
    mov ecx, 10
    cdq
    idiv ecx
    imul eax, eax, 10
    mov [calc_cur], eax
    mov byte [calc_dec], 2
    jmp .ck_done
.ckb_d1:
    ; 1 fractional digit -> bare decimal point
    mov eax, [calc_cur]
    mov ecx, 100
    cdq
    idiv ecx
    imul eax, eax, 100
    mov [calc_cur], eax
    mov byte [calc_dec], 1
    jmp .ck_done
.ckb_dot:
    mov byte [calc_dec], 0
    jmp .ck_done
.ckb_int:
    mov eax, [calc_cur]
    mov ecx, 1000
    cdq
    idiv ecx
    imul eax, eax, 100
    mov [calc_cur], eax
.ck_done:
    pop edx
    pop ecx
    pop ebx
    ret

s_ck_c     db "C", 0
s_ck_pm    db "+/-", 0
s_ck_pct   db "%", 0
s_ck_div   db "/", 0
s_ck_mul   db "x", 0
s_ck_sub   db "-", 0
s_ck_add   db "+", 0
s_ck_dot   db ".", 0
s_ck_eq    db "=", 0
s_ck_err   db "Error", 0
s_ck_0     db "0", 0
s_ck_1     db "1", 0
s_ck_2     db "2", 0
s_ck_3     db "3", 0
s_ck_4     db "4", 0
s_ck_5     db "5", 0
s_ck_6     db "6", 0
s_ck_7     db "7", 0
s_ck_8     db "8", 0
s_ck_9     db "9", 0

; =====================================================================
;  CALENDAR app (APP_CAL)
; =====================================================================
CAL_HDR_H    equ 64
CAL_X0       equ 25
CAL_Y0       equ 116
CAL_CW       equ 80
CAL_CH       equ 40
CAL_GX       equ 5
CAL_GY       equ 6
CAL_STEPX    equ CAL_CW + CAL_GX
CAL_STEPY    equ CAL_CH + CAL_GY

cal_year   dd 2026
cal_month  dd 12
cal_buf    times 16 db 0
cal_hdr    times 32 db 0
cal_months dd s_m01, s_m02, s_m03, s_m04, s_m05, s_m06, s_m07, s_m08, s_m09, s_m10, s_m11, s_m12
cal_wdays  dd s_wd0, s_wd1, s_wd2, s_wd3, s_wd4, s_wd5, s_wd6
cal_mlen   db 31,28,31,30,31,30,31,31,30,31,30,31
cal_sak    db 0,3,2,5,0,3,5,1,4,6,2,4
cal_first  dd 0
cal_ndays  dd 0
cal_day    dd 0
cal_row    dd 0
cal_coli   dd 0
cal_kx     dd 0
cal_ky     dd 0
cal_kbg    dd 0
cal_col    dd 0
cal_tx     dd 0
cal_ty     dd 0
cal_str    dd 0
cal_is_today dd 0

; cal_is_leap: EAX = year -> EAX = 1/0
cal_is_leap:
    push ecx
    push edx
    test eax, 3
    jnz .cil_no
    mov ecx, 100
    xor edx, edx
    div ecx
    test edx, edx
    jnz .cil_yes
    test eax, 3
    jz .cil_yes
.cil_no:
    xor eax, eax
    jmp .cil_ret
.cil_yes:
    mov eax, 1
.cil_ret:
    pop edx
    pop ecx
    ret

; cal_dow1: EAX = year, EDX = month -> EAX = weekday of the 1st (0=Sun..6=Sat)
cal_dow1:
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov ebx, eax
    mov esi, edx
    cmp esi, 3
    jae .cd_y
    dec ebx
.cd_y:
    mov edi, ebx
    inc edi
    mov edx, esi
    dec edx
    movzx eax, byte [cal_sak + edx]
    add edi, eax
    mov eax, ebx
    xor edx, edx
    mov ecx, 4
    div ecx
    add edi, eax
    mov eax, ebx
    xor edx, edx
    mov ecx, 100
    div ecx
    sub edi, eax
    mov eax, ebx
    xor edx, edx
    mov ecx, 400
    div ecx
    add edi, eax
    mov eax, edi
    xor edx, edx
    mov ecx, 7
    div ecx
    mov eax, edx
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret

; cal_day_fmt: EAX = day -> cal_buf
cal_day_fmt:
    push ebx
    push edx
    mov ebx, cal_buf
    xor edx, edx
    mov ecx, 10
    div ecx
    test eax, eax
    jz .cdf_one
    add al, '0'
    mov [ebx], al
    inc ebx
.cdf_one:
    add dl, '0'
    mov [ebx], dl
    mov byte [ebx+1], 0
    pop edx
    pop ebx
    ret

; cal_build_hdr: "Month YYYY" -> cal_hdr
cal_build_hdr:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov eax, [cal_month]
    dec eax
    shl eax, 2
    mov esi, [cal_months + eax]
    mov edi, cal_hdr
.cbh_copy:
    mov al, [esi]
    test al, al
    jz .cbh_space
    mov [edi], al
    inc esi
    inc edi
    jmp .cbh_copy
.cbh_space:
    mov byte [edi], ' '
    inc edi
    mov eax, [cal_year]
    mov ebx, 1000
.cbh_yd:
    xor edx, edx
    div ebx
    add al, '0'
    mov [edi], al
    inc edi
    mov eax, edx
    push eax
    mov eax, ebx
    xor edx, edx
    mov ecx, 10
    div ecx
    mov ebx, eax
    pop eax
    test ebx, ebx
    jnz .cbh_yd
    mov byte [edi], 0
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; app_cal(buf, bw, bh)
app_cal:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp byte [cal_inited], 0
    jne .acal_ready
    mov byte [cal_inited], 1
    call read_rtc
    movzx eax, word [rtc_year]
    mov [cal_year], eax
    movzx eax, byte [rtc_mon]
    mov [cal_month], eax
.acal_ready:
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 0, 0, 640, 400, 0x000F172A
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 0, 0, 640, CAL_HDR_H, 0x00131C33
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 0, CAL_HDR_H-2, 640, 2, 0x0038BDF8
    call cal_build_hdr
    draw_text_call font_big, [ebp+8], [ebp+12], [ebp+16], 22, 13, 0x00F8FAFC, cal_hdr
    ; nav buttons
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 424, 14, 84, 36, 0x001C2A4C
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 518, 14, 38, 36, 0x001C2A4C
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 568, 14, 38, 36, 0x001C2A4C
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 424, 14, 84, 1, 0x002D3F61
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 518, 14, 38, 1, 0x002D3F61
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], 568, 14, 38, 1, 0x002D3F61
    push dword s_cal_today
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 84
    sub ecx, eax
    shr ecx, 1
    add ecx, 424
    mov [cal_tx], ecx
    draw_text_call font_ui, [ebp+8], [ebp+12], [ebp+16], [cal_tx], 21, 0x00E2E8F0, s_cal_today
    push dword s_cal_prev
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, 38
    sub ecx, eax
    shr ecx, 1
    add ecx, 518
    mov [cal_tx], ecx
    draw_text_call font_bold, [ebp+8], [ebp+12], [ebp+16], [cal_tx], 19, 0x007DD3FC, s_cal_prev
    push dword s_cal_next
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, 38
    sub ecx, eax
    shr ecx, 1
    add ecx, 568
    mov [cal_tx], ecx
    draw_text_call font_bold, [ebp+8], [ebp+12], [ebp+16], [cal_tx], 19, 0x007DD3FC, s_cal_next
    ; weekday headers
    xor ebx, ebx
.acal_wd:
    cmp ebx, 7
    jae .acal_wd_done
    mov eax, ebx
    shl eax, 2
    mov eax, [cal_wdays + eax]
    mov [cal_str], eax
    push eax
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, CAL_CW
    sub ecx, eax
    shr ecx, 1
    mov eax, ebx
    imul eax, eax, CAL_STEPX
    add eax, CAL_X0
    add ecx, eax
    mov [cal_tx], ecx
    mov dword [cal_col], 0x0094A3B8
    cmp ebx, 0
    je .acal_wkend
    cmp ebx, 6
    jne .acal_wdraw
.acal_wkend:
    mov dword [cal_col], 0x00FCA5A5
.acal_wdraw:
    draw_text_call font_bold, [ebp+8], [ebp+12], [ebp+16], [cal_tx], 80, [cal_col], [cal_str]
    inc ebx
    jmp .acal_wd
.acal_wd_done:
    mov eax, [cal_year]
    mov edx, [cal_month]
    call cal_dow1
    mov [cal_first], eax
    mov eax, [cal_month]
    dec eax
    movzx eax, byte [cal_mlen + eax]
    mov [cal_ndays], eax
    cmp dword [cal_month], 2
    jne .acal_leap_done
    mov eax, [cal_year]
    call cal_is_leap
    test eax, eax
    jz .acal_leap_done
    mov dword [cal_ndays], 29
.acal_leap_done:
    xor ebx, ebx
.acal_cell:
    cmp ebx, 42
    jae .acal_done
    mov eax, ebx
    sub eax, [cal_first]
    inc eax
    cmp eax, 1
    jl .acal_cnext
    cmp eax, [cal_ndays]
    jg .acal_cnext
    mov [cal_day], eax
    mov eax, ebx
    xor edx, edx
    mov ecx, 7
    div ecx
    mov [cal_row], eax
    mov [cal_coli], edx
    mov eax, edx
    imul eax, eax, CAL_STEPX
    add eax, CAL_X0
    mov [cal_kx], eax
    mov eax, [cal_row]
    imul eax, eax, CAL_STEPY
    add eax, CAL_Y0
    mov [cal_ky], eax
    mov dword [cal_is_today], 0
    movzx eax, byte [rtc_mon]
    cmp eax, [cal_month]
    jne .acal_nottoday
    mov eax, [cal_day]
    movzx edx, byte [rtc_dom]
    cmp eax, edx
    jne .acal_nottoday
    movzx eax, word [rtc_year]
    cmp eax, [cal_year]
    jne .acal_nottoday
    mov dword [cal_is_today], 1
.acal_nottoday:
    mov dword [cal_kbg], 0x00162038
    mov dword [cal_col], 0x00E2E8F0
    mov ecx, [cal_coli]
    test ecx, ecx
    jz .acal_wk
    cmp ecx, 6
    jne .acal_chk_today
.acal_wk:
    mov dword [cal_col], 0x00FCA5A5
.acal_chk_today:
    cmp dword [cal_is_today], 0
    je .acal_fill
    mov dword [cal_kbg], 0x0038BDF8
    mov dword [cal_col], 0x000A0F1E
.acal_fill:
    fill_rect_call [ebp+8], [ebp+12], [ebp+16], [cal_kx], [cal_ky], CAL_CW, CAL_CH, [cal_kbg]
    mov eax, [cal_day]
    call cal_day_fmt
    push dword cal_buf
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, CAL_CW
    sub ecx, eax
    shr ecx, 1
    add ecx, [cal_kx]
    mov [cal_tx], ecx
    mov eax, [cal_ky]
    add eax, 8
    mov [cal_ty], eax
    draw_text_call font_bold, [ebp+8], [ebp+12], [ebp+16], [cal_tx], [cal_ty], [cal_col], cal_buf
.acal_cnext:
    inc ebx
    jmp .acal_cell
.acal_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_cal_click
app_cal_click:
    push eax
    push ebx
    mov eax, [click_ly]
    cmp eax, 14
    jb .calc_ret
    cmp eax, 50
    jae .calc_ret
    mov eax, [click_lx]
    cmp eax, 424
    jb .calc_ret
    cmp eax, 508
    jb .calc_today
    cmp eax, 518
    jb .calc_ret
    cmp eax, 556
    jb .calc_prev
    cmp eax, 568
    jb .calc_ret
    cmp eax, 606
    jae .calc_ret
    inc dword [cal_month]
    cmp dword [cal_month], 13
    jl .calc_ret
    mov dword [cal_month], 1
    inc dword [cal_year]
    jmp .calc_ret
.calc_prev:
    dec dword [cal_month]
    cmp dword [cal_month], 1
    jge .calc_ret
    mov dword [cal_month], 12
    dec dword [cal_year]
    jmp .calc_ret
.calc_today:
    call read_rtc
    movzx eax, word [rtc_year]
    mov [cal_year], eax
    movzx eax, byte [rtc_mon]
    mov [cal_month], eax
.calc_ret:
    pop ebx
    pop eax
    ret

; app_cal_key: EAX = key code (130 left, 131 right, 128 up, 129 down, t/T)
app_cal_key:
    push eax
    cmp eax, 130
    je .ck_left
    cmp eax, 131
    je .ck_right
    cmp eax, 128
    je .ck_up
    cmp eax, 129
    je .ck_down
    cmp eax, 't'
    je .ck_today
    cmp eax, 'T'
    je .ck_today
    jmp .ck_ret
.ck_left:
    dec dword [cal_month]
    cmp dword [cal_month], 1
    jge .ck_ret
    mov dword [cal_month], 12
    dec dword [cal_year]
    jmp .ck_ret
.ck_right:
    inc dword [cal_month]
    cmp dword [cal_month], 13
    jl .ck_ret
    mov dword [cal_month], 1
    inc dword [cal_year]
    jmp .ck_ret
.ck_up:
    inc dword [cal_year]
    jmp .ck_ret
.ck_down:
    dec dword [cal_year]
    jmp .ck_ret
.ck_today:
    call read_rtc
    movzx eax, word [rtc_year]
    mov [cal_year], eax
    movzx eax, byte [rtc_mon]
    mov [cal_month], eax
.ck_ret:
    pop eax
    ret

s_m01 db "January", 0
s_m02 db "February", 0
s_m03 db "March", 0
s_m04 db "April", 0
s_m05 db "May", 0
s_m06 db "June", 0
s_m07 db "July", 0
s_m08 db "August", 0
s_m09 db "September", 0
s_m10 db "October", 0
s_m11 db "November", 0
s_m12 db "December", 0
s_wd0 db "Sun", 0
s_wd1 db "Mon", 0
s_wd2 db "Tue", 0
s_wd3 db "Wed", 0
s_wd4 db "Thu", 0
s_wd5 db "Fri", 0
s_wd6 db "Sat", 0
s_cal_today db "Today", 0
s_cal_prev  db "<", 0
s_cal_next  db ">", 0
