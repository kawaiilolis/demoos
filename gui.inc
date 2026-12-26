; =====================================================================
;  DemoOS 2.0 GUI: desktop, window manager, start menu, compositor
;  Colours are 0x00RRGGBB. Macro args: [mem] for variables, bare label
;  for data/string addresses, bare imm/reg for values.
; =====================================================================

HORIZON   equ 470
SM_W      equ 300
SM_ITEMS  equ 8
SM_ITEM_H equ 44
SM_H      equ SM_ITEMS*SM_ITEM_H + 12
SM_X      equ 8
SM_Y      equ PANEL_Y - SM_H

; desktop centre clock region (unioned into damage on every 1 Hz update)
DCLK_X0   equ 400
DCLK_Y0   equ 470
DCLK_W    equ 480
DCLK_H    equ 200

; ---- gui state ----
frame_cnt       dd 0
clkbuf          times 16 db 0
bigt_buf        times 8 db 0        ; "HH:MM" (big clock digits)
sec_buf         times 4 db 0        ; "SS"
datebuf         times 48 db 0       ; "Saturday, 26 December 2026"
clk_w           dd 0
clk_x           dd 0
g_show_dclk     db 1                ; Settings: show desktop clock
dclk_dirty      db 1                ; cached clock layer needs re-render
g_wall          dd 0                ; Settings: wallpaper theme 0..2
g_anim          db 1                ; Settings: animations enabled
settings_sel    dd 0                ; Settings: selected row (keyboard)
g_sR db 0
g_sG db 0
g_sB db 0
start_menu_open db 0
drag_win        dd -1
drag_ox         dd 0
drag_oy         dd 0
cascade_n       dd 0
win_count       dd 0
scene_dirty     db 1
prev_cx         dd 0
prev_cy         dd 0

; ---- damage rectangle: one bounding box per frame ----
dmg_valid       db 0
dmg_x0          dd 0
dmg_y0          dd 0
dmg_x1          dd 0
dmg_y1          dd 0
; ---- clipped render-rect state used by compose_damage ----
rc_ptr          dd 0
rc_w            dd 0
rc_h            dd 0
rc_x            dd 0
rc_y            dd 0
last_tick       dd 0
clock_ctr       dd 0

win_table: times MAX_WIN*W_SIZE db 0

; desktop icons (6), parallel arrays
desk_app_ids:   db APP_TERM, APP_PAINT, APP_MUSIC, APP_DEMOS, APP_SETTINGS, APP_ABOUT
desk_icon_ids:  db ICON_TERM, ICON_PAINT, ICON_MUSIC, ICON_DEMOS, ICON_SETTINGS, ICON_ABOUT
desk_labels:    dd s_lbl_term, s_lbl_paint, s_lbl_music, s_lbl_demos, s_lbl_settings, s_lbl_about
desk_n          equ 6
DI_X equ 40
DI_Y0 equ 40
DI_STEP equ 92

; start menu items
sm_app_ids:   db APP_TERM, APP_PAINT, APP_MUSIC, APP_DEMOS, APP_SETTINGS, APP_ABOUT, 200, 201
sm_icon_ids:  db ICON_TERM, ICON_PAINT, ICON_MUSIC, ICON_DEMOS, ICON_SETTINGS, ICON_ABOUT, ICON_RESTART, ICON_SHUTDOWN
sm_labels:    dd s_lbl_term, s_lbl_paint, s_lbl_music, s_lbl_demos, s_lbl_settings, s_lbl_about, s_lbl_restart, s_lbl_shutdown

; cascade positions (index 0..7)
casc_x: dd 150,186,222,258,294,330,366,150
casc_y: dd 66,96,126,156,186,216,246,66

; ---------------------------------------------------------------------
copy_rect:
    push ebp
    mov ebp, esp
    push esi
    push edi
    push ecx
    mov edi, [ebp+12]
    mov esi, [ebp+8]
    mov ecx, [ebp+16]
    imul ecx, [ebp+20]
    rep movsd
    pop ecx
    pop edi
    pop esi
    pop ebp
    ret

; ---------------------------------------------------------------------
; wallpaper palettes (index = g_wall): start colour + range to horizon
wall_r0    db 18, 6, 40
wall_r1    db 182, 30, 170
wall_g0    db 14, 30, 18
wall_g1    db 56, 150, 86
wall_b0    db 46, 70, 70
wall_b1    db 64, 150, 20
wall_floor dd 0x000C081A, 0x00070F1E, 0x00140A14

sky_col:
    push ecx
    push edx
    push ebx
    movzx ebx, byte [g_wall]
    cmp ebx, 2
    jbe .sc_wok
    xor ebx, ebx
.sc_wok:
    mov eax, esi
    movzx ecx, byte [wall_r1 + ebx]
    imul eax, ecx
    mov ecx, 255
    xor edx, edx
    div ecx
    movzx ecx, byte [wall_r0 + ebx]
    add eax, ecx
    mov [g_sR], al
    mov eax, esi
    movzx ecx, byte [wall_g1 + ebx]
    imul eax, ecx
    mov ecx, 255
    xor edx, edx
    div ecx
    movzx ecx, byte [wall_g0 + ebx]
    add eax, ecx
    mov [g_sG], al
    mov eax, esi
    movzx ecx, byte [wall_b1 + ebx]
    imul eax, ecx
    mov ecx, 255
    xor edx, edx
    div ecx
    movzx ecx, byte [wall_b0 + ebx]
    add eax, ecx
    mov [g_sB], al
    movzx eax, byte [g_sB]
    movzx ebx, byte [g_sG]
    movzx edx, byte [g_sR]
    shl ebx, 8
    or eax, ebx
    shl edx, 16
    or eax, edx
    pop ebx
    pop edx
    pop ecx
    ret

gen_wallpaper:
    xor ebx, ebx
.gw_sky:
    mov eax, ebx
    imul eax, eax, 255
    mov ecx, HORIZON
    xor edx, edx
    div ecx
    mov esi, eax
    call sky_col
    fill_rect_call BG_BASE, SCREEN_W, SCREEN_H, 0, ebx, SCREEN_W, 1, eax
    inc ebx
    cmp ebx, HORIZON
    jb .gw_sky
.gw_floor:
    mov edx, [g_wall]
    cmp edx, 2
    jbe .gw_fok
    xor edx, edx
.gw_fok:
    shl edx, 2
    mov eax, [wall_floor + edx]
    fill_rect_call BG_BASE, SCREEN_W, SCREEN_H, 0, ebx, SCREEN_W, 1, eax
    inc ebx
    cmp ebx, SCREEN_H
    jb .gw_floor
    ret

; ---------------------------------------------------------------------
put2:
    push eax
    push edx
    movzx eax, al
    xor edx, edx
    mov ecx, 10
    div ecx
    add al, '0'
    mov [edi], al
    mov al, dl
    add al, '0'
    mov [edi+1], al
    add edi, 2
    pop edx
    pop eax
    ret

format_clock:
    push edi
    mov edi, clkbuf
    movzx eax, byte [rtc_h]
    call put2
    mov al, ':'
    stosb
    movzx eax, byte [rtc_m]
    call put2
    mov al, ':'
    stosb
    movzx eax, byte [rtc_s]
    call put2
    mov byte [edi], 0
    pop edi
    ret

; format_dclk: fill bigt_buf, sec_buf and datebuf from the RTC fields
dow_names:
    dd s_dow_sun, s_dow_mon, s_dow_tue, s_dow_wed, s_dow_thu, s_dow_fri, s_dow_sat
mon_names:
    dd s_mon_jan, s_mon_feb, s_mon_mar, s_mon_apr, s_mon_may, s_mon_jun
    dd s_mon_jul, s_mon_aug, s_mon_sep, s_mon_oct, s_mon_nov, s_mon_dec
s_dow_sun: db "Sunday", 0
s_dow_mon: db "Monday", 0
s_dow_tue: db "Tuesday", 0
s_dow_wed: db "Wednesday", 0
s_dow_thu: db "Thursday", 0
s_dow_fri: db "Friday", 0
s_dow_sat: db "Saturday", 0
s_mon_jan: db "January", 0
s_mon_feb: db "February", 0
s_mon_mar: db "March", 0
s_mon_apr: db "April", 0
s_mon_may: db "May", 0
s_mon_jun: db "June", 0
s_mon_jul: db "July", 0
s_mon_aug: db "August", 0
s_mon_sep: db "September", 0
s_mon_oct: db "October", 0
s_mon_nov: db "November", 0
s_mon_dec: db "December", 0

format_dclk:
    push edi
    push esi
    push eax
    push ecx
    ; big time "HH:MM"
    mov edi, bigt_buf
    movzx eax, byte [rtc_h]
    call put2
    mov al, ':'
    stosb
    movzx eax, byte [rtc_m]
    call put2
    mov byte [edi], 0
    ; seconds "SS"
    mov edi, sec_buf
    movzx eax, byte [rtc_s]
    call put2
    mov byte [edi], 0
    ; date "<Weekday>, <day> <Month> <year>"
    mov edi, datebuf
    movzx eax, byte [rtc_dow]
    dec eax
    cmp eax, 6
    jbe .fd_dow
    xor eax, eax
.fd_dow:
    mov esi, [dow_names + eax*4]
.fd_dowcp:
    lodsb
    test al, al
    jz .fd_dowdone
    stosb
    jmp .fd_dowcp
.fd_dowdone:
    mov al, ','
    stosb
    mov al, ' '
    stosb
    ; day without leading zero
    movzx eax, byte [rtc_dom]
    cmp eax, 10
    jae .fd_day2
    add al, '0'
    stosb
    jmp .fd_daydone
.fd_day2:
    call put2
.fd_daydone:
    mov al, ' '
    stosb
    ; month name
    movzx eax, byte [rtc_mon]
    dec eax
    cmp eax, 11
    jbe .fd_mon
    xor eax, eax
.fd_mon:
    mov esi, [mon_names + eax*4]
.fd_moncp:
    lodsb
    test al, al
    jz .fd_mondone
    stosb
    jmp .fd_moncp
.fd_mondone:
    mov al, ' '
    stosb
    ; year "20" + two digits
    mov al, '2'
    stosb
    mov al, '0'
    stosb
    movzx eax, word [rtc_year]
    sub eax, 2000
    call put2
    mov byte [edi], 0
    pop ecx
    pop eax
    pop esi
    pop edi
    ret

; ---------------------------------------------------------------------
;  damage system.  GUI changes do not repaint the whole screen: they add
;  the affected rectangle(s) to ONE bounding box (dmg_*), and the main
;  loop re-composites only that box (BG -> SCENE -> LFB).
; ---------------------------------------------------------------------
; damage_add(x0, y0, x1, y1) : cdecl; clips to screen; x1/y1 exclusive
damage_add:
    push ebp
    mov ebp, esp
    push eax
    push ebx
    mov eax, [ebp+8]            ; x0
    test eax, eax
    jns .da_x0
    xor eax, eax
.da_x0:
    mov ebx, [ebp+12]           ; y0
    test ebx, ebx
    jns .da_y0
    xor ebx, ebx
.da_y0:
    mov ecx, [ebp+16]           ; x1
    cmp ecx, SCREEN_W
    jle .da_x1
    mov ecx, SCREEN_W
.da_x1:
    mov edx, [ebp+20]           ; y1
    cmp edx, SCREEN_H
    jle .da_y1
    mov edx, SCREEN_H
.da_y1:
    cmp eax, ecx
    jge .da_done
    cmp ebx, edx
    jge .da_done
    cmp byte [dmg_valid], 0
    jne .da_union
    mov [dmg_x0], eax
    mov [dmg_y0], ebx
    mov [dmg_x1], ecx
    mov [dmg_y1], edx
    mov byte [dmg_valid], 1
    jmp .da_done
.da_union:
    cmp eax, [dmg_x0]
    jge .da_u1
    mov [dmg_x0], eax
.da_u1:
    cmp ebx, [dmg_y0]
    jge .da_u2
    mov [dmg_y0], ebx
.da_u2:
    cmp ecx, [dmg_x1]
    jle .da_u3
    mov [dmg_x1], ecx
.da_u3:
    cmp edx, [dmg_y1]
    jle .da_done
    mov [dmg_y1], edx
.da_done:
    pop ebx
    pop eax
    pop ebp
    ret

full_damage:
    mov dword [dmg_x0], 0
    mov dword [dmg_y0], 0
    mov dword [dmg_x1], SCREEN_W
    mov dword [dmg_y1], SCREEN_H
    mov byte [dmg_valid], 1
    ret

; damage_win: EDI = window struct -> damage the whole window rect
damage_win:
    mov eax, [edi + W_Y]
    add eax, [edi + W_H]
    push eax
    mov eax, [edi + W_X]
    add eax, [edi + W_W]
    push eax
    push dword [edi + W_Y]
    push dword [edi + W_X]
    call damage_add
    add esp, 16
    ret

; damage_win_title: EDI = window struct -> damage only the title bar
damage_win_title:
    mov eax, [edi + W_Y]
    add eax, TITLE_H
    push eax
    mov eax, [edi + W_X]
    add eax, [edi + W_W]
    push eax
    push dword [edi + W_Y]
    push dword [edi + W_X]
    call damage_add
    add esp, 16
    ret

; damage_menu: the start-menu popup rect
damage_menu:
    push dword SM_Y+SM_H
    push dword SM_X+SM_W
    push dword SM_Y
    push dword SM_X
    call damage_add
    add esp, 16
    ret

; ---------------------------------------------------------------------
;  Static background layer (BG_BASE): wallpaper + desktop icons + panel.
;  Painted once at boot; compose_damage() copies pieces of it into the
;  scene.  The clock text is drawn separately (it changes every second).
; ---------------------------------------------------------------------
draw_panel_bg:
    fill_rect_call BG_BASE, SCREEN_W, SCREEN_H, 0, PANEL_Y, SCREEN_W, PANEL_H, 0x00141A33
    fill_rect_call BG_BASE, SCREEN_W, SCREEN_H, 0, PANEL_Y, SCREEN_W, 2, 0x0038BDF8
    sprite_blit_call icons32, BG_BASE, SCREEN_W, SCREEN_H, 12, PANEL_Y+9, 32, 32
    ret

draw_cursor:
    mov eax, [mouse_x]
    mov edx, [mouse_y]
    sprite_blit_call cursor_img, [lfb_base], SCREEN_W, SCREEN_H, eax, edx, CURSOR_W, CURSOR_H
    ret

; ---------------------------------------------------------------------
draw_desktop_icons:
    xor ebx, ebx
.dicon:
    cmp ebx, desk_n
    jae .dicon_done
    movzx eax, byte [desk_icon_ids + ebx]
    imul eax, eax, 48*48*4
    add eax, icons48
    mov edx, ebx
    imul edx, edx, DI_STEP
    add edx, DI_Y0
    sprite_blit_call eax, BG_BASE, SCREEN_W, SCREEN_H, DI_X, edx, 48, 48
    ; label pointer -> scratch
    mov eax, ebx
    shl eax, 2
    add eax, desk_labels
    mov eax, [eax]
    mov [di_lbl], eax
    ; text width
    push dword [di_lbl]
    push dword font_ui
    call text_width
    add esp, 8
    ; x = DI_X + (48 - width)/2
    mov ecx, 48
    sub ecx, eax
    sar ecx, 1
    add ecx, DI_X
    mov [di_lx], ecx
    ; y
    mov ecx, ebx
    imul ecx, ecx, DI_STEP
    add ecx, DI_Y0 + 52
    mov [di_ly], ecx
    ; soft drop shadow + label (keeps text readable over the wallpaper)
    mov eax, [di_lx]
    inc eax
    mov [di_sx], eax
    mov eax, [di_ly]
    inc eax
    mov [di_sy], eax
    draw_text_call font_ui, BG_BASE, SCREEN_W, SCREEN_H, [di_sx], [di_sy], 0x000A0F1E, [di_lbl]
    draw_text_call font_ui, BG_BASE, SCREEN_W, SCREEN_H, [di_lx], [di_ly], 0x00F8FAFC, [di_lbl]
    inc ebx
    jmp .dicon
.dicon_done:
    ret
di_lbl dd 0
di_lx  dd 0
di_ly  dd 0
di_sx  dd 0
di_sy  dd 0

; ---------------------------------------------------------------------
;  app_title_ptr: EAX = app_id -> EAX = title string ptr
; ---------------------------------------------------------------------
app_title_ptr:
    cmp eax, APP_TERM
    jne .at1
    mov eax, s_ttl_term
    ret
.at1:
    cmp eax, APP_PAINT
    jne .at2
    mov eax, s_ttl_paint
    ret
.at2:
    cmp eax, APP_MUSIC
    jne .at3
    mov eax, s_ttl_music
    ret
.at3:
    cmp eax, APP_DEMOS
    jne .at4
    mov eax, s_ttl_demos
    ret
.at4:
    cmp eax, APP_SETTINGS
    jne .at5
    mov eax, s_ttl_settings
    ret
.at5:
    mov eax, s_ttl_about
    ret

; ---------------------------------------------------------------------
;  open_window(app_id): cdecl 1 arg. Finds free slot, cascades, renders.
; ---------------------------------------------------------------------
open_window:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    movzx ebx, byte [ebp+8]        ; app_id
    ; if this app already has an open window, restore + focus it instead
    xor esi, esi
.ow_exist:
    cmp esi, MAX_WIN
    jae .ow_find
    mov edi, esi
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .ow_ennext
    cmp byte [edi + W_APP], bl
    jne .ow_ennext
    mov byte [edi + W_MIN], 0      ; un-minimise
    call focus_window              ; activates it (damages title bars)
    call damage_win                ; body becomes visible again
    jmp .ow_done
.ow_ennext:
    inc esi
    jmp .ow_exist
.ow_done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
    ; find free slot
.ow_find:
    xor esi, esi
.ow_fs:
    cmp esi, MAX_WIN
    jae .ow_none
    mov edi, esi
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .ow_use
    inc esi
    jmp .ow_fs
.ow_none:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
.ow_use:
    ; zero the struct
    push edi
    mov ecx, W_SIZE/4
    xor eax, eax
.ow_clr:
    mov [edi], eax
    add edi, 4
    dec ecx
    jnz .ow_clr
    pop edi
    ; cascade position
    mov eax, [cascade_n]
    and eax, 7
    inc dword [cascade_n]
    shl eax, 2
    mov ecx, casc_x
    add ecx, eax
    mov ecx, [ecx]
    mov [edi + W_X], ecx
    mov ecx, casc_y
    add ecx, eax
    mov ecx, [ecx]
    mov [edi + W_Y], ecx
    ; size + buffer
    mov dword [edi + W_W], 640
    mov dword [edi + W_H], 440
    mov ecx, esi
    imul ecx, ecx, WIN_STRIDE
    add ecx, WIN_BASE
    mov [edi + W_BUF], ecx
    ; app + title
    mov [edi + W_APP], bl
    mov eax, ebx
    call app_title_ptr
    mov [edi + W_TITLE], eax
    ; flags: open, not min
    mov byte [edi + W_OPEN], 1
    mov byte [edi + W_MIN], 0
    ; deactivate all (damage title bar of a previously active window),
    ; then activate this one
    xor ecx, ecx
.ow_deact:
    cmp ecx, MAX_WIN
    jae .ow_deact_done
    mov edx, ecx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_ACTIVE], 0
    je .ow_deact_next
    mov byte [edx + W_ACTIVE], 0
    cmp byte [edx + W_OPEN], 0
    je .ow_deact_next
    cmp byte [edx + W_MIN], 0
    jne .ow_deact_next
    push ecx
    push edx
    push edi
    mov edi, edx
    call damage_win_title
    pop edi
    pop edx
    pop ecx
.ow_deact_next:
    inc ecx
    jmp .ow_deact
.ow_deact_done:
    mov byte [edi + W_ACTIVE], 1
    ; render content into buffer
    mov eax, [edi + W_APP]
    push eax                      ; app_id
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax                      ; bh
    mov eax, [edi + W_W]
    push eax                      ; bw
    mov eax, [edi + W_BUF]
    push eax                      ; buf
    call render_window
    add esp, 16
    call damage_win
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; close_window: EDI = window struct
close_window:
    call damage_win
    mov byte [edi + W_OPEN], 0
    cmp byte [edi + W_APP], APP_MUSIC
    jne .cw_done
    mov byte [mus_on], 0
    call stop_speaker
.cw_done:
    ret

; focus_window: EDI = window struct. Activates it and deactivates the
; others; only the affected title bars are damaged (no full repaint).
focus_window:
    cmp byte [edi + W_ACTIVE], 0
    jne .fw_ret
    push esi
    push edx
    xor esi, esi
.fw:
    cmp esi, MAX_WIN
    jae .fw_done
    mov edx, esi
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_ACTIVE], 0
    je .fw_next
    mov byte [edx + W_ACTIVE], 0
    cmp byte [edx + W_OPEN], 0
    je .fw_next
    cmp byte [edx + W_MIN], 0
    jne .fw_next
    push edi
    mov edi, edx
    call damage_win_title
    pop edi
.fw_next:
    inc esi
    jmp .fw
.fw_done:
    mov byte [edi + W_ACTIVE], 1
    call damage_win_title
    pop edx
    pop esi
.fw_ret:
    ret

; ---------------------------------------------------------------------
;  draw_desktop_clock_rc: big clock + date drawn on the wallpaper (under
;  windows) into the clipped render rect.  Skipped when Settings hides it
;  or when the damaged rect does not touch the clock box.
; ---------------------------------------------------------------------
draw_desktop_clock_rc:
    cmp byte [g_show_dclk], 0
    je .ddc_done
    mov eax, [rc_x]
    cmp eax, DCLK_X0 + DCLK_W
    jge .ddc_done
    mov eax, [rc_x]
    add eax, [rc_w]
    cmp eax, DCLK_X0
    jle .ddc_done
    mov eax, [rc_y]
    cmp eax, DCLK_Y0 + DCLK_H
    jge .ddc_done
    mov eax, [rc_y]
    add eax, [rc_h]
    cmp eax, DCLK_Y0
    jle .ddc_done
    ; group width: time + 14 + seconds, centred on the screen
    push dword bigt_buf
    push dword font_clock
    call text_width_clock
    add esp, 8
    mov [ddc_tw], eax
    push dword sec_buf
    push dword font_big
    call text_width
    add esp, 8
    mov [ddc_sw], eax
    add eax, [ddc_tw]
    add eax, 14
    mov ecx, SCREEN_W
    sub ecx, eax
    sar ecx, 1
    mov [ddc_tx], ecx
    add ecx, [ddc_tw]
    add ecx, 14
    mov [ddc_sx], ecx
    ; vertical layout (time 112px ink 42..122, seconds 30px ink 12..33,
    ; date 20px ink 7..27): block ink 510..630 centred in DCLK 470..670
    mov dword [ddc_ty], DCLK_Y0 - 2
    mov dword [ddc_sy], DCLK_Y0 + 87
    mov dword [ddc_dy], DCLK_Y0 + 133
    ; date centred
    push dword datebuf
    push dword font_date
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    sar ecx, 1
    mov [ddc_dx], ecx
    ; ---- big time shadow + main ----
    mov eax, [ddc_tx]
    add eax, 3
    sub eax, [rc_x]
    mov [ddc_x], eax
    mov eax, [ddc_ty]
    add eax, 4
    sub eax, [rc_y]
    mov [ddc_y], eax
    draw_text_clock_call font_clock, [rc_ptr], [rc_w], [rc_h], [ddc_x], [ddc_y], 0x000A0F1E, bigt_buf
    mov eax, [ddc_tx]
    sub eax, [rc_x]
    mov [ddc_x], eax
    mov eax, [ddc_ty]
    sub eax, [rc_y]
    mov [ddc_y], eax
    draw_text_clock_call font_clock, [rc_ptr], [rc_w], [rc_h], [ddc_x], [ddc_y], 0x00F8FAFC, bigt_buf
    ; ---- seconds shadow + accent ----
    mov eax, [ddc_sx]
    add eax, 2
    sub eax, [rc_x]
    mov [ddc_x], eax
    mov eax, [ddc_sy]
    add eax, 3
    sub eax, [rc_y]
    mov [ddc_y], eax
    draw_text_call font_big, [rc_ptr], [rc_w], [rc_h], [ddc_x], [ddc_y], 0x000A0F1E, sec_buf
    mov eax, [ddc_sx]
    sub eax, [rc_x]
    mov [ddc_x], eax
    mov eax, [ddc_sy]
    sub eax, [rc_y]
    mov [ddc_y], eax
    draw_text_call font_big, [rc_ptr], [rc_w], [rc_h], [ddc_x], [ddc_y], 0x007DD3FC, sec_buf
    ; ---- date shadow + light text ----
    mov eax, [ddc_dx]
    add eax, 2
    sub eax, [rc_x]
    mov [ddc_x], eax
    mov eax, [ddc_dy]
    add eax, 2
    sub eax, [rc_y]
    mov [ddc_y], eax
    draw_text_call font_date, [rc_ptr], [rc_w], [rc_h], [ddc_x], [ddc_y], 0x000A0F1E, datebuf
    mov eax, [ddc_dx]
    sub eax, [rc_x]
    mov [ddc_x], eax
    mov eax, [ddc_dy]
    sub eax, [rc_y]
    mov [ddc_y], eax
    draw_text_call font_date, [rc_ptr], [rc_w], [rc_h], [ddc_x], [ddc_y], 0x00E2E8F0, datebuf
.ddc_done:
    ret
ddc_tw dd 0
ddc_sw dd 0
ddc_tx dd 0
ddc_ty dd 0
ddc_sx dd 0
ddc_sy dd 0
ddc_dx dd 0
ddc_dy dd 0
ddc_x  dd 0
ddc_y  dd 0

; ---------------------------------------------------------------------
;  draw_dclk_cached: blit the desktop clock from its cached layer.
;  The clock (wallpaper box + big time + seconds + date) is rendered once
;  into DCLK_BASE whenever dclk_dirty is set (1 Hz tick, wallpaper change,
;  clock toggle) and then only copied, so dragging windows over the clock
;  stays fast.
; ---------------------------------------------------------------------
draw_dclk_cached:
    cmp byte [g_show_dclk], 0
    je .dcc_ret
    mov eax, [rc_x]
    cmp eax, DCLK_X0 + DCLK_W
    jge .dcc_ret
    add eax, [rc_w]
    cmp eax, DCLK_X0
    jle .dcc_ret
    mov eax, [rc_y]
    cmp eax, DCLK_Y0 + DCLK_H
    jge .dcc_ret
    add eax, [rc_h]
    cmp eax, DCLK_Y0
    jle .dcc_ret
    cmp byte [dclk_dirty], 0
    je .dcc_blit
    ; save the current clipped-rect view
    push dword [rc_x]
    push dword [rc_y]
    push dword [rc_w]
    push dword [rc_h]
    push dword [rc_ptr]
    ; wallpaper box BG_BASE -> DCLK_BASE
    mov eax, DCLK_Y0 * SCREEN_W + DCLK_X0
    shl eax, 2
    add eax, BG_BASE
    push dword DCLK_H
    push dword DCLK_W
    push dword DCLK_W
    push dword SCREEN_W
    push dword DCLK_BASE
    push eax
    call blit_rect
    add esp, 24
    ; render clock text into the cache using the clipped-rect globals
    mov dword [rc_x], DCLK_X0
    mov dword [rc_y], DCLK_Y0
    mov dword [rc_w], DCLK_W
    mov dword [rc_h], DCLK_H
    mov dword [rc_ptr], DCLK_BASE
    call draw_desktop_clock_rc
    pop dword [rc_ptr]
    pop dword [rc_h]
    pop dword [rc_w]
    pop dword [rc_y]
    pop dword [rc_x]
    mov byte [dclk_dirty], 0
.dcc_blit:
    ; intersect the damaged rect with the clock box
    mov eax, [rc_x]
    cmp eax, DCLK_X0
    jge .dcc_x0ok
    mov eax, DCLK_X0
.dcc_x0ok:
    mov [dcc_x0], eax
    mov eax, [rc_x]
    add eax, [rc_w]
    cmp eax, DCLK_X0 + DCLK_W
    jle .dcc_x1ok
    mov eax, DCLK_X0 + DCLK_W
.dcc_x1ok:
    mov [dcc_x1], eax
    mov eax, [rc_y]
    cmp eax, DCLK_Y0
    jge .dcc_y0ok
    mov eax, DCLK_Y0
.dcc_y0ok:
    mov [dcc_y0], eax
    mov eax, [rc_y]
    add eax, [rc_h]
    cmp eax, DCLK_Y0 + DCLK_H
    jle .dcc_y1ok
    mov eax, DCLK_Y0 + DCLK_H
.dcc_y1ok:
    mov [dcc_y1], eax
    mov eax, [dcc_x1]
    sub eax, [dcc_x0]
    mov [dcc_w], eax
    mov eax, [dcc_y1]
    sub eax, [dcc_y0]
    mov [dcc_h], eax
    ; src = DCLK_BASE + ((y0-DCLK_Y0)*DCLK_W + (x0-DCLK_X0))*4
    mov eax, [dcc_y0]
    sub eax, DCLK_Y0
    imul eax, DCLK_W
    mov edx, [dcc_x0]
    sub edx, DCLK_X0
    add eax, edx
    shl eax, 2
    add eax, DCLK_BASE
    ; dst = rc_ptr + ((y0-rc_y)*rc_w + (x0-rc_x))*4
    mov edx, [dcc_y0]
    sub edx, [rc_y]
    imul edx, [rc_w]
    mov ecx, [dcc_x0]
    sub ecx, [rc_x]
    add edx, ecx
    shl edx, 2
    add edx, [rc_ptr]
    push dword [dcc_h]
    push dword [dcc_w]
    push dword [rc_w]
    push dword DCLK_W
    push edx
    push eax
    call blit_rect
    add esp, 24
.dcc_ret:
    ret
dcc_x0 dd 0
dcc_x1 dd 0
dcc_y0 dd 0
dcc_y1 dd 0
dcc_w  dd 0
dcc_h  dd 0

; ---------------------------------------------------------------------
;  draw_windows_rc: composite open, non-minimised windows into the
;  clipped render rect (rc_ptr / rc_w / rc_h at screen offset rc_x/rc_y).
;  Only the part of each window inside the damage box is drawn.
; ---------------------------------------------------------------------
draw_windows_rc:
    xor ebx, ebx
.dw:
    cmp ebx, MAX_WIN
    jae .dw_done
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .dw_next
    cmp byte [edi + W_MIN], 0
    jne .dw_next
    ; whole-window intersect with damage box -> skip if disjoint
    mov eax, [edi + W_X]
    mov ecx, eax
    add ecx, [edi + W_W]
    cmp ecx, [rc_x]
    jle .dw_next
    cmp eax, [dmg_x1]
    jge .dw_next
    mov eax, [edi + W_Y]
    mov ecx, eax
    add ecx, [edi + W_H]
    cmp ecx, [rc_y]
    jle .dw_next
    cmp eax, [dmg_y1]
    jge .dw_next
    ; window origin in rect coords
    mov eax, [edi + W_X]
    sub eax, [rc_x]
    mov [dw_ox], eax
    mov eax, [edi + W_Y]
    sub eax, [rc_y]
    mov [dw_oy], eax
    ; --- title bar: only if it intersects the damage box ---
    mov eax, [edi + W_Y]
    add eax, TITLE_H
    cmp eax, [rc_y]
    jle .dw_content
    mov eax, [edi + W_Y]
    cmp eax, [dmg_y1]
    jge .dw_content
    mov edx, 0x00111827
    cmp byte [edi + W_ACTIVE], 0
    je .dw_tb
    mov edx, 0x001E293B
.dw_tb:
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_oy], [edi+W_W], TITLE_H, edx
    ; active window: accent underline at the bottom of the title bar
    cmp byte [edi + W_ACTIVE], 0
    je .dw_noacc
    mov eax, [dw_oy]
    add eax, TITLE_H - 2
    mov [dw_ay], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_ay], [edi+W_W], 2, 0x0038BDF8
.dw_noacc:
    ; title text
    mov eax, [dw_ox]
    add eax, 14
    mov [dw_tx], eax
    mov eax, [dw_oy]
    add eax, 9
    mov [dw_ty], eax
    push dword [edi + W_TITLE]
    push dword 0x00E5E7EB
    push dword [dw_ty]
    push dword [dw_tx]
    push dword [rc_h]
    push dword [rc_w]
    push dword [rc_ptr]
    push dword font_bold
    call draw_text
    add esp, 32
    ; close button (x + w - 38, y + 4, 32x32)
    mov eax, [dw_ox]
    add eax, [edi + W_W]
    sub eax, 38
    mov [dw_cbx], eax
    mov eax, [dw_oy]
    add eax, 4
    mov [dw_cby], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_cbx], [dw_cby], 32, 32, 0x007F1D1D
    ; X glyph: two diagonals
    mov eax, [dw_cbx]
    add eax, 9
    mov [dw_l0], eax
    mov eax, [dw_cby]
    add eax, 9
    mov [dw_l1], eax
    mov eax, [dw_cbx]
    add eax, 23
    mov [dw_l2], eax
    mov eax, [dw_cby]
    add eax, 23
    mov [dw_l3], eax
    draw_line_call [rc_ptr], [rc_w], [rc_h], [dw_l0], [dw_l1], [dw_l2], [dw_l3], 0x00FCA5A5
    mov eax, [dw_cbx]
    add eax, 23
    mov [dw_l0], eax
    mov eax, [dw_cby]
    add eax, 9
    mov [dw_l1], eax
    mov eax, [dw_cbx]
    add eax, 9
    mov [dw_l2], eax
    mov eax, [dw_cby]
    add eax, 23
    mov [dw_l3], eax
    draw_line_call [rc_ptr], [rc_w], [rc_h], [dw_l0], [dw_l1], [dw_l2], [dw_l3], 0x00FCA5A5
    ; minimise button (x + w - 74, y + 4, 32x32)
    mov eax, [dw_ox]
    add eax, [edi + W_W]
    sub eax, 74
    mov [dw_cbx], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_cbx], [dw_cby], 32, 32, 0x00334155
    mov eax, [dw_cbx]
    add eax, 8
    mov [dw_l0], eax
    mov eax, [dw_cby]
    add eax, 22
    mov [dw_l1], eax
    mov eax, [dw_l0]
    add eax, 16
    mov [dw_l2], eax
    draw_line_call [rc_ptr], [rc_w], [rc_h], [dw_l0], [dw_l1], [dw_l2], [dw_l1], 0x00CBD5E1
    ; --- content: blit intersection(W_BUF content rect, damage box) ---
.dw_content:
    mov eax, [edi + W_X]
    cmp eax, [rc_x]
    jge .dc_x0
    mov eax, [rc_x]
.dc_x0:
    mov [dw_ix0], eax
    mov eax, [edi + W_X]
    add eax, [edi + W_W]
    cmp eax, [dmg_x1]
    jle .dc_x1
    mov eax, [dmg_x1]
.dc_x1:
    mov [dw_ix1], eax
    mov eax, [edi + W_Y]
    add eax, TITLE_H
    cmp eax, [rc_y]
    jge .dc_y0
    mov eax, [rc_y]
.dc_y0:
    mov [dw_iy0], eax
    mov eax, [edi + W_Y]
    add eax, [edi + W_H]
    cmp eax, [dmg_y1]
    jle .dc_y1
    mov eax, [dmg_y1]
.dc_y1:
    mov [dw_iy1], eax
    mov eax, [dw_ix1]
    sub eax, [dw_ix0]
    jle .dw_next
    mov [dw_w], eax
    mov eax, [dw_iy1]
    sub eax, [dw_iy0]
    jle .dw_next
    mov [dw_h], eax
    ; src = W_BUF + ((iy0 - (W_Y+TITLE_H)) * W_W + (ix0 - W_X)) * 4
    mov eax, [dw_iy0]
    sub eax, [edi + W_Y]
    sub eax, TITLE_H
    imul eax, [edi + W_W]
    mov ecx, [dw_ix0]
    sub ecx, [edi + W_X]
    add eax, ecx
    shl eax, 2
    add eax, [edi + W_BUF]
    mov [dw_src], eax
    ; dst = rc_ptr + ((iy0 - rc_y) * rc_w + (ix0 - rc_x)) * 4   (packed rect)
    mov eax, [dw_iy0]
    sub eax, [rc_y]
    imul eax, [rc_w]
    mov ecx, [dw_ix0]
    sub ecx, [rc_x]
    add eax, ecx
    shl eax, 2
    add eax, [rc_ptr]
    mov [dw_dst], eax
    push dword [dw_h]
    push dword [dw_w]
    push dword [rc_w]             ; dst_stride = packed rect width
    push dword [edi + W_W]        ; src_stride = window content stride
    push dword [dw_dst]
    push dword [dw_src]
    call blit_rect
    add esp, 24
    ; 1 px frame around the window (subtle, clipped by the damage rect)
    mov eax, [dw_ox]
    add eax, [edi + W_W]
    dec eax
    mov [dw_l0], eax              ; right column
    mov eax, [dw_oy]
    add eax, TITLE_H
    mov [dw_l1], eax              ; content top
    mov eax, [dw_oy]
    add eax, [edi + W_H]
    dec eax
    mov [dw_l2], eax              ; bottom row
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    mov [dw_l3], eax              ; content height
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_l1], 1, [dw_l3], 0x00334155
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_l0], [dw_l1], 1, [dw_l3], 0x00334155
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_l2], [edi+W_W], 1, 0x00334155
.dw_next:
    inc ebx
    jmp .dw
.dw_done:
    ret
dw_ox dd 0
dw_oy dd 0
dw_ay dd 0
dw_tx dd 0
dw_ty dd 0
dw_cbx dd 0
dw_cby dd 0
dw_l0 dd 0
dw_l1 dd 0
dw_l2 dd 0
dw_l3 dd 0
dw_ix0 dd 0
dw_iy0 dd 0
dw_ix1 dd 0
dw_iy1 dd 0
dw_w  dd 0
dw_h  dd 0
dw_src dd 0
dw_dst dd 0

; ---------------------------------------------------------------------
;  draw_start_menu_rc: start menu into the clipped render rect
; ---------------------------------------------------------------------
draw_start_menu_rc:
    mov eax, SM_X
    sub eax, [rc_x]
    mov [sm_dx], eax
    mov eax, SM_Y
    sub eax, [rc_y]
    mov [sm_dy], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], SM_W, SM_H, 0x001E293B
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], SM_W, 3, 0x0038BDF8
    ; 1 px outline (left / right / bottom)
    mov eax, [sm_dx]
    add eax, SM_W - 1
    mov [sm_br], eax
    mov eax, [sm_dy]
    add eax, SM_H - 1
    mov [sm_bb], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], 1, SM_H, 0x00334155
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_br], [sm_dy], 1, SM_H, 0x00334155
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_bb], SM_W, 1, 0x00334155
    xor ebx, ebx
.sm:
    cmp ebx, SM_ITEMS
    jae .sm_done
    ; icon (32px)
    movzx eax, byte [sm_icon_ids + ebx]
    imul eax, eax, 32*32*4
    add eax, icons32
    mov ecx, ebx
    imul ecx, ecx, SM_ITEM_H
    add ecx, SM_Y + 12
    sub ecx, [rc_y]
    mov edx, SM_X + 12
    sub edx, [rc_x]
    sprite_blit_call eax, [rc_ptr], [rc_w], [rc_h], edx, ecx, 32, 32
    ; label
    mov eax, ebx
    shl eax, 2
    add eax, sm_labels
    mov eax, [eax]
    mov [sm_lbl], eax
    mov ecx, ebx
    imul ecx, ecx, SM_ITEM_H
    add ecx, SM_Y + 18
    sub ecx, [rc_y]
    mov [sm_ly], ecx
    mov eax, SM_X + 56
    sub eax, [rc_x]
    mov [sm_lx], eax
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [sm_lx], [sm_ly], 0x00E5E7EB, [sm_lbl]
    inc ebx
    jmp .sm
.sm_done:
    ret
sm_lbl dd 0
sm_ly  dd 0
sm_lx  dd 0
sm_dx  dd 0
sm_dy  dd 0
sm_br  dd 0
sm_bb  dd 0

; ---------------------------------------------------------------------
;  handle_keys: drain the IRQ1 keyboard queue and route each key to the
;  active window (Terminal / Settings).  Cursor is already hidden.
; ---------------------------------------------------------------------
handle_keys:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
.hk_loop:
    call kbd_next_key
    cmp eax, -1
    je .hk_done
    mov ebx, eax
    xor ecx, ecx
.hk_find:
    cmp ecx, MAX_WIN
    jae .hk_loop
    mov edi, ecx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_ACTIVE], 0
    je .hk_next
    cmp byte [edi + W_OPEN], 0
    je .hk_next
    cmp byte [edi + W_MIN], 0
    jne .hk_next
    movzx eax, byte [edi + W_APP]
    cmp eax, APP_TERM
    je .hk_term
    cmp eax, APP_SETTINGS
    je .hk_settings
    jmp .hk_loop
.hk_term:
    mov eax, ebx
    call app_term_key
    cmp byte [term_do_reboot], 0
    jne .hk_reboot
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_term
    add esp, 12
    call blit_win_content
    jmp .hk_loop
.hk_reboot:
    mov byte [term_do_reboot], 0
    call soft_restart
    jmp .hk_done
.hk_settings:
    mov eax, ebx
    call app_settings_key
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_settings
    add esp, 12
    call blit_win_content
    jmp .hk_loop
.hk_next:
    inc ecx
    jmp .hk_find
.hk_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; ---------------------------------------------------------------------
;  handle_input: drag + clicks
; ---------------------------------------------------------------------
handle_input:
    ; --- drag ---
    cmp byte [mouse_lbtn], 0
    jne .hi_drag
    mov dword [drag_win], -1
    jmp .hi_click
.hi_drag:
    cmp dword [drag_win], -1
    jl .hi_click
    mov edi, [drag_win]
    imul edi, edi, W_SIZE
    add edi, win_table
    call damage_win                ; damage the window at its OLD position
    mov eax, [mouse_x]
    sub eax, [drag_ox]
    mov [edi + W_X], eax
    mov eax, [mouse_y]
    sub eax, [drag_oy]
    mov [edi + W_Y], eax
    ; clamp: keep on screen, above panel
    cmp dword [edi + W_X], 0
    jge .hi_cx1
    mov dword [edi + W_X], 0
.hi_cx1:
    mov eax, [edi + W_X]
    add eax, [edi + W_W]
    cmp eax, SCREEN_W
    jle .hi_cx2
    mov eax, SCREEN_W
    sub eax, [edi + W_W]
    mov [edi + W_X], eax
.hi_cx2:
    cmp dword [edi + W_Y], 0
    jge .hi_cy1
    mov dword [edi + W_Y], 0
.hi_cy1:
    mov eax, [edi + W_H]
    neg eax
    add eax, PANEL_Y          ; eax = PANEL_Y - W_H (max y)
    cmp dword [edi + W_Y], eax
    jle .hi_cy2
    mov [edi + W_Y], eax
.hi_cy2:
    call damage_win                ; damage the window at its NEW position
    jmp .hi_click

.hi_click:
    cmp byte [mouse_lpress], 0
    je .hi_done
    ; --- start menu open? ---
    cmp byte [start_menu_open], 0
    je .hi_menu_closed
    call sm_hit
    jmp .hi_done
.hi_menu_closed:
    ; --- start button (panel x 8..52, y PANEL_Y+4..H) ---
    mov eax, [mouse_x]
    cmp eax, 8
    jb .hi_notstart
    cmp eax, 52
    jae .hi_notstart
    mov eax, [mouse_y]
    cmp eax, PANEL_Y+2
    jb .hi_notstart
    xor byte [start_menu_open], 1
    call damage_menu
    jmp .hi_done
.hi_notstart:
    ; --- windows, front (high slot) to back ---
    mov ebx, MAX_WIN
.hi_w:
    dec ebx
    jl .hi_icons
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .hi_w
    cmp byte [edi + W_MIN], 0
    jne .hi_w
    ; inside window bounds?
    mov eax, [mouse_x]
    mov ecx, [edi + W_X]
    sub eax, ecx
    jl .hi_w                    ; left of window
    mov edx, [edi + W_W]
    cmp eax, edx
    jge .hi_w                   ; right of window
    mov eax, [mouse_y]
    mov ecx, [edi + W_Y]
    sub eax, ecx
    jl .hi_w                    ; above window
    mov edx, [edi + W_H]
    cmp eax, edx
    jge .hi_w                   ; below window
    ; inside: focus it
    call focus_window
    ; close button?
    mov eax, [mouse_x]
    mov ecx, [edi + W_X]
    add ecx, [edi + W_W]
    sub ecx, 38                 ; close x0
    sub eax, ecx
    jl .hi_w_nocl
    cmp eax, 32
    jge .hi_w_nocl
    mov eax, [mouse_y]
    mov ecx, [edi + W_Y]
    add ecx, 4
    sub eax, ecx
    jl .hi_w_nocl
    cmp eax, 32
    jge .hi_w_nocl
    call close_window
    jmp .hi_done
.hi_w_nocl:
    ; minimise button?
    mov eax, [mouse_x]
    mov ecx, [edi + W_X]
    add ecx, [edi + W_W]
    sub ecx, 74
    sub eax, ecx
    jl .hi_w_nomin
    cmp eax, 32
    jge .hi_w_nomin
    mov eax, [mouse_y]
    mov ecx, [edi + W_Y]
    add ecx, 4
    sub eax, ecx
    jl .hi_w_nomin
    cmp eax, 32
    jge .hi_w_nomin
    call damage_win
    mov byte [edi + W_MIN], 1
    jmp .hi_done
.hi_w_nomin:
    ; title bar? -> start drag
    mov eax, [mouse_y]
    mov ecx, [edi + W_Y]
    sub eax, ecx
    cmp eax, TITLE_H
    jge .hi_w_content
    mov [drag_win], ebx
    mov eax, [mouse_x]
    sub eax, [edi + W_X]
    mov [drag_ox], eax
    mov eax, [mouse_y]
    sub eax, [edi + W_Y]
    mov [drag_oy], eax
    jmp .hi_done
.hi_w_content:
    ; content click: local coords -> app handler (Paint/Demos/Music)
    mov eax, [mouse_x]
    sub eax, [edi + W_X]
    mov [click_lx], eax
    mov eax, [mouse_y]
    sub eax, [edi + W_Y]
    sub eax, TITLE_H
    mov [click_ly], eax
    movzx eax, byte [edi + W_APP]
    cmp eax, APP_PAINT
    je .hc_paint
    cmp eax, APP_DEMOS
    je .hc_demos
    cmp eax, APP_MUSIC
    je .hc_music
    cmp eax, APP_SETTINGS
    je .hc_settings
    jmp .hi_done
.hc_settings:
    call app_settings_click
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_settings
    add esp, 12
    call blit_win_content
    jmp .hi_done
.hc_paint:
    call app_paint_click
    jmp .hi_done
.hc_demos:
    call app_demos_click
    jmp .hi_done
.hc_music:
    call app_music_click
    ; redraw now so playlist/button feedback is immediate even when the
    ; animation clock is paused by Settings
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_music_anim
    add esp, 12
    call blit_win_content
    jmp .hi_done
    ; --- desktop icons ---
.hi_icons:
    mov ebx, 0
.hi_ic:
    cmp ebx, desk_n
    jae .hi_done
    ; icon box: x DI_X..DI_X+48, y (DI_Y0+i*DI_STEP)..+48
    mov eax, [mouse_x]
    sub eax, DI_X
    jl .hi_ic_next
    cmp eax, 48
    jge .hi_ic_next
    mov ecx, ebx
    imul ecx, ecx, DI_STEP
    add ecx, DI_Y0
    mov eax, [mouse_y]
    sub eax, ecx
    jl .hi_ic_next
    cmp eax, 48
    jge .hi_ic_next
    ; launch this icon's app
    movzx eax, byte [desk_app_ids + ebx]
    push eax
    call open_window
    add esp, 4
    jmp .hi_done
.hi_ic_next:
    inc ebx
    jmp .hi_ic
.hi_done:
    ret

; ---------------------------------------------------------------------
;  sm_hit: click inside start menu -> execute item
; ---------------------------------------------------------------------
sm_hit:
    mov eax, [mouse_x]
    cmp eax, SM_X
    jb .sm_close
    cmp eax, SM_X + SM_W
    jae .sm_close
    mov eax, [mouse_y]
    cmp eax, SM_Y
    jb .sm_close
    cmp eax, SM_Y + SM_H
    jae .sm_close
    ; item index
    mov eax, [mouse_y]
    sub eax, SM_Y
    sub eax, 6
    xor edx, edx
    mov ecx, SM_ITEM_H
    div ecx
    cmp eax, SM_ITEMS
    jae .sm_close
    movzx ebx, byte [sm_app_ids + eax]
    mov byte [start_menu_open], 0
    call damage_menu
    cmp ebx, 200
    je .sm_restart
    cmp ebx, 201
    je .sm_shutdown
    push ebx
    call open_window
    add esp, 4
    ret
.sm_restart:
    jmp soft_restart
.sm_shutdown:
    call shutdown_screen
    cli
    jmp $
.sm_close:
    mov byte [start_menu_open], 0
    call damage_menu
    ret

; ---------------------------------------------------------------------
;  soft_restart: "Restart" from the Start menu. Resets the desktop and
;  all apps in place (window list cleared, wallpaper/scene redrawn,
;  music stopped) WITHOUT a machine reset.  The mouse pointer stays
;  where it is, so the host mouse grab is preserved (a hardware reset
;  made QEMU's GTK grab stop tracking the pointer outside the window).
; ---------------------------------------------------------------------
soft_restart:
    push eax
    push ecx
    push edi
    mov byte [mus_on], 0
    call stop_speaker
    mov byte [demos_scene], 0
    mov byte [demos_init], 0
    mov byte [mus_song], 0
    mov word [mus_pos], 0
    mov word [mus_note_ctr], 0
    mov word [cur_div], 0
    mov byte [paint_sel], 0
    mov dword [paint_color], 0x00111827
    mov byte [paint_dirty], 0
    call term_reset
    mov dword [settings_sel], 0
    ; clear window table
    mov edi, win_table
    mov ecx, (MAX_WIN*W_SIZE)/4
    xor eax, eax
.sr_clr:
    mov [edi], eax
    add edi, 4
    dec ecx
    jnz .sr_clr
    mov byte [start_menu_open], 0
    mov dword [drag_win], -1
    mov dword [cascade_n], 0
    mov byte [scene_dirty], 1
    pop edi
    pop ecx
    pop eax
    ret

; ---------------------------------------------------------------------
shutdown_screen:
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 0, 0, SCREEN_W, SCREEN_H, 0x00000000
    draw_text_call font_big, [lfb_base], SCREEN_W, SCREEN_H, 420, 340, 0x0038BDF8, s_ttl_shutdown
    ret
s_ttl_shutdown db "Shutting down...", 0

; ---------------------------------------------------------------------
;  Cursor handling: save-under buffer (cursor_bg) instead of a second
;  full-screen buffer.  cursor_hide restores what was under the cursor;
;  cursor_show captures the pixels now under the pointer and blends the
;  cursor sprite on top.  The main loop does:  hide -> redraw -> show.
; ---------------------------------------------------------------------
cursor_bg: times CURSOR_W*CURSOR_H dd 0

; cursor_hide: copy cursor_bg back to LFB at the previous cursor position
cursor_hide:
    mov eax, [prev_cx]
    mov edx, [prev_cy]
    imul edx, edx, SCREEN_W
    add edx, eax
    shl edx, 2                 ; byte offset
    mov esi, cursor_bg
    mov edi, [lfb_base]
    add edi, edx
    push dword CURSOR_H        ; h
    push dword CURSOR_W        ; w
    push dword SCREEN_W        ; dst_stride
    push dword CURSOR_W        ; src_stride (packed buffer)
    push edi                   ; dst
    push esi                   ; src
    call blit_rect
    add esp, 24
    ret

; cursor_show: save LFB pixels under (mouse_x, mouse_y) into cursor_bg,
; draw the cursor sprite there, and remember the position as "prev".
cursor_show:
    mov eax, [mouse_x]
    mov edx, [mouse_y]
    imul edx, edx, SCREEN_W
    add edx, eax
    shl edx, 2
    mov esi, [lfb_base]
    add esi, edx
    mov edi, cursor_bg
    push dword CURSOR_H
    push dword CURSOR_W
    push dword CURSOR_W        ; dst_stride (packed)
    push dword SCREEN_W        ; src_stride
    push edi
    push esi
    call blit_rect
    add esp, 24
    call draw_cursor
    mov eax, [mouse_x]
    mov [prev_cx], eax
    mov eax, [mouse_y]
    mov [prev_cy], eax
    ret

; ---------------------------------------------------------------------
;  compose_damage: re-composite ONLY the damaged box (dmg_*):
;    1) BG rect  -> packed rect buffer (RECT_BASE), stride rc_w
;    2) clipped windows, start menu, clock text drawn into that buffer
;    3) rect buffer -> LFB rect (stride SCREEN_W)
;  Everything is drawn through the clipped rect view (rc_ptr/rc_w/rc_h,
;  origin rc_x/rc_y) so the cost is proportional to the damaged area.
; ---------------------------------------------------------------------
compose_damage:
    mov eax, [dmg_x0]
    mov [rc_x], eax
    mov eax, [dmg_y0]
    mov [rc_y], eax
    mov eax, [dmg_x1]
    sub eax, [dmg_x0]
    mov [rc_w], eax
    mov eax, [dmg_y1]
    sub eax, [dmg_y0]
    mov [rc_h], eax
    mov dword [rc_ptr], RECT_BASE
    ; byte offset of rect origin in a SCREEN_W-strided buffer (BG / LFB)
    mov eax, [rc_y]
    imul eax, SCREEN_W
    add eax, [rc_x]
    shl eax, 2
    mov [cd_off], eax
    ; 1) BG rect -> packed rect buffer  (src_stride SCREEN_W, dst_stride rc_w)
    mov eax, BG_BASE
    add eax, [cd_off]
    push dword [rc_h]
    push dword [rc_w]
    push dword [rc_w]          ; dst_stride (rect buffer)
    push dword SCREEN_W        ; src_stride (BG)
    push dword RECT_BASE
    push eax
    call blit_rect
    add esp, 24
    ; 1b) desktop centre clock (under windows, clipped, from cache)
    call draw_dclk_cached
    ; 2) windows (clipped)
    call draw_windows_rc
    ; 3) start menu (clipped)
    cmp byte [start_menu_open], 0
    je .cd_nomenu
    call draw_start_menu_rc
.cd_nomenu:
    ; 4) clock text, only if the rect intersects the clock area
    mov eax, [rc_x]
    cmp eax, CLK_X0 + CLK_W
    jge .cd_noclock
    mov eax, [rc_x]
    add eax, [rc_w]
    cmp eax, CLK_X0
    jle .cd_noclock
    mov eax, [rc_y]
    cmp eax, CLK_Y0 + CLK_H
    jge .cd_noclock
    mov eax, [rc_y]
    add eax, [rc_h]
    cmp eax, CLK_Y0
    jle .cd_noclock
    mov eax, [clk_x]
    sub eax, [rc_x]
    mov [cd_tx], eax
    mov eax, PANEL_Y + 13
    sub eax, [rc_y]
    mov [cd_ty], eax
    push dword clkbuf
    push dword 0x00E5E7EB
    push dword [cd_ty]
    push dword [cd_tx]
    push dword [rc_h]
    push dword [rc_w]
    push dword [rc_ptr]
    push dword font_ui
    call draw_text
    add esp, 32
.cd_noclock:
    ; 5) packed rect buffer -> LFB rect (single visible write)
    mov eax, [lfb_base]
    add eax, [cd_off]
    push dword [rc_h]
    push dword [rc_w]
    push dword SCREEN_W        ; dst_stride (LFB)
    push dword [rc_w]          ; src_stride (rect buffer)
    push eax
    push dword RECT_BASE
    call blit_rect
    add esp, 24
    mov byte [dmg_valid], 0
    ret
cd_off dd 0
cd_tx  dd 0
cd_ty  dd 0

; scratch for blit_win_content / app clicks
wc_off  dd 0
wc_h    dd 0
wc_w    dd 0
wc_src  dd 0
click_lx dd 0
click_ly dd 0

; ---------------------------------------------------------------------
;  blit_win_content: EDI = window struct. Copy the window's W_BUF content
;  region to BOTH LFB and SCENE_BASE (keeps the two in sync so cursor
;  erase stays correct for animated/dirty windows).
; ---------------------------------------------------------------------
blit_win_content:
    mov eax, [edi + W_Y]
    add eax, TITLE_H
    imul eax, eax, SCREEN_W
    add eax, [edi + W_X]
    shl eax, 2
    mov [wc_off], eax
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    mov [wc_h], eax
    mov eax, [edi + W_W]
    mov [wc_w], eax
    mov eax, [edi + W_BUF]
    mov [wc_src], eax
    ; --- to LFB ---
    mov eax, [lfb_base]
    add eax, [wc_off]
    push dword [wc_h]
    push dword [wc_w]
    push dword SCREEN_W
    push dword [wc_w]
    push eax
    push dword [wc_src]
    call blit_rect
    add esp, 24
    ret

; ---------------------------------------------------------------------
;  update_anim_windows: called once per 60 Hz tick. For each open,
;  non-minimised animated window (DEMOS / MUSIC): re-render its W_BUF
;  and blit the content region to LFB + SCENE.
; ---------------------------------------------------------------------
update_anim_windows:
    cmp byte [g_anim], 0
    je .uaw_done
    xor ebx, ebx
.uaw:
    cmp ebx, MAX_WIN
    jae .uaw_done
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .uaw_next
    cmp byte [edi + W_MIN], 0
    jne .uaw_next
    movzx eax, byte [edi + W_APP]
    cmp eax, APP_DEMOS
    je .uaw_demos
    cmp eax, APP_MUSIC
    je .uaw_music
    jmp .uaw_next
.uaw_demos:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_demos_anim
    add esp, 12
    call blit_win_content
    jmp .uaw_next
.uaw_music:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_music_anim
    add esp, 12
    call blit_win_content
.uaw_next:
    inc ebx
    jmp .uaw
.uaw_done:
    ret

; ---------------------------------------------------------------------
;  paint_wake: called on every wake (mouse events included): drag-paint
;  when the left button is held over the Paint canvas.
; ---------------------------------------------------------------------
paint_wake:
    xor ebx, ebx
.pw:
    cmp ebx, MAX_WIN
    jae .pw_done
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .pw_next
    cmp byte [edi + W_MIN], 0
    jne .pw_next
    cmp byte [edi + W_APP], APP_PAINT
    jne .pw_next
    call app_paint_tick          ; EDI = window struct
    cmp byte [paint_dirty], 0
    je .pw_done
    mov byte [paint_dirty], 0
    call blit_win_content
    jmp .pw_done
.pw_next:
    inc ebx
    jmp .pw
.pw_done:
    ret

; ---------------------------------------------------------------------
;  init_gui: build the static background layers, then the event-driven
;  main loop.  The CPU sleeps in HLT between interrupts: mouse/keyboard
;  IRQs and the 60 Hz PIT tick.  Work is done only when something
;  changed: a damaged rect is composed, animated windows advance on
;  ticks, and the cursor is redrawn on top.
; ---------------------------------------------------------------------
init_gui:
    call gen_wallpaper           ; sky + floor -> BG_BASE
    call draw_desktop_icons      ; icons + labels -> BG_BASE
    call draw_panel_bg           ; panel bar + start icon -> BG_BASE
    call read_rtc
    call format_clock
    call format_dclk
    push dword clkbuf
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    sub ecx, 18
    mov [clk_x], ecx
    ; first paint: full screen, then show the cursor
    call full_damage
    call compose_damage
    call cursor_show
    mov eax, [ticks]
    mov [last_tick], eax
.main:
    hlt
    ; ---- absolute pointer queue (vmmouse) -> mouse_x/y/buttons ----
    call vmm_poll
    ; ---- take the cursor off the screen before anything is redrawn ----
    call cursor_hide
    ; ---- input ----
    call handle_input
    call handle_keys
    call input_clear_edges
    ; ---- 60 Hz timer tick: animation frame ----
    mov eax, [ticks]
    cmp eax, [last_tick]
    je .no_tick
    mov [last_tick], eax
    inc dword [frame_cnt]
    call app_music_tick          ; chiptune melody (keeps playing while minimised)
    inc dword [clock_ctr]
    cmp dword [clock_ctr], TICKS_HZ
    jb .no_clock
    mov dword [clock_ctr], 0
    call read_rtc
    call format_clock
    call format_dclk
    mov byte [dclk_dirty], 1
    damage_call CLK_X0, CLK_Y0, CLK_X0+CLK_W, CLK_Y0+CLK_H
    cmp byte [g_show_dclk], 0
    je .no_clock
    damage_call DCLK_X0, DCLK_Y0, DCLK_X0+DCLK_W, DCLK_Y0+DCLK_H
.no_clock:
    call update_anim_windows
.no_tick:
    call paint_wake
    ; ---- legacy scene_dirty flag -> full-screen damage ----
    cmp byte [scene_dirty], 0
    je .skip_scene
    mov byte [scene_dirty], 0
    call full_damage
.skip_scene:
    ; ---- compose the damaged rect ----
    cmp byte [dmg_valid], 0
    je .skip_dmg
    call compose_damage
.skip_dmg:
    ; ---- cursor on top ----
    call cursor_show
    jmp .main

; ---------------------------------------------------------------------
;  UI strings
; ---------------------------------------------------------------------
s_lbl_term:     db "Terminal", 0
s_lbl_paint:    db "Paint", 0
s_lbl_music:    db "Music", 0
s_lbl_demos:    db "Demos", 0
s_lbl_settings: db "Settings", 0
s_lbl_about:    db "About", 0
s_lbl_restart:  db "Restart", 0
s_lbl_shutdown: db "Shut Down", 0
s_ttl_term:     db "Terminal", 0
s_ttl_paint:    db "Paint", 0
s_ttl_music:    db "Music Player", 0
s_ttl_demos:    db "Demo Gallery", 0
s_ttl_settings: db "Settings", 0
s_ttl_about:    db "About DemoOS", 0
