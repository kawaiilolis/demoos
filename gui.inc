; =====================================================================
;  DemoOS 2.2 GUI: desktop, window manager, start menu, compositor
;  Colours are 0x00RRGGBB. Macro args: [mem] for variables, bare label
;  for data/string addresses, bare imm/reg for values.
; =====================================================================

HORIZON   equ 470
SM_W      equ 320
SM_ITEMS  equ 12
SM_ITEM_H equ 42
SM_HDR    equ 48
SM_SEP    equ 6
SM_H      equ SM_HDR + 10*SM_ITEM_H + SM_SEP + 2*SM_ITEM_H + 10
SM_X      equ 8
SM_Y      equ PANEL_Y - SM_H

; right-click context menu geometry
CTX_W       equ 200
CTX_ITEM_H  equ 34
CTX_PAD     equ 6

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
sm_hover        dd -1               ; hovered start-menu row (-1 none)
start_hover     db 0                ; mouse over start button
hover_icon      dd -1               ; hovered desktop icon (-1 none)
drag_win        dd -1
drag_ox         dd 0
drag_oy         dd 0
; ---- right-click context menu state ----
ctx_open        db 0
ctx_x           dd 0
ctx_y           dd 0
ctx_kind        db 0              ; 0 desktop, 1 taskbar btn, 2 window, 3 icon
ctx_win         dd 0              ; window struct (kind 1/2)
ctx_icon        dd 0              ; icon index (kind 3)
ctx_hover       dd -1
ctx_h           dd 0              ; draw scratch: menu height
ctx_dx          dd 0
ctx_dy          dd 0
ctx_lbl         dd 0
ctx_iy          dd 0
ctx_tx          dd 0
ctx_ty          dd 0
cascade_n       dd 0
next_win_id     dd 0               ; stable taskbar ordering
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

; desktop icons (8), parallel arrays
desk_app_ids:   db APP_TERM, APP_PAINT, APP_MUSIC, APP_DEMOS, APP_CALC, APP_CAL, APP_SETTINGS, APP_ABOUT, APP_SNAKE
desk_icon_ids:  db ICON_TERM, ICON_PAINT, ICON_MUSIC, ICON_DEMOS, ICON_CALC, ICON_CAL, ICON_SETTINGS, ICON_ABOUT, ICON_SNAKE
desk_labels:    dd s_lbl_term, s_lbl_paint, s_lbl_music, s_lbl_demos, s_lbl_calc, s_lbl_cal, s_lbl_settings, s_lbl_about, s_lbl_snake
desk_n          equ 9
DI_X equ 40
DI_Y0 equ 26
DI_STEP equ 80
; movable icon positions (initialised by init_desk_pos to the left column)
desk_x: times desk_n dd 0
desk_y: times desk_n dd 0
; ---- security screen / lock screen (Ctrl+Alt+Del style) ----
sec_screen_open db 0              ; modal security screen on the LFB
sec_sel         dd 0              ; keyboard-selected option (0..4)
sec_hover       dd -1             ; mouse-hovered option (-1 = none)
sec_hotkey      db 0              ; set by kbd_handler, consumed by the main loop
lock_open       db 0              ; modal lock screen
sec_dirty       db 0              ; security screen needs a redraw (open / sel changed)
lock_tick       dd 0              ; ticks at the last lock-screen clock refresh
lock_redraw     db 0              ; lock screen needs a redraw (lock / minute changed)
lock_prev       times 56 db 0     ; bigt_buf (8) + datebuf (48) as last drawn
sec_tx          dd 0              ; draw scratch
sec_ty          dd 0
sec_w           dd 0
sec_col         dd 0
sec_i           dd 0
sec_ry          dd 0
; security screen option geometry
SEC_OPTS    equ 5
SEC_ROW_W   equ 420
SEC_ROW_H   equ 52
SEC_ROW_X   equ 430
SEC_ROW_Y0  equ 330
SEC_ROW_ST  equ 64

; icon drag state
drag_icon     dd -1               ; icon index being dragged (-1 = none)
drag_iox      dd 0                ; icon x at press (click-vs-drag test)
drag_ioy      dd 0
ir_ox         dd 0                ; scratch: old icon x during a drag
ir_oy         dd 0
ir_dx         dd 0                ; scratch: |dx| on release

; start menu items (first 10 are apps, last 2 are actions after a separator)
sm_app_ids:   db APP_TERM, APP_PAINT, APP_MUSIC, APP_DEMOS, APP_CALC, APP_CAL, APP_SETTINGS, APP_ABOUT, APP_SNAKE, APP_TMGR, 200, 201
sm_icon_ids:  db ICON_TERM, ICON_PAINT, ICON_MUSIC, ICON_DEMOS, ICON_CALC, ICON_CAL, ICON_SETTINGS, ICON_ABOUT, ICON_SNAKE, ICON_TMGR, ICON_RESTART, ICON_SHUTDOWN
sm_labels:    dd s_lbl_term, s_lbl_paint, s_lbl_music, s_lbl_demos, s_lbl_calc, s_lbl_cal, s_lbl_settings, s_lbl_about, s_lbl_snake, s_lbl_tmgr, s_lbl_restart, s_lbl_shutdown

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
wall_r0    db 18, 6, 40, 20
wall_r1    db 182, 30, 170, 10
wall_g0    db 14, 30, 18, 10
wall_g1    db 56, 150, 86, 180
wall_b0    db 46, 70, 70, 58
wall_b1    db 64, 150, 20, 82
wall_floor dd 0x000C081A, 0x00070F1E, 0x00140A14, 0x000A1218

sky_col:
    push ecx
    push edx
    push ebx
    movzx ebx, byte [g_wall]
    cmp ebx, 3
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
    cmp edx, 3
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
    ; vertical gradient panel: (23,33,66) top -> (12,17,35) bottom
    xor ebx, ebx
.dpb_r:
    mov eax, ebx
    imul eax, eax, 255
    xor edx, edx
    mov ecx, PANEL_H-1
    div ecx
    mov esi, eax               ; t = 0..255
    mov ecx, 255
    mov dword [dpb_c], 0
    ; blue channel (low byte): 66 -> 35
    mov eax, esi
    imul eax, eax, 31
    xor edx, edx
    div ecx
    mov edx, 66
    sub edx, eax
    mov [dpb_c], dl
    ; green channel: 33 -> 17
    mov eax, esi
    imul eax, eax, 16
    xor edx, edx
    div ecx
    mov edx, 33
    sub edx, eax
    shl edx, 8
    or [dpb_c], edx
    ; red channel (bits 16..23): 23 -> 12
    mov eax, esi
    imul eax, eax, 11
    xor edx, edx
    div ecx
    mov edx, 23
    sub edx, eax
    shl edx, 16
    or [dpb_c], edx
    mov eax, ebx
    add eax, PANEL_Y
    mov [dpb_y], eax
    fill_rect_call BG_BASE, SCREEN_W, SCREEN_H, 0, [dpb_y], SCREEN_W, 1, [dpb_c]
    inc ebx
    cmp ebx, PANEL_H
    jb .dpb_r
    fill_rect_call BG_BASE, SCREEN_W, SCREEN_H, 0, PANEL_Y, SCREEN_W, 2, 0x0038BDF8
    ret
dpb_c dd 0
dpb_y dd 0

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
;  init_desk_pos: place each desktop icon at its default left-column spot
; ---------------------------------------------------------------------
init_desk_pos:
    push ebx
    xor ebx, ebx
.idp_lp:
    mov dword [desk_x + ebx*4], DI_X
    mov eax, ebx
    imul eax, eax, DI_STEP
    add eax, DI_Y0
    mov [desk_y + ebx*4], eax
    inc ebx
    cmp ebx, desk_n
    jb .idp_lp
    pop ebx
    ret

; ---------------------------------------------------------------------
;  draw_desktop_icons_rc: draw every desktop icon + label at its current
;  (movable) position into the clipped render rect.  Compositor layer under
;  the windows; an icon is skipped when it misses the damaged rect.
; ---------------------------------------------------------------------
draw_desktop_icons_rc:
    push ebx
    mov eax, [rc_x]
    add eax, [rc_w]
    mov [dic_rx1], eax
    mov eax, [rc_y]
    add eax, [rc_h]
    mov [dic_ry1], eax
    xor ebx, ebx
.dicr_lp:
    cmp ebx, desk_n
    jae .dicr_done
    mov eax, [desk_x + ebx*4]
    mov [dic_dx], eax
    mov eax, [desk_y + ebx*4]
    mov [dic_dy], eax
    ; cull: skip when the icon+label box (dx-24,dy-6)..(dx+72,dy+78)
    ; does not intersect the damage rect [rc_x,rc_y]..[dic_rx1,dic_ry1]
    mov eax, [dic_dx]
    add eax, 72
    cmp eax, [rc_x]
    jle .dicr_next
    mov eax, [dic_dx]
    sub eax, 24
    cmp eax, [dic_rx1]
    jge .dicr_next
    mov eax, [dic_dy]
    add eax, 78
    cmp eax, [rc_y]
    jle .dicr_next
    mov eax, [dic_dy]
    sub eax, 6
    cmp eax, [dic_ry1]
    jge .dicr_next
    ; icon sprite
    movzx eax, byte [desk_icon_ids + ebx]
    imul eax, eax, 48*48*4
    add eax, icons48
    mov [dic_p], eax
    mov eax, [dic_dx]
    sub eax, [rc_x]
    mov [dic_x], eax
    mov eax, [dic_dy]
    sub eax, [rc_y]
    mov [dic_y], eax
    sprite_blit_call [dic_p], [rc_ptr], [rc_w], [rc_h], [dic_x], [dic_y], 48, 48
    ; label centred under the icon (soft shadow + face)
    mov eax, ebx
    shl eax, 2
    add eax, desk_labels
    mov eax, [eax]
    mov [dic_lbl], eax
    push dword [dic_lbl]
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 48
    sub ecx, eax
    sar ecx, 1
    add ecx, [dic_dx]
    sub ecx, [rc_x]
    mov [dic_x], ecx
    mov eax, [dic_dy]
    add eax, 52
    sub eax, [rc_y]
    mov [dic_y], eax
    mov eax, [dic_x]
    inc eax
    mov [dic_tx], eax
    mov eax, [dic_y]
    inc eax
    mov [dic_ty], eax
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [dic_tx], [dic_ty], 0x000A0F1E, [dic_lbl]
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [dic_x], [dic_y], 0x00F8FAFC, [dic_lbl]
.dicr_next:
    inc ebx
    jmp .dicr_lp
.dicr_done:
    pop ebx
    ret
dic_dx  dd 0
dic_dy  dd 0
dic_rx1 dd 0
dic_ry1 dd 0
dic_p   dd 0
dic_x   dd 0
dic_y   dd 0
dic_tx  dd 0
dic_ty  dd 0
dic_lbl dd 0

; ---------------------------------------------------------------------
;  icon_drag: move the pressed icon to follow the mouse (clamped on screen,
;  above the panel).  Only damages old+new boxes when it actually moved.
; ---------------------------------------------------------------------
icon_drag:
    push eax
    push ebx
    push ecx
    push edx
    mov ebx, [drag_icon]
    mov eax, [desk_x + ebx*4]
    mov [ir_ox], eax
    mov eax, [desk_y + ebx*4]
    mov [ir_oy], eax
    mov eax, [mouse_x]
    sub eax, [drag_ox]
    cmp eax, SCREEN_W - 48
    jle .idrx
    mov eax, SCREEN_W - 48
.idrx:
    test eax, eax
    jns .idrx2
    xor eax, eax
.idrx2:
    mov [desk_x + ebx*4], eax
    mov eax, [mouse_y]
    sub eax, [drag_oy]
    cmp eax, PANEL_Y - 72
    jle .idry
    mov eax, PANEL_Y - 72
.idry:
    test eax, eax
    jns .idry2
    xor eax, eax
.idry2:
    mov [desk_y + ebx*4], eax
    ; damage only when the icon moved
    mov eax, [desk_x + ebx*4]
    cmp eax, [ir_ox]
    jne .idr_moved
    mov eax, [desk_y + ebx*4]
    cmp eax, [ir_oy]
    je .idr_done
.idr_moved:
    ; old box
    mov eax, [ir_oy]
    add eax, 78
    push eax
    mov eax, [ir_ox]
    add eax, 72
    push eax
    mov eax, [ir_oy]
    sub eax, 6
    push eax
    mov eax, [ir_ox]
    sub eax, 24
    push eax
    call damage_add
    add esp, 16
    ; new box
    mov eax, [desk_y + ebx*4]
    add eax, 78
    push eax
    mov eax, [desk_x + ebx*4]
    add eax, 72
    push eax
    mov eax, [desk_y + ebx*4]
    sub eax, 6
    push eax
    mov eax, [desk_x + ebx*4]
    sub eax, 24
    push eax
    call damage_add
    add esp, 16
.idr_done:
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; ---------------------------------------------------------------------
;  icon_release: left button up after an icon press.  Moved far enough ->
;  it was a drag (keep the new spot); otherwise a click -> launch the app.
; ---------------------------------------------------------------------
icon_release:
    push eax
    push ebx
    push ecx
    push edx
    mov ebx, [drag_icon]
    mov eax, [desk_x + ebx*4]
    sub eax, [drag_iox]
    jns .irx1
    neg eax
.irx1:
    mov [ir_dx], eax
    mov eax, [desk_y + ebx*4]
    sub eax, [drag_ioy]
    jns .iry1
    neg eax
.iry1:
    cmp eax, 5
    jae .ir_done
    cmp dword [ir_dx], 5
    jae .ir_done
    ; click: launch this icon's app
    movzx eax, byte [desk_app_ids + ebx]
    push eax
    call open_window
    add esp, 4
.ir_done:
    mov dword [drag_icon], -1
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; ---------------------------------------------------------------------
;  draw_icon_hover_rc: soft hover card behind the desktop icon under the
;  pointer (icon + label redrawn on top).  Drawn into the clipped rect.
; ---------------------------------------------------------------------
draw_icon_hover_rc:
    push ebx
    mov eax, [hover_icon]
    cmp eax, 0
    jl .dih_ret
    cmp eax, desk_n
    jae .dih_ret
    mov [dih_i], eax
    mov ebx, eax
    mov eax, [desk_x + ebx*4]
    mov [dih_ix], eax
    mov eax, [desk_y + ebx*4]
    mov [dih_iy], eax
    mov eax, [dih_ix]
    sub eax, 18
    sub eax, [rc_x]
    mov [dih_x], eax
    mov eax, [dih_iy]
    sub eax, 5
    sub eax, [rc_y]
    mov [dih_y], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dih_x], [dih_y], 84, 84, 0x002E3E60
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dih_x], [dih_y], 84, 2, 0x004C6A9A
    ; icon
    mov ebx, [dih_i]
    movzx eax, byte [desk_icon_ids + ebx]
    imul eax, eax, 48*48*4
    add eax, icons48
    mov [dih_p], eax
    mov eax, [dih_ix]
    sub eax, [rc_x]
    mov [dih_x], eax
    mov eax, [dih_iy]
    sub eax, [rc_y]
    mov [dih_y], eax
    sprite_blit_call [dih_p], [rc_ptr], [rc_w], [rc_h], [dih_x], [dih_y], 48, 48
    ; label (centred under icon, with soft shadow)
    mov ebx, [dih_i]
    mov eax, ebx
    shl eax, 2
    add eax, desk_labels
    mov eax, [eax]
    mov [dih_lbl], eax
    push eax
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, 48
    sub ecx, eax
    sar ecx, 1
    add ecx, [dih_ix]
    sub ecx, [rc_x]
    mov [dih_x], ecx
    mov eax, [dih_iy]
    add eax, 52
    sub eax, [rc_y]
    mov [dih_y], eax
    mov eax, [dih_x]
    inc eax
    mov [dih_tx], eax
    mov eax, [dih_y]
    inc eax
    mov [dih_ty], eax
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [dih_tx], [dih_ty], 0x000A0F1E, [dih_lbl]
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [dih_x], [dih_y], 0x00FFFFFF, [dih_lbl]
.dih_ret:
    pop ebx
    ret
dih_i dd 0
dih_ix dd 0
dih_iy dd 0
dih_x dd 0
dih_y dd 0
dih_tx dd 0
dih_ty dd 0
dih_p dd 0
dih_lbl dd 0

; hover_damage_box: EBX = desktop icon index -> damage its hover box
hover_damage_box:
    push eax
    push ebx
    push ecx
    push edx
    ; ebx = icon index; hover box (ix-18, iy-5)..(ix+66, iy+79)
    mov eax, [desk_x + ebx*4]
    sub eax, 18
    mov [hdb_x0], eax
    add eax, 84
    mov [hdb_x1], eax
    mov eax, [desk_y + ebx*4]
    sub eax, 5
    mov [hdb_y0], eax
    add eax, 84
    mov [hdb_y1], eax
    push dword [hdb_y1]
    push dword [hdb_x1]
    push dword [hdb_y0]
    push dword [hdb_x0]
    call damage_add
    add esp, 16
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret
hdb_x0 dd 0
hdb_x1 dd 0
hdb_y0 dd 0
hdb_y1 dd 0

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
    cmp eax, APP_ABOUT
    jne .at6
    mov eax, s_ttl_about
    ret
.at6:
    cmp eax, APP_CALC
    jne .at7
    mov eax, s_ttl_calc
    ret
.at7:
    cmp eax, APP_CAL
    jne .at8
    mov eax, s_ttl_cal
    ret
.at8:
    cmp eax, APP_SNAKE
    jne .at9
    mov eax, s_ttl_snake
    ret
.at9:
    cmp eax, APP_TMGR
    jne .at_def
    mov eax, s_ttl_tmgr
    ret
.at_def:
    mov eax, s_ttl_snake
    ret

; ---------------------------------------------------------------------
;  app_icon_id: EAX = app_id -> EAX = icon id (for title bar / taskbar)
; ---------------------------------------------------------------------
app_icon_id:
    cmp eax, APP_TERM
    jne .ai1
    mov eax, ICON_TERM
    ret
.ai1:
    cmp eax, APP_PAINT
    jne .ai2
    mov eax, ICON_PAINT
    ret
.ai2:
    cmp eax, APP_MUSIC
    jne .ai3
    mov eax, ICON_MUSIC
    ret
.ai3:
    cmp eax, APP_DEMOS
    jne .ai4
    mov eax, ICON_DEMOS
    ret
.ai4:
    cmp eax, APP_CALC
    jne .ai5
    mov eax, ICON_CALC
    ret
.ai5:
    cmp eax, APP_CAL
    jne .ai6
    mov eax, ICON_CAL
    ret
.ai6:
    cmp eax, APP_SETTINGS
    jne .ai7
    mov eax, ICON_SETTINGS
    ret
.ai7:
    cmp eax, APP_ABOUT
    jne .ai8
    mov eax, ICON_ABOUT
    ret
.ai8:
    cmp eax, APP_SNAKE
    jne .ai9
    mov eax, ICON_SNAKE
    ret
.ai9:
    cmp eax, APP_TMGR
    jne .ai_def
    mov eax, ICON_TMGR
    ret
.ai_def:
    mov eax, ICON_SNAKE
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
    call damage_taskbar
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
    push edi
    call find_free_buf
    pop edi
    mov [edi + W_BUF], eax
    ; app + title
    mov [edi + W_APP], bl
    mov eax, ebx
    call app_title_ptr
    mov [edi + W_TITLE], eax
    ; stable creation id (taskbar buttons keep their order when raised)
    inc dword [next_win_id]
    mov eax, [next_win_id]
    mov [edi + W_ID], eax
    ; flags: open, not min
    mov byte [edi + W_OPEN], 1
    mov byte [edi + W_MIN], 0
    ; raise to the top slot, deactivate all others and activate this one
    call focus_window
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
    call damage_taskbar
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; activate_top: if no window is currently active, activate the topmost
; open, non-minimised window and damage its title bar. Preserves regs.
activate_top:
    push eax
    push ecx
    push edx
    push edi
    xor ecx, ecx
.at_chk:
    cmp ecx, MAX_WIN
    jae .at_scan
    mov edx, ecx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_ACTIVE], 0
    jne .at_done
    inc ecx
    jmp .at_chk
.at_scan:
    mov ecx, MAX_WIN
.at_lp:
    dec ecx
    js .at_done
    mov edx, ecx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_OPEN], 0
    je .at_lp
    cmp byte [edx + W_MIN], 0
    jne .at_lp
    mov byte [edx + W_ACTIVE], 1
    mov edi, edx
    call damage_win_title
    jmp .at_done
.at_done:
    pop edi
    pop edx
    pop ecx
    pop eax
    ret

; close_window: EDI = window struct
close_window:
    push edi
    call damage_win
    mov byte [edi + W_OPEN], 0
    mov byte [edi + W_ACTIVE], 0
    cmp byte [edi + W_APP], APP_MUSIC
    jne .cw_done
    mov byte [mus_on], 0
    call stop_speaker
.cw_done:
    call activate_top
    call damage_taskbar
    pop edi
    ret

; focus_window: EDI = window struct. Activates it and deactivates the
; others; only the affected title bars are damaged (no full repaint).
; find_free_buf: -> EAX = a window buffer base not used by any open window.
; (Window structs can be swapped between slots to change z-order, so W_BUF
; is no longer derived from the slot index when a window is created.)
find_free_buf:
    push ebx
    push ecx
    push edx
    push esi
    push edi
    xor ebx, ebx
.ffb_cand:
    cmp ebx, MAX_WIN
    jae .ffb_fallback
    mov esi, ebx
    imul esi, esi, WIN_STRIDE
    add esi, WIN_BASE
    xor ecx, ecx
.ffb_win:
    cmp ecx, MAX_WIN
    jae .ffb_found
    mov edx, ecx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_OPEN], 0
    je .ffb_next
    cmp [edx + W_BUF], esi
    je .ffb_next_cand
.ffb_next:
    inc ecx
    jmp .ffb_win
.ffb_next_cand:
    inc ebx
    jmp .ffb_cand
.ffb_found:
    mov eax, esi
    jmp .ffb_ret
.ffb_fallback:
    mov eax, WIN_BASE
.ffb_ret:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret

; focus_window: EDI = window struct.  Raises the window to the top of the
; z-order (highest open slot, swapping the whole 32-byte struct including
; W_BUF), clears W_ACTIVE on the other windows, sets it on this one.
; Returns EDI = the window's new slot pointer, EAX = its new slot index.
focus_window:
    push esi
    push edx
    push ecx
    push ebx
    mov ebx, MAX_WIN - 1
.fw_hi:
    mov edx, ebx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_OPEN], 0
    jne .fw_hi_found
    dec ebx
    jns .fw_hi
    xor ebx, ebx
    mov edx, win_table
.fw_hi_found:
    cmp edx, edi
    je .fw_raised
    ; swap [edi] <-> [edx]
    mov esi, edi
    mov ecx, W_SIZE/4
.fw_swap:
    mov eax, [esi]
    xchg eax, [edx]
    mov [esi], eax
    add esi, 4
    add edx, 4
    dec ecx
    jnz .fw_swap
    ; new slot pointer
    mov eax, ebx
    imul eax, eax, W_SIZE
    add eax, win_table
    ; damage the old slot (now holds the other window) and the new slot
    push eax
    call damage_win
    pop eax
    push eax
    mov edi, eax
    call damage_win
    pop eax
    mov edi, eax
.fw_raised:
    xor ecx, ecx
.fw_lp:
    cmp ecx, MAX_WIN
    jae .fw_done
    mov edx, ecx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp edx, edi
    je .fw_next
    cmp byte [edx + W_ACTIVE], 0
    je .fw_next
    mov byte [edx + W_ACTIVE], 0
    cmp byte [edx + W_OPEN], 0
    je .fw_next
    cmp byte [edx + W_MIN], 0
    jne .fw_next
    push ecx
    push edx
    push edi
    mov edi, edx
    call damage_win_title
    pop edi
    pop edx
    pop ecx
.fw_next:
    inc ecx
    jmp .fw_lp
.fw_done:
    mov byte [edi + W_ACTIVE], 1
    call damage_taskbar
    mov eax, ebx
    pop ebx
    pop ecx
    pop edx
    pop esi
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
    ; vertical layout (time 112px ink 42..122, seconds 32px ink 12..35,
    ; date 21px ink 7..28): block ink 510..631 centred in DCLK 470..670
    mov dword [ddc_ty], DCLK_Y0 - 2
    mov dword [ddc_sy], DCLK_Y0 + 85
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
    mov edx, 0x00141C30
    cmp byte [edi + W_ACTIVE], 0
    je .dw_tb
    mov edx, 0x001E293B
.dw_tb:
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_oy], [edi+W_W], TITLE_H, edx
    ; subtle highlight line along the top edge
    mov edx, 0x00263854
    cmp byte [edi + W_ACTIVE], 0
    je .dw_tbhi
    mov edx, 0x00384E72
.dw_tbhi:
    mov [dw_tmp], edx
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_oy], [edi+W_W], 1, [dw_tmp]
    ; active window: accent underline at the bottom of the title bar
    cmp byte [edi + W_ACTIVE], 0
    je .dw_noacc
    mov eax, [dw_oy]
    add eax, TITLE_H - 2
    mov [dw_ay], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_ox], [dw_ay], [edi+W_W], 2, 0x0038BDF8
.dw_noacc:
    ; app icon (32px) + title text
    movzx eax, byte [edi + W_APP]
    call app_icon_id
    imul eax, eax, 32*32*4
    add eax, icons32
    mov [dw_tmp], eax
    mov eax, [dw_ox]
    add eax, 7
    mov [dw_tx], eax
    mov eax, [dw_oy]
    add eax, 3
    mov [dw_ty], eax
    sprite_blit_call [dw_tmp], [rc_ptr], [rc_w], [rc_h], [dw_tx], [dw_ty], 32, 32
    mov eax, [dw_ox]
    add eax, 46
    mov [dw_tx], eax
    mov eax, [dw_oy]
    add eax, 6
    mov [dw_ty], eax
    mov eax, 0x00F1F5F9
    cmp byte [edi + W_ACTIVE], 0
    jne .dw_txc
    mov eax, 0x00A9B8CC
.dw_txc:
    mov [dw_tmp], eax
    push dword [edi + W_TITLE]
    push dword [dw_tmp]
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
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_cbx], [dw_cby], 32, 32, 0x004C1F28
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
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [dw_cbx], [dw_cby], 32, 32, 0x002B3B56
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
dw_tmp dd 0

; ---------------------------------------------------------------------
;  draw_start_menu_rc:
; ---------------------------------------------------------------------
draw_start_menu_rc:
    mov eax, SM_X
    sub eax, [rc_x]
    mov [sm_dx], eax
    mov eax, SM_Y
    sub eax, [rc_y]
    mov [sm_dy], eax
    ; body + header band
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], SM_W, SM_H, 0x00131C33
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], SM_W, SM_HDR, 0x001C2A4C
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], SM_W, 2, 0x0038BDF8
    mov eax, [sm_dy]
    add eax, SM_HDR - 2
    mov [sm_br], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_br], SM_W, 2, 0x0038BDF8
    ; header: "DemoOS" + subtitle
    mov eax, [sm_dx]
    add eax, 16
    mov [sm_tx], eax
    mov eax, [sm_dy]
    add eax, 9
    mov [sm_ty], eax
    draw_text_call font_bold, [rc_ptr], [rc_w], [rc_h], [sm_tx], [sm_ty], 0x00F8FAFC, s_sm_title
    mov eax, [sm_dx]
    add eax, 110
    mov [sm_tx], eax
    mov eax, [sm_dy]
    add eax, 11
    mov [sm_ty], eax
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [sm_tx], [sm_ty], 0x007DD3FC, s_sm_sub
    ; 1 px outline (left / right / bottom)
    mov eax, [sm_dx]
    add eax, SM_W - 1
    mov [sm_br], eax
    mov eax, [sm_dy]
    add eax, SM_H - 1
    mov [sm_bb], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_dy], 1, SM_H, 0x002E3D5A
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_br], [sm_dy], 1, SM_H, 0x002E3D5A
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_dx], [sm_bb], SM_W, 1, 0x002E3D5A
    xor ebx, ebx
.sm:
    cmp ebx, SM_ITEMS
    jae .sm_done
    ; item y: SM_Y + SM_HDR + i*SM_ITEM_H (+ SM_SEP after the 10 apps)
    mov eax, ebx
    imul eax, eax, SM_ITEM_H
    add eax, SM_HDR
    cmp ebx, 10
    jl .sm_nosep
    add eax, SM_SEP
.sm_nosep:
    add eax, SM_Y
    mov [sm_iy], eax
    ; separator line before the action items (i == 10)
    cmp ebx, 10
    jne .sm_noline
    mov eax, [sm_iy]
    sub eax, 4
    sub eax, [rc_y]
    mov [sm_ly], eax
    mov eax, [sm_dx]
    add eax, 14
    mov [sm_tx], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_tx], [sm_ly], SM_W - 28, 1, 0x002E3D5A
.sm_noline:
    ; hover highlight
    cmp ebx, [sm_hover]
    jne .sm_nohover
    mov eax, [sm_dx]
    add eax, 6
    mov [sm_tx], eax
    mov eax, [sm_iy]
    sub eax, [rc_y]
    mov [sm_ly], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_tx], [sm_ly], SM_W - 12, SM_ITEM_H - 2, 0x00223558
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [sm_tx], [sm_ly], 3, SM_ITEM_H - 2, 0x0038BDF8
.sm_nohover:
    ; icon (32px)
    movzx eax, byte [sm_icon_ids + ebx]
    imul eax, eax, 32*32*4
    add eax, icons32
    mov [sm_lbl], eax
    mov ecx, [sm_iy]
    add ecx, 5
    sub ecx, [rc_y]
    mov edx, SM_X + 16
    sub edx, [rc_x]
    sprite_blit_call [sm_lbl], [rc_ptr], [rc_w], [rc_h], edx, ecx, 32, 32
    ; label
    mov eax, ebx
    shl eax, 2
    add eax, sm_labels
    mov eax, [eax]
    mov [sm_lbl], eax
    mov ecx, [sm_iy]
    add ecx, 8
    sub ecx, [rc_y]
    mov [sm_ly], ecx
    mov eax, SM_X + 60
    sub eax, [rc_x]
    mov [sm_tx], eax
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [sm_tx], [sm_ly], 0x00E8EDF5, [sm_lbl]
    inc ebx
    jmp .sm
.sm_done:
    ret
sm_lbl dd 0
sm_ly  dd 0
sm_dx  dd 0
sm_dy  dd 0
sm_br  dd 0
sm_bb  dd 0
sm_tx  dd 0
sm_ty  dd 0
sm_iy  dd 0

; =====================================================================
;  Right-click context menu
; =====================================================================

; damage_ctx: mark the context-menu rect damaged (uses current ctx state)
damage_ctx:
    call ctx_menu_h              ; EAX = menu height
    mov ecx, eax
    mov eax, [ctx_y]
    add eax, ecx
    push eax                     ; y1
    mov eax, [ctx_x]
    add eax, CTX_W
    push eax                     ; x1
    push dword [ctx_y]           ; y0
    push dword [ctx_x]           ; x0
    call damage_add
    add esp, 16
    ret

; ctx_nitems: EAX = number of items for the current ctx_kind
ctx_nitems:
    movzx eax, byte [ctx_kind]
    test eax, eax
    jz .cn_two                   ; kind 0 desktop -> 2
    cmp eax, 1
    je .cn_three                 ; kind 1 taskbar -> 3
    cmp eax, 2
    je .cn_two                   ; kind 2 window  -> 2
    mov eax, 1                   ; kind 3 icon    -> 1
    ret
.cn_two:
    mov eax, 2
    ret
.cn_three:
    mov eax, 3
    ret

; ctx_menu_h: EAX = menu pixel height
ctx_menu_h:
    call ctx_nitems
    imul eax, eax, CTX_ITEM_H
    add eax, CTX_PAD*2
    ret

; ctx_item_label: EAX = string pointer for item EBX (reads ctx_kind/ctx_win)
ctx_item_label:
    cmp byte [ctx_kind], 0
    je .cil_desktop
    cmp byte [ctx_kind], 1
    je .cil_taskbar
    cmp byte [ctx_kind], 2
    je .cil_window
    mov eax, s_ctx_open          ; kind 3 icon
    ret
.cil_desktop:
    test ebx, ebx
    jnz .cil_d1
    mov eax, s_ctx_minall
    ret
.cil_d1:
    mov eax, s_ctx_settings
    ret
.cil_taskbar:
    test ebx, ebx
    jnz .cil_tb1
    mov eax, [ctx_win]
    cmp byte [eax + W_MIN], 0
    je .cil_focus
    mov eax, s_ctx_restore
    ret
.cil_focus:
    mov eax, s_ctx_focus
    ret
.cil_tb1:
    cmp ebx, 1
    je .cil_min
    mov eax, s_ctx_close
    ret
.cil_min:
    mov eax, s_ctx_minimize
    ret
.cil_window:
    test ebx, ebx
    jnz .cil_wc
    mov eax, s_ctx_minimize
    ret
.cil_wc:
    mov eax, s_ctx_close
    ret

; ctx_close: dismiss the menu (damages its rect so the backdrop returns)
ctx_close:
    cmp byte [ctx_open], 0
    je .cc_ret
    call damage_ctx
    mov byte [ctx_open], 0
    mov dword [ctx_hover], -1
.cc_ret:
    ret

; ctx_minimize_all: minimise every open, non-minimised window
ctx_minimize_all:
    push ebx
    push ecx
    push edx
    push edi
    xor ebx, ebx
.cma_lp:
    cmp ebx, MAX_WIN
    jae .cma_done
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .cma_next
    cmp byte [edi + W_MIN], 0
    jne .cma_next
    call damage_win
    mov byte [edi + W_MIN], 1
    mov byte [edi + W_ACTIVE], 0
.cma_next:
    inc ebx
    jmp .cma_lp
.cma_done:
    call damage_taskbar
    pop edi
    pop edx
    pop ecx
    pop ebx
    ret

; ctx_execute: EAX = item index -> run the action for the current target
ctx_execute:
    push ebx
    push ecx
    push edx
    push edi
    cmp byte [ctx_kind], 0
    je .ce_desktop
    cmp byte [ctx_kind], 1
    je .ce_taskbar
    cmp byte [ctx_kind], 2
    je .ce_window
    ; ---- kind 3: open the icon's app ----
    movzx ebx, byte [ctx_icon]
    movzx eax, byte [desk_app_ids + ebx]
    push eax
    call open_window
    add esp, 4
    jmp .ce_done
.ce_desktop:
    test eax, eax
    jnz .ce_dset
    call ctx_minimize_all
    jmp .ce_done
.ce_dset:
    push dword APP_SETTINGS
    call open_window
    add esp, 4
    jmp .ce_done
.ce_taskbar:
    mov edi, [ctx_win]
    test eax, eax
    jnz .ce_tb1
    cmp byte [edi + W_MIN], 0
    je .ce_tbfocus
    ; restore a minimised window
    call damage_win
    mov byte [edi + W_MIN], 0
    call focus_window
    mov byte [edi + W_ACTIVE], 1
    call damage_win
    jmp .ce_done
.ce_tbfocus:
    call focus_window
    jmp .ce_done
.ce_tb1:
    cmp eax, 1
    je .ce_tbmin
    call close_window            ; item 2: close
    jmp .ce_done
.ce_tbmin:
    call damage_win
    mov byte [edi + W_MIN], 1
    mov byte [edi + W_ACTIVE], 0
    call activate_top
    call damage_taskbar
    jmp .ce_done
.ce_window:
    mov edi, [ctx_win]
    test eax, eax
    jnz .ce_wclose
    call damage_win
    mov byte [edi + W_MIN], 1
    mov byte [edi + W_ACTIVE], 0
    call activate_top
    call damage_taskbar
    jmp .ce_done
.ce_wclose:
    call close_window
    jmp .ce_done
.ce_done:
    pop edi
    pop edx
    pop ecx
    pop ebx
    ret

; ctx_hit: left click while the menu is open -> execute item or dismiss
ctx_hit:
    mov eax, [mouse_x]
    sub eax, [ctx_x]
    jl .ch_close
    cmp eax, CTX_W
    jge .ch_close
    mov eax, [mouse_y]
    sub eax, [ctx_y]
    jl .ch_close
    mov ecx, eax                 ; ECX = local y
    call ctx_menu_h
    cmp ecx, eax
    jge .ch_close                ; below the last item
    sub ecx, CTX_PAD
    jl .ch_close                 ; above the first item
    mov eax, ecx
    xor edx, edx
    mov ebx, CTX_ITEM_H
    div ebx                      ; EAX = item index
    mov ecx, eax
    call ctx_nitems
    cmp ecx, eax
    jae .ch_close
    mov eax, ecx
    call ctx_execute
.ch_close:
    call ctx_close
    ret

; ctx_show: right click -> pick the target, position and open the menu
ctx_show:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    cmp byte [ctx_open], 0
    je .cs_noold
    call damage_ctx              ; clear the old menu first
.cs_noold:
    mov byte [ctx_kind], 0
    mov dword [ctx_win], 0
    mov dword [ctx_icon], 0
    mov eax, [mouse_y]
    cmp eax, PANEL_Y+2
    jae .cs_panel                ; click is in the panel strip
    ; ---- windows, front (high slot) to back ----
    mov ebx, MAX_WIN
.cs_wl:
    dec ebx
    jl .cs_icons
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .cs_wl
    cmp byte [edi + W_MIN], 0
    jne .cs_wl
    mov eax, [mouse_x]
    sub eax, [edi + W_X]
    jl .cs_wl
    cmp eax, [edi + W_W]
    jge .cs_wl
    mov eax, [mouse_y]
    sub eax, [edi + W_Y]
    jl .cs_wl
    cmp eax, [edi + W_H]
    jge .cs_wl
    mov byte [ctx_kind], 2
    mov [ctx_win], edi
    jmp .cs_position
    ; ---- desktop icons ----
.cs_icons:
    xor ebx, ebx
.cs_il:
    cmp ebx, desk_n
    jae .cs_kind0
    mov eax, [mouse_x]
    sub eax, [desk_x + ebx*4]
    jl .cs_inext
    cmp eax, 48
    jge .cs_inext
    mov eax, [mouse_y]
    sub eax, [desk_y + ebx*4]
    jl .cs_inext
    cmp eax, 48
    jge .cs_inext
    mov byte [ctx_kind], 3
    mov [ctx_icon], ebx
    jmp .cs_position
.cs_inext:
    inc ebx
    jmp .cs_il
    ; ---- panel: taskbar buttons, else desktop ----
.cs_panel:
    xor ebx, ebx
.cs_tb:
    mov eax, ebx
    call tb_nth
    cmp eax, -1
    je .cs_kind0                 ; no button here -> desktop menu
    mov ecx, eax                 ; ECX = window slot
    mov edx, ebx
    imul edx, edx, taskbar_step
    add edx, taskbar_x0
    mov eax, [mouse_x]
    sub eax, edx
    jl .cs_tbnext
    cmp eax, taskbar_w
    jge .cs_tbnext
    mov eax, [mouse_y]
    sub eax, taskbar_y
    jl .cs_tbnext
    cmp eax, taskbar_h
    jge .cs_tbnext
    mov edi, ecx
    imul edi, edi, W_SIZE
    add edi, win_table
    mov byte [ctx_kind], 1
    mov [ctx_win], edi
    jmp .cs_position
.cs_tbnext:
    inc ebx
    jmp .cs_tb
.cs_kind0:
    mov byte [ctx_kind], 0
.cs_position:
    ; clamp X into the screen
    mov eax, [mouse_x]
    cmp eax, SCREEN_W - CTX_W
    jle .cs_cx1
    mov eax, SCREEN_W - CTX_W
.cs_cx1:
    test eax, eax
    jns .cs_cx2
    xor eax, eax
.cs_cx2:
    mov [ctx_x], eax
    ; menu height, clamp Y so the whole menu stays on screen
    call ctx_menu_h
    mov [ctx_h], eax
    mov eax, SCREEN_H
    sub eax, [ctx_h]          ; EAX = largest valid menu-top Y
    mov ecx, [mouse_y]
    cmp ecx, eax
    jle .cs_cy1
    mov ecx, eax
.cs_cy1:
    test ecx, ecx
    jns .cs_cy2
    xor ecx, ecx
.cs_cy2:
    mov [ctx_y], ecx
    mov byte [ctx_open], 1
    mov dword [ctx_hover], -1
    call damage_ctx
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; draw_ctx_menu_rc: paint the context menu into the clipped render rect
draw_ctx_menu_rc:
    push ebx
    push esi
    call ctx_menu_h
    mov [ctx_h], eax
    mov eax, [ctx_x]
    sub eax, [rc_x]
    mov [ctx_dx], eax
    mov eax, [ctx_y]
    sub eax, [rc_y]
    mov [ctx_dy], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_dx], [ctx_dy], CTX_W, [ctx_h], 0x00131C33
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_dx], [ctx_dy], CTX_W, 2, 0x0038BDF8
    ; 1 px outline (left / right / bottom)
    mov eax, [ctx_dx]
    add eax, CTX_W - 1
    mov [ctx_tx], eax
    mov eax, [ctx_h]
    dec eax
    add eax, [ctx_dy]
    mov [ctx_ty], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_dx], [ctx_dy], 1, [ctx_h], 0x002E3D5A
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_tx], [ctx_dy], 1, [ctx_h], 0x002E3D5A
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_dx], [ctx_ty], CTX_W, 1, 0x002E3D5A
    xor ebx, ebx
.dcm_lp:
    call ctx_nitems
    cmp ebx, eax
    jae .dcm_done
    call ctx_item_label
    mov [ctx_lbl], eax
    ; item absolute top y
    mov eax, ebx
    imul eax, eax, CTX_ITEM_H
    add eax, CTX_PAD
    add eax, [ctx_y]
    mov [ctx_iy], eax
    ; hover highlight
    cmp ebx, [ctx_hover]
    jne .dcm_nohover
    mov eax, [ctx_dx]
    add eax, 4
    mov [ctx_tx], eax
    mov eax, [ctx_iy]
    sub eax, [rc_y]
    add eax, 1
    mov [ctx_ty], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_tx], [ctx_ty], CTX_W - 8, CTX_ITEM_H - 2, 0x00223558
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [ctx_tx], [ctx_ty], 3, CTX_ITEM_H - 2, 0x0038BDF8
.dcm_nohover:
    mov eax, [ctx_dx]
    add eax, 14
    mov [ctx_tx], eax
    mov eax, [ctx_iy]
    sub eax, [rc_y]
    add eax, 8
    mov [ctx_ty], eax
    draw_text_call font_ui, [rc_ptr], [rc_w], [rc_h], [ctx_tx], [ctx_ty], 0x00E8EDF5, [ctx_lbl]
    inc ebx
    jmp .dcm_lp
.dcm_done:
    pop esi
    pop ebx
    ret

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
    cmp eax, APP_CALC
    je .hk_calc
    cmp eax, APP_CAL
    je .hk_cal
    cmp eax, APP_SNAKE
    je .hk_snake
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
    cmp byte [term_open_app], 0
    je .hk_loop
    movzx eax, byte [term_open_app]
    dec eax
    mov byte [term_open_app], 0
    push eax
    call open_window
    add esp, 4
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
.hk_calc:
    mov eax, ebx
    call app_calc_key
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_calc
    add esp, 12
    call blit_win_content
    jmp .hk_loop
.hk_cal:
    mov eax, ebx
    call app_cal_key
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_cal
    add esp, 12
    call blit_win_content
    jmp .hk_loop
.hk_snake:
    mov eax, ebx
    call app_snake_key
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_snake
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
    ; --- Windows key -> toggle the start menu ---
    cmp byte [win_key_pressed], 0
    je .hi_noWin
    mov byte [win_key_pressed], 0
    cmp byte [ctx_open], 0
    je .hi_win_noc
    call ctx_close
.hi_win_noc:
    xor byte [start_menu_open], 1
    mov dword [sm_hover], -1
    call damage_menu
    call damage_taskbar
.hi_noWin:
    ; --- drag ---
    cmp byte [mouse_lbtn], 0
    jne .hi_drag
    mov dword [drag_win], -1
    cmp dword [drag_icon], -1
    je .hi_click
    call icon_release
    jmp .hi_click
.hi_drag:
    cmp dword [drag_icon], -1
    je .hi_win_drag
    call icon_drag
    jmp .hi_click
.hi_win_drag:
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
    je .hi_rclick
    ; --- context menu open? left click acts on it ---
    cmp byte [ctx_open], 0
    je .hi_l_noctx
    call ctx_hit
    jmp .hi_done
.hi_l_noctx:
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
    cmp eax, 56
    jae .hi_notstart
    mov eax, [mouse_y]
    cmp eax, PANEL_Y+2
    jb .hi_notstart
    xor byte [start_menu_open], 1
    mov dword [sm_hover], -1
    call damage_menu
    call damage_taskbar
    jmp .hi_done
.hi_notstart:
    ; --- taskbar app buttons ---
    mov eax, [mouse_y]
    cmp eax, PANEL_Y+2
    jb .hi_notbar
    call tb_hit
    test eax, eax
    jz .hi_done
    jmp .hi_done
.hi_notbar:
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
    ; inside: focus + raise it, update EBX to its (possibly new) slot
    call focus_window
    mov ebx, edi
    sub ebx, win_table
    shr ebx, W_SIZE_SHIFT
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
    mov byte [edi + W_ACTIVE], 0
    call activate_top
    call damage_taskbar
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
    cmp eax, APP_CALC
    je .hc_calc
    cmp eax, APP_CAL
    je .hc_cal
    cmp eax, APP_SNAKE
    je .hc_snake
    cmp eax, APP_TMGR
    je .hc_tmgr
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
.hc_calc:
    call app_calc_click
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_calc
    add esp, 12
    call blit_win_content
    jmp .hi_done
.hc_cal:
    call app_cal_click
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_cal
    add esp, 12
    call blit_win_content
    jmp .hi_done
.hc_snake:
    call app_snake_click
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_snake
    add esp, 12
    call blit_win_content
    jmp .hi_done
.hc_tmgr:
    call app_tmgr_click
    ; re-render immediately so a killed window disappears at once
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_tmgr
    add esp, 12
    call blit_win_content
    jmp .hi_done
.hc_paint:
    call app_paint_click
    jmp .hi_done
.hc_demos:
    call app_demos_click
    ; redraw immediately (scene + selector bar) so feedback is instant even
    ; when animations are disabled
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
    ; icon box at its current (movable) position
    mov eax, [mouse_x]
    sub eax, [desk_x + ebx*4]
    jl .hi_ic_next
    cmp eax, 48
    jge .hi_ic_next
    mov eax, [mouse_y]
    sub eax, [desk_y + ebx*4]
    jl .hi_ic_next
    cmp eax, 48
    jge .hi_ic_next
    ; press on icon: begin a potential drag (launch happens on release)
    mov [drag_icon], ebx
    mov eax, [mouse_x]
    sub eax, [desk_x + ebx*4]
    mov [drag_ox], eax
    mov eax, [mouse_y]
    sub eax, [desk_y + ebx*4]
    mov [drag_oy], eax
    mov eax, [desk_x + ebx*4]
    mov [drag_iox], eax
    mov eax, [desk_y + ebx*4]
    mov [drag_ioy], eax
    jmp .hi_done
.hi_ic_next:
    inc ebx
    jmp .hi_ic
.hi_rclick:
    cmp byte [mouse_rpress], 0
    je .hi_done
    ; right click during an active window/icon drag (LMB still held): ignore,
    ; otherwise the context menu would pop up mid-drag and stay open after
    ; the release
    cmp dword [drag_win], -1
    jne .hi_done
    cmp dword [drag_icon], -1
    jne .hi_done
    ; right click: dismiss the start menu, then pop the context menu
    cmp byte [start_menu_open], 0
    je .hi_r_nosm
    mov byte [start_menu_open], 0
    mov dword [sm_hover], -1
    call damage_menu
    call damage_taskbar
.hi_r_nosm:
    call ctx_show
    jmp .hi_done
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
    ; header click -> keep menu open
    sub eax, SM_Y
    cmp eax, SM_HDR
    jl .sm_keep
    sub eax, SM_HDR
    mov ecx, 10 * SM_ITEM_H
    cmp eax, ecx
    jl .sm_main
    sub eax, ecx
    cmp eax, SM_SEP
    jl .sm_keep
    sub eax, SM_SEP
    add eax, ecx
.sm_main:
    xor edx, edx
    mov ecx, SM_ITEM_H
    div ecx
    cmp eax, SM_ITEMS
    jae .sm_keep
    movzx ebx, byte [sm_app_ids + eax]
    mov byte [start_menu_open], 0
    mov dword [sm_hover], -1
    call damage_menu
    call damage_taskbar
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
    jmp shutdown_screen
.sm_close:
    mov byte [start_menu_open], 0
    mov dword [sm_hover], -1
    call damage_menu
    call damage_taskbar
    ret
.sm_keep:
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
    mov dword [paint_tool], 0       ; Paint v2: back to pencil, no live stroke,
    mov byte [pt_down], 0           ; no snapshots
    mov byte [undo_valid], 0
    mov byte [undo_shown], 0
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
    mov dword [next_win_id], 0
    mov dword [hover_icon], -1
    mov dword [sm_hover], -1
    mov byte [start_hover], 0
    mov byte [ctx_open], 0
    mov dword [ctx_hover], -1
    mov dword [drag_icon], -1
    mov byte [win_key_pressed], 0
    mov byte [snk_init], 0        ; next Snake open starts a fresh game
    call init_desk_pos            ; icons back to their default left column
    mov byte [cal_inited], 0
    mov byte [calc_inited], 0
    mov byte [scene_dirty], 1
    mov byte [sec_screen_open], 0
    mov byte [lock_open], 0
    mov byte [sec_hotkey], 0
    mov dword [sec_sel], 0
    mov dword [sec_hover], -1
    mov dword [tmgr_ctr], 0
    mov dword [tmgr_sel], -1
    mov dword [tmgr_sel_id], -1
    ; reset the calculator state too (README: Restart resets Calculator;
    ; calc_inited alone did nothing because app_calc never read it)
    mov dword [calc_acc], 0
    mov dword [calc_cur], 0
    mov byte [calc_op], 0
    mov byte [calc_new], 0
    mov byte [calc_dec], 0
    mov byte [calc_err], 0
    pop edi
    pop ecx
    pop eax
    ret

; ---------------------------------------------------------------------
;  Security screen (Ctrl+Alt+Del / Ctrl+Shift+Esc): modal full-screen
;  overlay drawn straight to the LFB.  Options: Lock / Task Manager /
;  Restart / Shut down / Cancel.  Mouse hover+click, arrows+Enter, Esc.
;  The main loop routes ALL input here while sec_screen_open=1.
; ---------------------------------------------------------------------
sec_screen_poll:
    cmp byte [sec_hotkey], 0           ; hotkey toggles it closed
    je .sp_nohk
    mov byte [sec_hotkey], 0
    jmp .sp_close
.sp_nohk:
    mov byte [win_key_pressed], 0      ; Win key is ignored while modal
    ; keep the chiptune alive: the main-loop tick section (app_music_tick)
    ; is skipped while the modal owns the screen, and the PIT would hold
    ; the last note forever
    mov eax, [ticks]
    cmp eax, [last_tick]
    je .sp_notick
    mov [last_tick], eax
    call app_music_tick
.sp_notick:
    call kbd_next_key                  ; arrows / Enter / Esc
    cmp eax, -1
    je .sp_mouse
    cmp eax, 128
    je .sp_up
    cmp eax, 129
    je .sp_down
    cmp eax, 10
    je .sp_enter
    cmp eax, 27
    je .sp_close
    jmp .sp_mouse
.sp_up:
    cmp dword [sec_sel], 0
    jbe .sp_mouse
    dec dword [sec_sel]
    mov byte [sec_dirty], 1
    jmp .sp_mouse
.sp_down:
    cmp dword [sec_sel], SEC_OPTS - 1
    jae .sp_mouse
    inc dword [sec_sel]
    mov byte [sec_dirty], 1
    jmp .sp_mouse
.sp_enter:
    mov eax, [sec_sel]
    jmp .sp_act
.sp_mouse:
    mov dword [sec_hover], -1          ; row under the mouse, or -1
    mov eax, [mouse_x]
    cmp eax, SEC_ROW_X
    jb .sp_outside
    cmp eax, SEC_ROW_X + SEC_ROW_W
    jae .sp_outside
    mov eax, [mouse_y]
    sub eax, SEC_ROW_Y0
    jl .sp_outside
    xor edx, edx
    mov ecx, SEC_ROW_ST
    div ecx
    cmp edx, SEC_ROW_H
    jae .sp_outside
    cmp eax, SEC_OPTS
    jae .sp_outside
    mov [sec_hover], eax
    cmp byte [mouse_lpress], 0
    je .sp_nom2
    mov byte [mouse_lpress], 0
    jmp .sp_act_h
.sp_outside:
    ; README: click outside the option rows = cancel.  The press edge must
    ; be consumed here or it would leak to the desktop behind the modal.
    mov byte [mouse_rpress], 0
    cmp byte [mouse_lpress], 0
    je .sp_draw
    mov byte [mouse_lpress], 0
    jmp .sp_close
.sp_nom2:
    mov byte [mouse_rpress], 0
    cmp dword [sec_hover], -1          ; mouse drives the selection too
    je .sp_draw
    mov eax, [sec_hover]
    cmp eax, [sec_sel]
    je .sp_draw
    mov [sec_sel], eax
    mov byte [sec_dirty], 1
.sp_draw:
    ; the screen is static unless the selection changed: redrawing the whole
    ; 1280x800 overlay on every 60 Hz wake burned ~15% CPU
    cmp byte [sec_dirty], 0
    je .sp_done
    mov byte [sec_dirty], 0
    call draw_sec_screen
    jmp .sp_done
.sp_close:
    mov byte [sec_screen_open], 0
    mov dword [sec_hover], -1
    mov byte [mouse_lpress], 0
    mov byte [mouse_rpress], 0
    mov byte [win_key_pressed], 0
    call full_damage
    jmp .sp_done
.sp_act_h:
    mov eax, [sec_hover]
.sp_act:
    cmp eax, 0
    je .sp_act_lock
    cmp eax, 1
    je .sp_act_tmgr
    cmp eax, 2
    je .sp_act_restart
    cmp eax, 3
    je .sp_act_shut
    jmp .sp_close                      ; 4 = Cancel
.sp_act_lock:
    mov byte [sec_screen_open], 0
    mov byte [lock_open], 1
    ; force an immediate clock refresh + first draw of the lock screen
    mov eax, [ticks]
    sub eax, 60
    mov [lock_tick], eax
    mov byte [lock_redraw], 1
    jmp .sp_done
.sp_act_tmgr:
    mov byte [sec_screen_open], 0
    mov dword [sec_hover], -1
    push dword APP_TMGR
    call open_window
    add esp, 4
    call full_damage
    jmp .sp_done
.sp_act_restart:
    mov byte [sec_screen_open], 0
    mov dword [sec_hover], -1
    call soft_restart
    call full_damage
    jmp .sp_done
.sp_act_shut:
    mov byte [sec_screen_open], 0
    jmp shutdown_screen                ; never returns
.sp_done:
    ret

draw_sec_screen:
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 0, 0, SCREEN_W, SCREEN_H, 0x000A1428
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 0, 0, SCREEN_W, 3, 0x0038BDF8
    ; ---- title ----
    push dword s_sd_logo
    push dword font_big
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 170
    draw_text_call font_big, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x007DD3FC, s_sd_logo
    push dword s_sec_sub
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 242
    draw_text_call font_ui, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x009FB4D6, s_sec_sub
    ; ---- option rows ----
    mov dword [sec_i], 0
.dsr:
    mov eax, [sec_i]
    cmp eax, SEC_OPTS
    jae .dsr_done
    mov eax, [sec_i]
    imul eax, eax, SEC_ROW_ST
    add eax, SEC_ROW_Y0
    mov [sec_ry], eax
    mov dword [sec_col], 0x0016233F
    mov dword [sec_ty], 0x002E3D5A
    mov eax, [sec_i]
    cmp eax, [sec_sel]
    jne .dsr_ns
    mov dword [sec_col], 0x00223558
    mov dword [sec_ty], 0x0038BDF8
.dsr_ns:
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, SEC_ROW_X, [sec_ry], SEC_ROW_W, SEC_ROW_H, [sec_col]
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, SEC_ROW_X, [sec_ry], 3, SEC_ROW_H, [sec_ty]
    mov eax, [sec_i]
    shl eax, 2
    add eax, s_sec_opts
    mov eax, [eax]
    mov [sec_w], eax
    push dword [sec_w]
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SEC_ROW_W
    sub ecx, eax
    sar ecx, 1
    add ecx, SEC_ROW_X
    mov [sec_tx], ecx
    mov eax, [sec_ry]
    add eax, 17
    mov [sec_ty], eax
    mov dword [sec_col], 0x00E8EDF5
    mov eax, [sec_i]
    cmp eax, [sec_sel]
    jne .dsr_lc
    mov dword [sec_col], 0x00F8FAFC
.dsr_lc:
    draw_text_call font_ui, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], [sec_col], [sec_w]
    inc dword [sec_i]
    jmp .dsr
.dsr_done:
    push dword s_sec_hint
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 690
    draw_text_call font_ui, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x006B7C99, s_sec_hint
    ret

; ---------------------------------------------------------------------
;  Lock screen: modal overlay with the big desktop clock.  Any key or
;  mouse button unlocks.  Keeps the clock buffers fresh while modal.
; ---------------------------------------------------------------------
lock_screen_poll:
    mov byte [win_key_pressed], 0      ; Win key is ignored while locked
    cmp byte [sec_hotkey], 0           ; consume, don't reopen while locked
    je .lp_nohk
    mov byte [sec_hotkey], 0
.lp_nohk:
    mov eax, [ticks]                   ; keep music + clock alive
    cmp eax, [last_tick]
    je .lp_noclock
    mov [last_tick], eax
    call app_music_tick                ; tick section of the main loop is skipped
    mov eax, [ticks]
    sub eax, [lock_tick]
    cmp eax, 60                        ; poll the RTC once per second
    jb .lp_noclock
    mov eax, [ticks]
    mov [lock_tick], eax
    call read_rtc
    call format_clock
    call format_dclk
    ; the lock screen shows HH:MM + the date only: redraw when either changed
    push ecx
    push esi
    push edi
    mov esi, bigt_buf
    mov edi, lock_prev
    mov ecx, 56
    repe cmpsb
    pop edi
    pop esi
    pop ecx
    je .lp_noclock
    push ecx
    push esi
    push edi
    mov esi, bigt_buf
    mov edi, lock_prev
    mov ecx, 56
    rep movsb
    pop edi
    pop esi
    pop ecx
    mov byte [lock_redraw], 1
.lp_noclock:
    call kbd_next_key
    cmp eax, -1
    je .lp_nomouse
    jmp .lp_unlock
.lp_nomouse:
    cmp byte [mouse_lpress], 0
    je .lp_nol
    jmp .lp_unlock
.lp_nol:
    cmp byte [mouse_rpress], 0
    je .lp_nom2
.lp_unlock:
    mov byte [lock_open], 0
    mov byte [mouse_lpress], 0
    mov byte [mouse_rpress], 0
    call full_damage
    jmp .lp_done
.lp_nom2:
    ; redraw only when the time changed or the screen just opened (a full
    ; 1280x800 repaint on every 60 Hz wake burned ~15% CPU)
    cmp byte [lock_redraw], 0
    je .lp_done
    mov byte [lock_redraw], 0
    call draw_lock_screen
.lp_done:
    ret

draw_lock_screen:
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 0, 0, SCREEN_W, SCREEN_H, 0x000A1428
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 0, 0, SCREEN_W, 3, 0x0038BDF8
    push dword s_lock_tap
    push dword font_bold
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 200
    draw_text_call font_bold, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x007DD3FC, s_lock_tap
    push dword bigt_buf
    push dword font_clock
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 290
    draw_text_clock_call font_clock, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x00F8FAFC, bigt_buf
    push dword datebuf
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 455
    draw_text_call font_ui, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x009FB4D6, datebuf
    push dword s_lock_hint
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sec_tx], ecx
    mov dword [sec_ty], 560
    draw_text_call font_ui, [lfb_base], SCREEN_W, SCREEN_H, [sec_tx], [sec_ty], 0x006B7C99, s_lock_hint
    ret

; ---------------------------------------------------------------------
; shutdown_screen: graceful power-off splash (~2 s) then ACPI S5, which
; makes QEMU exit (closing the app window).  Never returns.
; ---------------------------------------------------------------------
shutdown_screen:
    mov byte [mus_on], 0
    call stop_speaker
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 0, 0, SCREEN_W, SCREEN_H, 0x000A0F1E
    ; ---- logo row: 48px icon + "DemoOS" wordmark, centred ----
    push dword s_sd_logo
    push dword font_big
    call text_width
    add esp, 8
    mov [sd_tw], eax
    add eax, 60                 ; icon 48 + gap 12 + text
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sd_lx], ecx            ; icon x
    sprite_blit_call icons48, [lfb_base], SCREEN_W, SCREEN_H, [sd_lx], 300, 48, 48
    mov eax, [sd_lx]
    add eax, 60
    mov [sd_tx], eax
    draw_text_call font_big, [lfb_base], SCREEN_W, SCREEN_H, [sd_tx], 302, 0x007DD3FC, s_sd_logo
    ; ---- "Shutting down" + animated dots, centred ----
    push dword s_sd_text
    push dword font_bold
    call text_width
    add esp, 8
    mov [sd_sw], eax
    ; reserve 40px for dots on the right: total = sw + 40
    lea ecx, [eax + 40]
    mov edx, SCREEN_W
    sub edx, ecx
    shr edx, 1
    mov [sd_tx], edx
    mov eax, edx
    add eax, [sd_sw]
    add eax, 2
    mov [sd_dx], eax
    draw_text_call font_bold, [lfb_base], SCREEN_W, SCREEN_H, [sd_tx], 372, 0x00E8EDF5, s_sd_text
    ; ---- progress track + small caption ----
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 380, 430, 520, 8, 0x001C2742
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 380, 430, 520, 2, 0x0028385A
    ; centre "Please wait..." under the bar
    push dword s_sd_wait
    push dword font_ui
    call text_width
    add esp, 8
    mov ecx, SCREEN_W
    sub ecx, eax
    shr ecx, 1
    mov [sd_tx], ecx
    draw_text_call font_ui, [lfb_base], SCREEN_W, SCREEN_H, [sd_tx], 456, 0x006B7C99, s_sd_wait
    ; ---- animate for 120 ticks (2.0 s at 60 Hz) ----
    mov dword [sd_dots], 255
    mov dword [sd_pct], 0
    mov eax, [ticks]
    mov [sd_last], eax
.sd_loop:
    hlt
    mov eax, [ticks]
    cmp eax, [sd_last]
    je .sd_loop
    mov [sd_last], eax
    inc dword [sd_pct]
    ; progress bar fill: pct * 520 / 120
    mov eax, [sd_pct]
    imul eax, eax, 520
    xor edx, edx
    mov ecx, 120
    div ecx
    mov [sd_pw], eax
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, 380, 432, [sd_pw], 6, 0x0038BDF8
    ; dots: change every 12 ticks (0..3)
    mov eax, [sd_pct]
    xor edx, edx
    mov ecx, 12
    div ecx
    and eax, 3
    cmp eax, [sd_dots]
    je .sd_nodots
    mov [sd_dots], eax
    fill_rect_call [lfb_base], SCREEN_W, SCREEN_H, [sd_dx], 370, 38, 28, 0x000A0F1E
    mov eax, [sd_dots]
    shl eax, 2
    add eax, sd_dot_strs
    mov eax, [eax]
    mov [sd_dstr], eax
    draw_text_call font_bold, [lfb_base], SCREEN_W, SCREEN_H, [sd_dx], 372, 0x007DD3FC, [sd_dstr]
.sd_nodots:
    cmp dword [sd_pct], 120
    jb .sd_loop
    ; ---- power off: ACPI S5 (QEMU PIIX4: PM1a_CNT at 0x604, SLP_TYP=0) ----
    cli
    mov dx, 0x604
    mov ax, 0x2000
    out dx, ax
    ; fallback: Bochs/QEMU shutdown port 0x8900 ("Shutdown")
    mov dx, 0x8900
    mov al, 'S'
    out dx, al
    mov al, 'h'
    out dx, al
    mov al, 'u'
    out dx, al
    mov al, 't'
    out dx, al
    mov al, 'd'
    out dx, al
    mov al, 'o'
    out dx, al
    mov al, 'w'
    out dx, al
    mov al, 'n'
    out dx, al
.sd_halt:
    hlt
    jmp .sd_halt
s_ttl_shutdown db "Shutting down...", 0
s_sd_logo   db "DemoOS", 0
s_sd_text   db "Shutting down", 0
s_sd_wait   db "Please wait - your apps are closing safely", 0
s_sd_blank  db 0
s_sd_d1     db ".", 0
s_sd_d2     db "..", 0
s_sd_d3     db "...", 0
sd_dot_strs dd s_sd_d1, s_sd_d2, s_sd_d3
sd_tw   dd 0
sd_sw   dd 0
sd_lx   dd 0
sd_tx   dd 0
sd_dx   dd 0
sd_pw   dd 0
sd_pct  dd 0
sd_last dd 0
sd_dots dd 0
sd_dstr dd 0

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
;  Taskbar (panel) — dynamic layer: start button highlight, one icon
;  button per open window (active = accent bar, minimised = dim).
; ---------------------------------------------------------------------
damage_taskbar:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    push dword SCREEN_H
    push dword 372
    push dword PANEL_Y
    push dword 0
    call damage_add
    add esp, 16
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret

; tb_nth: EAX = k -> EAX = slot index of the k-th open window ordered by
; creation id (W_ID), or -1.  Preserves all other registers.
tb_nth:
    push ebx
    push ecx
    push edx
    push esi
    push edi
    mov edi, eax
    xor esi, esi
.tbn_outer:
    mov ebx, -1
    mov ecx, 0x7FFFFFFF
    xor edx, edx
.tbn_scan:
    cmp edx, MAX_WIN
    jae .tbn_pick
    mov eax, edx
    imul eax, eax, W_SIZE
    add eax, win_table
    cmp byte [eax + W_OPEN], 0
    je .tbn_next
    mov eax, [eax + W_ID]
    cmp eax, esi
    jbe .tbn_next
    cmp eax, ecx
    jae .tbn_next
    mov ecx, eax
    mov ebx, edx
.tbn_next:
    inc edx
    jmp .tbn_scan
.tbn_pick:
    cmp ebx, -1
    je .tbn_none
    test edi, edi
    jz .tbn_found
    dec edi
    mov esi, ecx
    jmp .tbn_outer
.tbn_found:
    mov eax, ebx
    jmp .tbn_ret
.tbn_none:
    mov eax, -1
.tbn_ret:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret

draw_taskbar_rc:
    push ebx
    push esi
    push edx
    ; ---- start button ----
    mov dword [tb_bg], 0
    cmp byte [start_menu_open], 0
    jne .tb_start_on
    cmp byte [start_hover], 0
    je .tb_start_chk
.tb_start_on:
    mov dword [tb_bg], 0x0024375C
.tb_start_chk:
    cmp dword [tb_bg], 0
    je .tb_start_icon
    mov eax, 8
    sub eax, [rc_x]
    mov [tb_rx], eax
    mov eax, PANEL_Y+5
    sub eax, [rc_y]
    mov [tb_ry], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [tb_rx], [tb_ry], 44, 40, [tb_bg]
    cmp byte [start_menu_open], 0
    je .tb_start_icon
    mov eax, 12
    sub eax, [rc_x]
    mov [tb_rx], eax
    mov eax, PANEL_Y+42
    sub eax, [rc_y]
    mov [tb_ry], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [tb_rx], [tb_ry], 36, 3, 0x0038BDF8
.tb_start_icon:
    mov eax, 12
    sub eax, [rc_x]
    mov [tb_rx], eax
    mov eax, PANEL_Y+9
    sub eax, [rc_y]
    mov [tb_ry], eax
    sprite_blit_call icons32, [rc_ptr], [rc_w], [rc_h], [tb_rx], [tb_ry], 32, 32
    ; ---- open-window buttons (stable creation order) ----
    xor esi, esi               ; button counter
.tb_lp:
    mov eax, esi
    call tb_nth
    cmp eax, -1
    je .tb_done
    mov ebx, eax               ; slot index
    mov edx, ebx
    imul edx, edx, W_SIZE
    add edx, win_table
    ; snapshot flags before any drawing call clobbers edx
    movzx eax, byte [edx + W_ACTIVE]
    mov [tb_act], eax
    movzx eax, byte [edx + W_MIN]
    mov [tb_min], eax
    movzx eax, byte [edx + W_APP]
    mov [tb_app], eax
    ; x = taskbar_x0 + esi*taskbar_step
    mov eax, esi
    imul eax, eax, taskbar_step
    add eax, taskbar_x0
    mov [tb_x], eax
    ; background colour
    mov dword [tb_bg], 0x001A2542
    cmp dword [tb_min], 0
    je .tb_chkact
    mov dword [tb_bg], 0x0010192E
.tb_chkact:
    cmp dword [tb_act], 0
    je .tb_fill
    mov dword [tb_bg], 0x00253C63
.tb_fill:
    mov eax, [tb_x]
    sub eax, [rc_x]
    mov [tb_rx], eax
    mov eax, taskbar_y
    sub eax, [rc_y]
    mov [tb_ry], eax
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [tb_rx], [tb_ry], taskbar_w, taskbar_h, [tb_bg]
    ; active accent bar at the bottom
    cmp dword [tb_act], 0
    je .tb_icon
    mov eax, [tb_rx]
    add eax, 4
    mov ecx, [tb_ry]
    add ecx, taskbar_h - 3
    mov [tb_rx2], eax
    mov [tb_ry2], ecx
    fill_rect_call [rc_ptr], [rc_w], [rc_h], [tb_rx2], [tb_ry2], taskbar_w - 8, 3, 0x0038BDF8
.tb_icon:
    mov eax, [tb_app]
    call app_icon_id
    imul eax, eax, 32*32*4
    add eax, icons32
    mov [tb_ic], eax
    mov eax, [tb_x]
    add eax, 4
    sub eax, [rc_x]
    mov [tb_rx], eax
    mov eax, taskbar_y
    add eax, 3
    sub eax, [rc_y]
    mov [tb_ry], eax
    sprite_blit_call [tb_ic], [rc_ptr], [rc_w], [rc_h], [tb_rx], [tb_ry], 32, 32
    inc esi
    jmp .tb_lp
.tb_done:
    pop edx
    pop esi
    pop ebx
    ret
tb_bg  dd 0
tb_x   dd 0
tb_rx  dd 0
tb_ry  dd 0
tb_rx2 dd 0
tb_ry2 dd 0
tb_ic  dd 0
tb_act dd 0
tb_min dd 0
tb_app dd 0

; tb_hit: click on a taskbar app button.  EAX=1 when handled.
tb_hit:
    push ebx
    push edx
    push esi
    mov esi, 0                 ; button counter
.tbh_lp:
    mov eax, esi
    call tb_nth
    cmp eax, -1
    je .tbh_none
    mov ebx, eax               ; slot index
    mov edx, ebx
    imul edx, edx, W_SIZE
    add edx, win_table
    ; button x range
    mov eax, esi
    imul eax, eax, taskbar_step
    add eax, taskbar_x0
    mov ecx, [mouse_x]
    sub ecx, eax
    jl .tbh_adv
    cmp ecx, taskbar_w
    jge .tbh_adv
    mov eax, [mouse_y]
    sub eax, taskbar_y
    jl .tbh_adv
    cmp eax, taskbar_h
    jge .tbh_adv
    ; hit: EDI = window struct (for focus_window/damage_win)
    mov edi, edx
    cmp byte [edi + W_MIN], 0
    jne .tbh_restore
    cmp byte [edi + W_ACTIVE], 0
    jne .tbh_min
    call focus_window
    jmp .tbh_done
.tbh_restore:
    call damage_win
    mov byte [edi + W_MIN], 0
    call focus_window
    mov byte [edi + W_ACTIVE], 1
    call damage_win
    jmp .tbh_done
.tbh_min:
    call damage_win
    mov byte [edi + W_MIN], 1
    mov byte [edi + W_ACTIVE], 0
    call activate_top
.tbh_done:
    call damage_taskbar
    mov eax, 1
    pop esi
    pop edx
    pop ebx
    ret
.tbh_adv:
    inc esi
    jmp .tbh_lp
.tbh_none:
    xor eax, eax
    pop esi
    pop edx
    pop ebx
    ret

; ---------------------------------------------------------------------
;  update_hover: recompute hover state for start button, start-menu row
;  and desktop icons; damage the regions that changed.  Call once/frame.
; ---------------------------------------------------------------------
update_hover:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi
    ; ---- start button hover ----
    xor ebx, ebx
    cmp byte [start_menu_open], 0
    jne .uh_start_on
    cmp dword [mouse_y], PANEL_Y+4
    jl .uh_start_cmp
    cmp dword [mouse_x], 6
    jl .uh_start_cmp
    cmp dword [mouse_x], 56
    jge .uh_start_cmp
.uh_start_on:
    mov ebx, 1
.uh_start_cmp:
    cmp bl, [start_hover]
    je .uh_menu
    mov [start_hover], bl
    call damage_taskbar
.uh_menu:
    ; ---- start menu hover row ----
    mov esi, -1
    cmp byte [start_menu_open], 0
    je .uh_sm_apply
    mov eax, [mouse_x]
    cmp eax, SM_X
    jb .uh_sm_apply
    cmp eax, SM_X + SM_W
    jae .uh_sm_apply
    mov eax, [mouse_y]
    sub eax, SM_Y + SM_HDR
    jl .uh_sm_apply
    mov ecx, 10 * SM_ITEM_H
    cmp eax, ecx
    jl .uh_sm_main
    sub eax, ecx
    cmp eax, SM_SEP
    jl .uh_sm_apply
    sub eax, SM_SEP
    add eax, ecx
.uh_sm_main:
    xor edx, edx
    mov ecx, SM_ITEM_H
    div ecx
    cmp eax, SM_ITEMS
    jae .uh_sm_apply
    mov esi, eax
.uh_sm_apply:
    cmp esi, [sm_hover]
    je .uh_icons
    mov [sm_hover], esi
    call damage_menu
.uh_icons:
    ; ---- desktop icon hover (only where the desktop is exposed) ----
    mov esi, -1
    cmp byte [start_menu_open], 0
    jne .uh_ic_apply
    cmp byte [ctx_open], 0
    jne .uh_ic_apply
    cmp dword [mouse_y], PANEL_Y
    jge .uh_ic_apply
    xor ebx, ebx
.uh_winlp:
    cmp ebx, MAX_WIN
    jae .uh_ic_scan
    mov edi, ebx
    imul edi, edi, W_SIZE
    add edi, win_table
    cmp byte [edi + W_OPEN], 0
    je .uh_winnext
    cmp byte [edi + W_MIN], 0
    jne .uh_winnext
    mov eax, [mouse_x]
    sub eax, [edi + W_X]
    jl .uh_winnext
    cmp eax, [edi + W_W]
    jge .uh_winnext
    mov eax, [mouse_y]
    sub eax, [edi + W_Y]
    jl .uh_winnext
    cmp eax, [edi + W_H]
    jl .uh_ic_apply
.uh_winnext:
    inc ebx
    jmp .uh_winlp
.uh_ic_scan:
    cmp dword [drag_icon], 0
    jge .uh_ic_apply          ; while dragging an icon: no hover card
    xor ebx, ebx
.uh_ic_lp:
    cmp ebx, desk_n
    jae .uh_ic_apply
    mov eax, [desk_x + ebx*4]
    sub eax, 18
    mov ecx, [mouse_x]
    sub ecx, eax
    jl .uh_ic_next
    cmp ecx, 84
    jge .uh_ic_next
    mov eax, [desk_y + ebx*4]
    sub eax, 5
    mov ecx, [mouse_y]
    sub ecx, eax
    jl .uh_ic_next
    cmp ecx, 84
    jge .uh_ic_next
    mov esi, ebx
    jmp .uh_ic_apply
.uh_ic_next:
    inc ebx
    jmp .uh_ic_lp
.uh_ic_apply:
    cmp esi, [hover_icon]
    je .uh_ctx
    mov ebx, [hover_icon]
    cmp ebx, 0
    jl .uh_newbox
    call hover_damage_box
.uh_newbox:
    mov [hover_icon], esi
    mov ebx, esi
    cmp ebx, 0
    jl .uh_ctx
    call hover_damage_box
.uh_ctx:
    ; ---- context menu hover row ----
    mov esi, -1
    cmp byte [ctx_open], 0
    je .uh_ctx_apply
    mov eax, [mouse_x]
    sub eax, [ctx_x]
    jl .uh_ctx_apply
    cmp eax, CTX_W
    jge .uh_ctx_apply
    mov eax, [mouse_y]
    sub eax, [ctx_y]
    jl .uh_ctx_apply
    sub eax, CTX_PAD
    jl .uh_ctx_apply
    xor edx, edx
    mov ecx, CTX_ITEM_H
    div ecx                      ; EAX = item index
    mov ebx, eax
    call ctx_nitems
    cmp ebx, eax
    jae .uh_ctx_apply
    mov esi, ebx
.uh_ctx_apply:
    cmp esi, [ctx_hover]
    je .uh_done
    mov [ctx_hover], esi
    call damage_ctx
.uh_done:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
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
    ; 1a) desktop icons (movable, drawn dynamically)
    call draw_desktop_icons_rc
    ; 1b) desktop centre clock (under windows, clipped, from cache)
    call draw_dclk_cached
    ; 1c) desktop icon hover card (under windows)
    call draw_icon_hover_rc
    ; 2) windows (clipped)
    call draw_windows_rc
    ; 3) start menu (clipped)
    cmp byte [start_menu_open], 0
    je .cd_nomenu
    call draw_start_menu_rc
.cd_nomenu:
    ; 3b) taskbar (start button + open-app buttons)
    call draw_taskbar_rc
    ; 3c) context menu (topmost popup)
    cmp byte [ctx_open], 0
    je .cd_noctx
    call draw_ctx_menu_rc
.cd_noctx:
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
;  Animation helpers (60 Hz tick)
;   anim_top_ok:  EDI = window, EBX = slot index -> EAX = 1 if nothing
;                 (higher window or the start menu) overlaps it on screen.
;   blit_win_part(EDI, rx, ry, rw, rh): copy a content-local rect from
;                 W_BUF straight to the LFB (fast path when topmost).
;   damage_win_part(EDI, rx, ry, rw, rh): mark that rect damaged so the
;                 compositor layers it properly (covered / partial windows).
; ---------------------------------------------------------------------
anim_top_ok:
    cmp byte [ctx_open], 0
    jne .ato_no
    cmp byte [start_menu_open], 0
    je .ato_wins
    mov eax, [edi + W_X]
    add eax, [edi + W_W]
    cmp eax, SM_X
    jle .ato_wins
    mov eax, [edi + W_Y]
    add eax, [edi + W_H]
    cmp eax, SM_Y
    jle .ato_wins
    cmp dword [edi + W_X], SM_X + SM_W
    jge .ato_wins
    cmp dword [edi + W_Y], SM_Y + SM_H
    jl .ato_no
.ato_wins:
    push ecx
    push edx
    mov ecx, ebx
    inc ecx
.ato_lp:
    cmp ecx, MAX_WIN
    jae .ato_yes
    mov edx, ecx
    imul edx, edx, W_SIZE
    add edx, win_table
    cmp byte [edx + W_OPEN], 0
    je .ato_next
    cmp byte [edx + W_MIN], 0
    jne .ato_next
    mov eax, [edx + W_X]
    add eax, [edx + W_W]
    cmp eax, [edi + W_X]
    jle .ato_next
    mov eax, [edi + W_X]
    add eax, [edi + W_W]
    cmp eax, [edx + W_X]
    jle .ato_next
    mov eax, [edx + W_Y]
    add eax, [edx + W_H]
    cmp eax, [edi + W_Y]
    jle .ato_next
    mov eax, [edi + W_Y]
    add eax, [edi + W_H]
    cmp eax, [edx + W_Y]
    jle .ato_next
    pop edx
    pop ecx
.ato_no:
    xor eax, eax
    ret
.ato_next:
    inc ecx
    jmp .ato_lp
.ato_yes:
    pop edx
    pop ecx
    mov eax, 1
    ret

blit_win_part:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    ; src = W_BUF + (ry*W_W + rx)*4
    mov eax, [ebp+12]        ; ry
    imul eax, [edi + W_W]
    add eax, [ebp+8]         ; + rx
    shl eax, 2
    add eax, [edi + W_BUF]
    mov esi, eax
    ; dst = lfb + ((W_Y + TITLE_H + ry)*SCREEN_W + W_X + rx)*4
    mov eax, [edi + W_Y]
    add eax, TITLE_H
    add eax, [ebp+12]
    imul eax, SCREEN_W
    add eax, [edi + W_X]
    add eax, [ebp+8]
    shl eax, 2
    add eax, [lfb_base]
    push dword [ebp+20]      ; h
    push dword [ebp+16]      ; w
    push dword SCREEN_W      ; dst_stride
    push dword [edi + W_W]   ; src_stride
    push eax                 ; dst
    push esi                 ; src
    call blit_rect
    add esp, 24
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

damage_win_part:
    push ebp
    mov ebp, esp
    push eax
    push ebx
    push ecx
    mov ebx, [edi + W_Y]
    add ebx, TITLE_H
    add ebx, [ebp+12]        ; y0
    mov eax, [ebp+20]        ; rh
    add eax, ebx             ; y1
    push eax
    mov ecx, [edi + W_X]
    add ecx, [ebp+8]         ; x0
    mov eax, [ebp+16]        ; rw
    add eax, ecx             ; x1
    push eax
    push ebx                 ; y0
    push ecx                 ; x0
    call damage_add
    add esp, 16
    pop ecx
    pop ebx
    pop eax
    pop ebp
    ret

; ---------------------------------------------------------------------
;  update_anim_windows: called once per 60 Hz tick. For each open,
;  non-minimised animated window (DEMOS / MUSIC): render the changing
;  part into W_BUF, then either blit just that rect straight to the LFB
;  (topmost window = fast path) or mark it damaged so the compositor
;  layers it correctly under other windows / the start menu.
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
    cmp eax, APP_SNAKE
    je .uaw_snake
    cmp eax, APP_TMGR
    je .uaw_tmgr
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
    test eax, eax
    jz .uaw_next
    call anim_top_ok
    test eax, eax
    jz .uaw_demos_dmg
    push dword DS_H
    push dword [edi + W_W]
    push dword 0
    push dword 0
    call blit_win_part
    add esp, 16
    jmp .uaw_next
.uaw_demos_dmg:
    push dword DS_H
    push dword [edi + W_W]
    push dword 0
    push dword 0
    call damage_win_part
    add esp, 16
    jmp .uaw_next
.uaw_music:
    cmp byte [mus_on], 0
    je .uaw_next
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_music_anim_bars
    add esp, 12
    call anim_top_ok
    test eax, eax
    jz .uaw_music_dmg
    push dword MUS_BARS_H
    push dword MBW
    push dword MUS_BARS_Y
    push dword 0
    call blit_win_part
    add esp, 16
    jmp .uaw_next
.uaw_music_dmg:
    push dword MUS_BARS_H
    push dword MBW
    push dword MUS_BARS_Y
    push dword 0
    call damage_win_part
    add esp, 16
    jmp .uaw_next
.uaw_snake:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_snake_anim
    add esp, 12
    test eax, eax
    jz .uaw_next
    call anim_top_ok
    test eax, eax
    jz .uaw_snake_dmg
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    push dword 0
    push dword 0
    call blit_win_part
    add esp, 16
    jmp .uaw_next
.uaw_snake_dmg:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    push dword 0
    push dword 0
    call damage_win_part
    add esp, 16
    jmp .uaw_next
.uaw_tmgr:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    mov eax, [edi + W_BUF]
    push eax
    call app_tmgr_anim
    add esp, 12
    test eax, eax
    jz .uaw_next
    call anim_top_ok
    test eax, eax
    jz .uaw_tmgr_dmg
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    push dword 0
    push dword 0
    call blit_win_part
    add esp, 16
    jmp .uaw_next
.uaw_tmgr_dmg:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    push dword 0
    push dword 0
    call damage_win_part
    add esp, 16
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
    ; keep the UNDO button label in sync with undo_valid (armed by a stroke,
    ; CLR or fill, disarmed by undo)
    mov al, [undo_valid]
    cmp al, [undo_shown]
    je .pw_und_ok
    mov [undo_shown], al
    call app_paint_toolbar
.pw_und_ok:
    ; the window may be covered by another window / the start menu / a
    ; context menu: only blit straight to the LFB when it is really on top,
    ; otherwise let the compositor layer it (a direct blit painted over the
    ; window above - "drawing through" it).
    call anim_top_ok             ; EDI = window, EBX = slot
    test eax, eax
    jz .pw_dmg
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    push dword 0
    push dword 0
    call blit_win_part
    add esp, 16
    jmp .pw_done
.pw_dmg:
    mov eax, [edi + W_H]
    sub eax, TITLE_H
    push eax
    mov eax, [edi + W_W]
    push eax
    push dword 0
    push dword 0
    call damage_win_part
    add esp, 16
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
    call init_desk_pos           ; icon positions (icons drawn dynamically now)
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
    ; ---- security hotkey / modal screens (Ctrl+Alt+Del style) ----
    cmp byte [sec_hotkey], 0
    je .ml_nohk
    mov byte [sec_hotkey], 0
    cmp byte [lock_open], 0
    jne .ml_nohk               ; locked: hotkey ignored until unlocked
    cmp byte [sec_screen_open], 0
    je .ml_sec_open
    mov byte [sec_screen_open], 0
    call full_damage
    jmp .ml_nohk
.ml_sec_open:
    mov byte [sec_screen_open], 1
    mov dword [sec_sel], 0
    mov dword [sec_hover], -1
    mov byte [start_menu_open], 0
    mov byte [ctx_open], 0
    mov dword [sm_hover], -1
    mov byte [sec_dirty], 1    ; first poll paints the screen
    mov byte [mouse_lpress], 0 ; drop any press edge from before the hotkey
    mov byte [mouse_rpress], 0
    jmp .ml_nohk
.ml_nohk:
    cmp byte [sec_screen_open], 0
    je .ml_nosec
    call sec_screen_poll       ; modal: owns input + redraws the LFB
    call cursor_show
    jmp .main
.ml_nosec:
    cmp byte [lock_open], 0
    je .ml_nolock
    call lock_screen_poll
    call cursor_show
    jmp .main
.ml_nolock:
    ; ---- input ----
    call handle_input
    call handle_keys
    call input_clear_edges
    ; ---- hover states (start button, menu rows, desktop icons) ----
    call update_hover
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
s_lbl_calc:     db "Calculator", 0
s_lbl_cal:      db "Calendar", 0
s_lbl_settings: db "Settings", 0
s_lbl_about:    db "About", 0
s_lbl_snake:    db "Snake", 0
s_lbl_restart:  db "Restart", 0
s_lbl_shutdown: db "Shut Down", 0
s_ttl_term:     db "Terminal", 0
s_ttl_paint:    db "Paint", 0
s_ttl_music:    db "Music Player", 0
s_ttl_demos:    db "Demo Gallery", 0
s_ttl_calc:     db "Calculator", 0
s_ttl_cal:      db "Calendar", 0
s_ttl_settings: db "Settings", 0
s_ttl_about:    db "About DemoOS", 0
s_ttl_snake:    db "Snake", 0
s_ttl_tmgr:     db "Task Manager", 0
s_tm_cpu:       db "CPU", 0
s_tm_mem:       db "Memory", 0
s_tm_pct:       db "%", 0
s_tm_run:       db "Running", 0
s_tm_end:       db "End Task", 0
s_tm_col_name:  db "Name", 0
s_tm_col_stat:  db "Status", 0
s_tm_col_mem:   db "Memory (KB)", 0
s_tm_sys:       db "System", 0
s_tm_desk:      db "Desktop Manager", 0
s_tm_input:     db "Input Handler", 0
s_sm_title:     db "DemoOS", 0
s_sm_sub:       db "v2.2  Desktop", 0
s_lbl_tmgr:     db "Task Manager", 0
; ---- security screen strings ----
s_sec_sub:      db "Security options", 0
s_sec_hint:     db "Esc or click outside to cancel", 0
s_sec_lock:     db "Lock", 0
s_sec_tmgr:     db "Task Manager", 0
s_sec_restart:  db "Restart", 0
s_sec_shut:     db "Shut down", 0
s_sec_cancel:   db "Cancel", 0
s_sec_opts:     dd s_sec_lock, s_sec_tmgr, s_sec_restart, s_sec_shut, s_sec_cancel
; ---- lock screen strings ----
s_lock_tap:     db "DemoOS is locked", 0
s_lock_hint:    db "Click or press any key to unlock", 0
s_ctx_focus:    db "Focus", 0
s_ctx_restore:  db "Restore", 0
s_ctx_minimize: db "Minimize", 0
s_ctx_close:    db "Close", 0
s_ctx_open:     db "Open", 0
s_ctx_minall:   db "Minimize All", 0
s_ctx_settings: db "Settings", 0
