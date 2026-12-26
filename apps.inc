; =====================================================================
;  DemoOS 2.0 apps: content rendered into each window's offscreen buffer.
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
    push dword 150
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_mono
    call draw_text
    add esp, 32
    push dword s_ab_l4
    push dword 0x00CBD5E1
    push dword 174
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_mono
    call draw_text
    add esp, 32
    push dword s_ab_l5
    push dword 0x0094A3B8
    push dword 210
    push dword 34
    push dword [ebp+16]
    push dword [ebp+12]
    push dword [ebp+8]
    push dword font_ui
    call draw_text
    add esp, 32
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

; ---- app strings ----
s_ab_title:  db "DemoOS 2.0", 0
s_ab_sub:    db "Retro Art & Sound — 32-bit VBE edition", 0
s_ab_l3:     db "Video : VBE Linear 1280x800x32", 0
s_ab_l4:     db "Input : PS/2 IRQ1 + IRQ12", 0
s_ab_l5:     db "A tiny protected-mode desktop in NASM.", 0
s_demo_cap:  db "Demo Gallery — stars, plasma, bouncy balls", 0
s_mu_title:  db "Music Player", 0
s_mu_sub:    db "Chiptune engine (PIT channel 2)", 0
s_ph_txt:    db "Coming soon", 0

; =====================================================================
;  PAINT app
; =====================================================================
PAINT_TB_H   equ 40                 ; toolbar height
paint_color  dd 0x00111827
paint_sel    db 0
paint_dirty  db 0
paint_buf    dd 0
paint_bw     dd 640
paint_bh     dd 400
pt_sx        dd 0
pt_col       dd 0

paint_palette:
    dd 0x00111827, 0x00DC2626, 0x00EA580C, 0x00D97706
    dd 0x0016A34A, 0x000D9488, 0x002563EB, 0x004F46E5
    dd 0x009333EA, 0x00DB2777, 0x0092400E, 0x00FFFFFF

; app_paint(buf, bw, bh): initial render (white canvas + toolbar)
app_paint:
    push ebp
    mov ebp, esp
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
    mov eax, [pt_sx]
    sub eax, 2
    push eax
    push dword 5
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
    ; clear button bg
    push dword 0x00334155
    push dword 26
    push dword 64
    push dword 7
    push dword 368
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    ; "CLR" centred
    push dword s_paint_clr
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 64
    sub ecx, eax
    sar ecx, 1
    add ecx, 368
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
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_paint_tick(EDI=window): drag-paint a brush dot when LMB held on canvas
app_paint_tick:
    push ebp
    mov ebp, esp
    sub esp, 16
    cmp byte [mouse_lbtn], 0
    jne .pt_t1
    jmp .pt_tdone
.pt_t1:
    mov eax, [mouse_x]
    sub eax, [edi + W_X]
    mov [ebp-4], eax              ; lx
    mov eax, [mouse_y]
    sub eax, [edi + W_Y]
    sub eax, TITLE_H
    mov [ebp-8], eax              ; ly
    cmp dword [ebp-8], PAINT_TB_H
    jl .pt_tdone
    mov eax, [paint_bh]
    cmp dword [ebp-8], eax
    jge .pt_tdone
    cmp dword [ebp-4], 0
    jl .pt_tdone
    mov eax, [paint_bw]
    cmp dword [ebp-4], eax
    jge .pt_tdone
    ; brush 6x6 centred
    mov eax, [ebp-8]
    sub eax, 3
    mov [ebp-12], eax
    mov eax, [ebp-4]
    sub eax, 3
    mov [ebp-16], eax
    push dword [paint_color]
    push dword 6
    push dword 6
    push dword [ebp-12]
    push dword [ebp-16]
    push dword [paint_bh]
    push dword [paint_bw]
    push dword [paint_buf]
    call fill_rect
    add esp, 32
    mov byte [paint_dirty], 1
.pt_tdone:
    mov esp, ebp
    pop ebp
    ret

; app_paint_click(): handle toolbar clicks (uses click_lx/click_ly)
app_paint_click:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    cmp dword [click_ly], PAINT_TB_H
    jae .ptc_done                 ; canvas click -> drag handles it
    ; swatches
    xor ebx, ebx
.ptc_sw:
    cmp ebx, 12
    jae .ptc_clear
    mov eax, ebx
    imul eax, eax, 30
    add eax, 8
    mov ecx, [click_lx]
    sub ecx, eax
    jl .ptc_swnext
    cmp ecx, 26
    jge .ptc_swnext
    mov ecx, [click_ly]
    sub ecx, 7
    jl .ptc_swnext
    cmp ecx, 26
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
.ptc_clear:
    mov ecx, [click_lx]
    sub ecx, 368
    jl .ptc_done
    cmp ecx, 64
    jge .ptc_done
    mov ecx, [click_ly]
    sub ecx, 7
    jl .ptc_done
    cmp ecx, 26
    jge .ptc_done
    ; clear canvas (white below toolbar)
    push dword 0x00F8FAFC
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
.ptc_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

s_paint_clr: db "CLR", 0

; =====================================================================
;  DEMOS app - animated scenes: starfield / plasma / bouncing balls
;  Scene area 640x368 (y 0..367); selector bar y 368..400.
;  All painters draw into pd_buf (the window's W_BUF, stride 640).
; =====================================================================
DS_W    equ 640
DS_H    equ 368
PD_BW   equ 640
PD_BH   equ 400

demos_scene db 0
demos_init  db 0
demos_seed  dd 0x1A2B3C4D

stars     times 300*8 db 0         ; per star: angle(dw @0), radius(dw @4)
balls     times 6*20 db 0          ; x,y,vx,vy,color
ball_hw   times 15 dd 0            ; circle half-width for dy=0..14 (r=14)
ball_cols dd 0x00EF4444,0x00F97316,0x00EAB308,0x0022C55E,0x0006B6D4,0x00D946EF
ball_vxs  dd 5,-6,4,-7,6,-5
ball_vys  dd 4,5,-6,4,-5,6

; plasma scratch
pd_buf  dd 0
pd_t    dd 0
pd_qy   dd 0
pd_py   dd 0
pd_qx   dd 0
pd_s1   dd 0
pd_s2   dd 0
pd_s3   dd 0
pd_qcolors times 160 dd 0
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
demo_btn_lbl dd s_demo_stars, s_demo_plasma, s_demo_balls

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
    push ebx
    push esi
    xor ebx, ebx
.di_hw:
    mov eax, ebx
    imul eax, eax
    mov edx, 196
    sub edx, eax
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
    shr edx, 4
    add edx, 1                  ; speed = (radius>>4)+1 (accelerates outward)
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
    jmp .rs2
.rs0: call demos_render_stars
    ret
.rs1: call demos_render_plasma
    ret
.rs2: call demos_render_balls
    ret

; ---- starfield ----
demos_render_stars:
    push ebx
    push esi
    push dword 0x0005060F
    push dword DS_H
    push dword DS_W
    push dword 0
    push dword 0
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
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
    mov eax, edx
    cmp eax, 180
    jge .rs_sz3
    cmp eax, 50
    jge .rs_sz2
    mov dword [rs_size], 1
    jmp .rs_col
.rs_sz2:
    mov dword [rs_size], 2
    jmp .rs_col
.rs_sz3:
    mov dword [rs_size], 3
.rs_col:
    ; brightness by radius (near = bright white)
    mov eax, edx
    cmp eax, 220
    jge .rs_cb
    cmp eax, 80
    jge .rs_cl
    mov dword [rs_col], 0x00475569
    jmp .rs_draw
.rs_cl:
    mov dword [rs_col], 0x00BFDBFE
    jmp .rs_draw
.rs_cb:
    mov dword [rs_col], 0x00FFFFFF
.rs_draw:
    push dword [rs_col]
    push dword [rs_size]
    push dword [rs_size]
    push dword [rs_sy]
    push dword [rs_sx]
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
.rs_next:
    inc ebx
    jmp .rs
.rs_done:
    pop esi
    pop ebx
    ret

; ---- plasma (quarter-res, 4x4 blocks) ----
demos_render_plasma:
    mov eax, [frame_cnt]
    mov [pd_t], eax
    mov dword [pd_qy], 0
.pl_qy:
    mov ebx, [pd_qy]
    cmp ebx, 92
    jae .pl_done
    mov dword [pd_qx], 0
.pl_qc:
    mov esi, [pd_qx]
    cmp esi, 160
    jae .pl_qc_done
    mov eax, esi
    shl eax, 3
    add eax, [pd_t]
    and eax, 2047
    movzx eax, byte [sine_u8+eax]
    mov [pd_s1], eax
    mov eax, ebx
    shl eax, 3
    mov edx, [pd_t]
    add edx, edx
    sub eax, edx
    and eax, 2047
    movzx eax, byte [sine_u8+eax]
    mov [pd_s2], eax
    mov eax, esi
    add eax, ebx
    imul eax, eax, 5
    mov edx, [pd_t]
    add edx, edx
    add edx, [pd_t]
    add eax, edx
    and eax, 2047
    movzx eax, byte [sine_u8+eax]
    mov [pd_s3], eax
    mov eax, [pd_s1]
    add eax, [pd_s2]
    add eax, [pd_s3]
    imul eax, eax, 85
    shr eax, 8
    mov edx, eax
    shl edx, 2
    add edx, wheel32
    mov edx, [edx]
    mov ecx, esi
    shl ecx, 2
    add ecx, pd_qcolors
    mov [ecx], edx
    inc dword [pd_qx]
    jmp .pl_qc
.pl_qc_done:
    mov dword [pd_py], 0
.pl_py:
    mov eax, ebx
    shl eax, 2
    add eax, [pd_py]
    imul eax, eax, 2560
    add eax, [pd_buf]
    mov edi, eax
    mov dword [pd_qx], 0
.pl_exp:
    mov esi, [pd_qx]
    cmp esi, 160
    jae .pl_exp_done
    mov ecx, esi
    shl ecx, 2
    add ecx, pd_qcolors
    mov edx, [ecx]
    mov [edi], edx
    mov [edi+4], edx
    mov [edi+8], edx
    mov [edi+12], edx
    add edi, 16
    inc dword [pd_qx]
    jmp .pl_exp
.pl_exp_done:
    inc dword [pd_py]
    mov eax, [pd_py]
    cmp eax, 4
    jl .pl_py
    inc dword [pd_qy]
    jmp .pl_qy
.pl_done:
    ret

; ---- bouncing balls ----
demos_render_balls:
    push ebx
    push esi
    push edi
    push dword 0x000A0A1A
    push dword DS_H
    push dword DS_W
    push dword 0
    push dword 0
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
    xor ebx, ebx
.rb:
    cmp ebx, 6
    jae .rb_done
    mov edi, ebx
    imul edi, edi, 20
    add edi, balls
    mov eax, [edi]
    mov [rb_bx], eax
    mov eax, [edi+4]
    mov [rb_by], eax
    mov eax, [edi+16]
    mov [rb_col], eax
    mov dword [rb_dy], -14
.rb_dy:
    mov eax, [rb_dy]
    cmp eax, 14
    jg .rb_dydone
    mov edx, eax
    sar edx, 31
    xor edx, eax
    sub edx, eax              ; ady=|dy|
    mov ecx, edx
    shl ecx, 2
    add ecx, ball_hw
    mov ecx, [ecx]            ; hw
    push dword [rb_col]
    push dword 1
    mov eax, ecx
    add eax, eax
    inc eax
    push eax                  ; w=2*hw+1
    mov eax, [rb_by]
    add eax, [rb_dy]
    push eax                  ; y
    mov eax, [rb_bx]
    sub eax, ecx
    push eax                  ; x
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
    inc dword [rb_dy]
    jmp .rb_dy
.rb_dydone:
    push dword 0x00FFFFFF
    push dword 4
    push dword 4
    mov eax, [rb_by]
    sub eax, 6
    push eax
    mov eax, [rb_bx]
    sub eax, 6
    push eax
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
    inc ebx
    jmp .rb
.rb_done:
    pop edi
    pop esi
    pop ebx
    ret

; ---- selector bar ----
demos_render_bar:
    push ebx
    push dword 0x000F172A
    push dword 32
    push dword DS_W
    push dword DS_H
    push dword 0
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
    xor ebx, ebx
.drb:
    cmp ebx, 3
    jae .drb_done
    mov eax, ebx
    imul eax, eax, 170
    add eax, 75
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
    push dword [drb_bgcol]
    push dword 24
    push dword 150
    push dword 372
    push dword [drb_bx]
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    call fill_rect
    add esp, 32
    mov eax, ebx
    shl eax, 2
    add eax, demo_btn_lbl
    mov eax, [eax]
    mov [drb_lbl], eax
    push eax
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 150
    sub ecx, eax
    sar ecx, 1
    add ecx, [drb_bx]
    mov [drb_tx], ecx
    push dword [drb_lbl]
    push dword [drb_txcol]
    push dword 374
    push dword [drb_tx]
    push dword PD_BH
    push dword PD_BW
    push dword [pd_buf]
    push dword font_ui
    call draw_text
    add esp, 32
    inc ebx
    jmp .drb
.drb_done:
    pop ebx
    ret

; app_demos_anim(buf,bw,bh): advance + render (preserves ebx/esi/edi)
app_demos_anim:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+8]
    mov [pd_buf], eax
    call demos_advance
    call demos_render
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; app_demos_click(): scene button hit-test
app_demos_click:
    cmp dword [click_ly], DS_H
    jl .adc_done
    mov eax, [click_lx]
    cmp eax, 75
    jl .adc_done
    cmp eax, 225
    jge .adc_b1
    mov byte [demos_scene], 0
    ret
.adc_b1:
    cmp eax, 245
    jl .adc_done
    cmp eax, 395
    jge .adc_b2
    mov byte [demos_scene], 1
    ret
.adc_b2:
    cmp eax, 415
    jl .adc_done
    cmp eax, 565
    jge .adc_done
    mov byte [demos_scene], 2
.adc_done:
    ret

s_demo_stars:  db "STARS", 0
s_demo_plasma: db "PLASMA", 0
s_demo_balls:  db "BALLS", 0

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

; app_music_click(): play/pause button + playlist row hit-test
app_music_click:
    ; play/pause button (520,12,100,30)
    mov eax, [click_lx]
    cmp eax, 520
    jl .mc_list
    cmp eax, 620
    jge .mc_done
    mov eax, [click_ly]
    cmp eax, 12
    jl .mc_done
    cmp eax, 42
    jge .mc_done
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

; music_render(): background + header + playlist + visualiser
music_render:
    push ebx
    ; energy from current note divisor
    mov eax, [mus_on]
    test eax, eax
    jz .mr_lo
    movzx eax, word [cur_div]
    test eax, eax
    jz .mr_lo
    mov edx, 3000
    sub edx, eax
    shr edx, 3
    cmp edx, 250
    jle .mr_en
    mov edx, 250
    jmp .mr_en
.mr_lo:
    mov edx, 18
.mr_en:
    mov [mr_en], edx
    ; background
    fill_rect_call [m_buf], MBW, MBH, 0, 0, MBW, MBH, 0x001A1030
    ; title
    draw_text_call font_bold, [m_buf], MBW, MBH, 20, 12, 0x00F0ABFC, s_mu_title
    ; status text, right-aligned before the button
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
    mov ecx, 506
    sub ecx, eax
    mov [mr_lx], ecx
    draw_text_call font_ui, [m_buf], MBW, MBH, [mr_lx], 17, [mr_fg], [mr_lbl]
    ; play/pause button (520,12,100,30)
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
    fill_rect_call [m_buf], MBW, MBH, 520, 12, 100, 30, [mr_bgc]
    push dword [mr_lbl]
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 100
    sub ecx, eax
    sar ecx, 1
    add ecx, 520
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
    add eax, 12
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
    ; ---- visualiser: 32 bars, baseline y=386 ----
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
    xor edx, eax
    sub edx, eax                      ; v = |sine - 128|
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
s_tm_banner1:   db "DemoOS Terminal 2.0", 0
s_tm_banner2:   db "Type 'help' to see the available commands.", 0
s_tm_blank:     db 0

s_cmd_echo5:  db "echo "
s_cmd_help:   db "help", 0
s_cmd_clear:  db "clear", 0
s_cmd_date:   db "date", 0
s_cmd_time:   db "time", 0
s_cmd_ver:    db "ver", 0
s_cmd_ls:     db "ls", 0
s_cmd_whoami: db "whoami", 0
s_cmd_uptime: db "uptime", 0
s_cmd_reboot: db "reboot", 0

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
    db "  reboot     restart the desktop", 0
s_tm_unk:   db "Unknown command: ", 0
s_tm_unk2:  db "Type 'help' for the list of commands.", 0
s_tm_ver1:  db "DemoOS 2.0 - 32-bit x86, NASM", 0
s_tm_ver2:  db "Display 1280x800x32 VBE - PS/2 mouse + keyboard", 0
s_tm_ls:    db "Terminal   Paint   Music   Demos   Settings   About", 0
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
    je %1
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
    ; "echo " prefix
    mov esi, ebx
    mov edi, s_cmd_echo5
    mov ecx, 5
    repe cmpsb
    je .tx_echo
    TEXACT .tx_help, s_cmd_help, 5
    TEXACT .tx_clear, s_cmd_clear, 6
    TEXACT .tx_date, s_cmd_date, 5
    TEXACT .tx_time, s_cmd_time, 5
    TEXACT .tx_ver, s_cmd_ver, 4
    TEXACT .tx_ls, s_cmd_ls, 3
    TEXACT .tx_whoami, s_cmd_whoami, 7
    TEXACT .tx_uptime, s_cmd_uptime, 7
    TEXACT .tx_reboot, s_cmd_reboot, 7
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
    push dword 132
    push dword SET_ROW_Y0
    push dword 228
    call set_chip
    add esp, 20
    xor esi, esi
    cmp dword [g_wall], 1
    jne .s_w1
    inc esi
.s_w1:
    push esi
    push dword s_wall_oce
    push dword 116
    push dword SET_ROW_Y0
    push dword 368
    call set_chip
    add esp, 20
    xor esi, esi
    cmp dword [g_wall], 2
    jne .s_w2
    inc esi
.s_w2:
    push esi
    push dword s_wall_sun
    push dword 116
    push dword SET_ROW_Y0
    push dword 492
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
    call draw_desktop_icons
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
    cmp eax, 228
    jl .sc_done
    cmp eax, 360
    jl .sk_w0
    cmp eax, 368
    jl .sc_done
    cmp eax, 484
    jl .sk_w1
    cmp eax, 492
    jl .sc_done
    cmp eax, 608
    jge .sc_done
    mov dword [g_wall], 2
    jmp .sk_wall
.sk_w0:
    mov dword [g_wall], 0
    jmp .sk_wall
.sk_w1:
    mov dword [g_wall], 1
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
    mov edx, 2
.ky_w1:
    cmp edx, 3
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
