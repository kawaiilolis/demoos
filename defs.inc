; Shared constants and macros for DemoOS 2.2

SCREEN_W      equ 1280
SCREEN_H      equ 800
SCREEN_STRIDE equ SCREEN_W * 4
PANEL_H       equ 50
PANEL_Y       equ SCREEN_H - PANEL_H
TITLE_H       equ 40
BORDER_W      equ 2

MENU_W        equ 300
MENU_H        equ 404
MENU_X        equ 8
MENU_Y        equ PANEL_Y - MENU_H

MAX_WIN       equ 6
WIN_STRIDE    equ 0x00200000

BG_BASE       equ 0x02000000
PANEL_BASE    equ 0x02400000
MENU_BASE     equ 0x02480000
SCENE_BASE    equ 0x02800000
RECT_BASE     equ 0x02C00000   ; contiguous compose buffer for the damage rect
WIN_BASE      equ 0x03000000
DCLK_BASE     equ 0x03C00000   ; cached desktop-clock layer (DCLK_W x DCLK_H)
UNDO_BASE     equ 0x04000000   ; Paint undo snapshot (640*400*4 = 1 MB)
FLOODQ_BASE   equ 0x04100000   ; Paint flood-fill BFS queue (256K * 4 B = 1 MB)

CURSOR_W      equ 24
CURSOR_H      equ 36

; clock refresh region (bottom-right of panel) - targeted 1/s update,
; avoids a full-scene redraw (which caused a visible 1 Hz flicker)
CLK_X0        equ SCREEN_W - 130
CLK_Y0        equ PANEL_Y + 6
CLK_W         equ 125
CLK_H         equ PANEL_H - 8

; demos / music shared geometry
DS_W          equ 640
DS_H          equ 368
MUS_BARS_Y    equ 276
MUS_BARS_H    equ 124

; app ids
APP_TERM      equ 0
APP_PAINT     equ 1
APP_MUSIC     equ 2
APP_DEMOS     equ 3
APP_SETTINGS  equ 4
APP_ABOUT     equ 5
APP_CALC      equ 6
APP_CAL        equ 7
APP_SNAKE      equ 8
APP_TMGR       equ 9

; icon ids
ICON_START    equ 0
ICON_TERM     equ 1
ICON_PAINT    equ 2
ICON_MUSIC    equ 3
ICON_DEMOS    equ 4
ICON_SETTINGS equ 5
ICON_ABOUT    equ 6
ICON_RESTART  equ 7
ICON_SHUTDOWN equ 8
ICON_CALC     equ 9
ICON_CAL      equ 10
ICON_SNAKE    equ 11
ICON_TMGR     equ 12

; taskbar (panel) layout
taskbar_x0    equ 62
taskbar_step  equ 46
taskbar_y     equ PANEL_Y + 6
taskbar_w     equ 40
taskbar_h     equ 38

; window struct offsets (size 32)
W_OPEN        equ 0
W_ACTIVE      equ 1
W_MIN         equ 2
W_APP         equ 3
W_X           equ 4
W_Y           equ 8
W_W           equ 12
W_H           equ 16
W_BUF         equ 20
W_TITLE       equ 24
W_ID          equ 28
W_SIZE        equ 32
W_SIZE_SHIFT  equ 5

; Convenience macro for calling fill_rect(ptr,bw,bh,x,y,w,h,color)
%macro fill_rect_call 8
    push dword %8
    push dword %7
    push dword %6
    push dword %5
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call fill_rect
    add esp, 32
%endmacro

; draw_text(font, ptr, bw, bh, x, y, color, str)
%macro draw_text_call 8
    push dword %8
    push dword %7
    push dword %6
    push dword %5
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call draw_text
    add esp, 32
%endmacro

; draw_text_clock(font, ptr, bw, bh, x, y, color, str)
%macro draw_text_clock_call 8
    push dword %8
    push dword %7
    push dword %6
    push dword %5
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call draw_text_clock
    add esp, 32
%endmacro

; sprite_blit(src, dst, dw, dh, x, y, sw, sh)
%macro sprite_blit_call 8
    push dword %8
    push dword %7
    push dword %6
    push dword %5
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call sprite_blit
    add esp, 32
%endmacro

; draw_line(ptr, bw, bh, x0, y0, x1, y1, color)
%macro draw_line_call 8
    push dword %8
    push dword %7
    push dword %6
    push dword %5
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call draw_line
    add esp, 32
%endmacro

; blit_rect(src, dst, src_stride_dw, dst_stride_dw, w_dw, h)
%macro blit_rect_call 6
    push dword %6
    push dword %5
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call blit_rect
    add esp, 24
%endmacro

; damage_add(x0, y0, x1, y1) : add a damaged screen rect (x1/y1 exclusive)
%macro damage_call 4
    push dword %4
    push dword %3
    push dword %2
    push dword %1
    call damage_add
    add esp, 16
%endmacro

; 60 Hz timer tick counter (incremented by IRQ0 handler)
TICKS_HZ      equ 60
