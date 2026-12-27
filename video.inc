; ---------------------------------------------------------------------
;  Video / drawing primitives (32-bit cdecl-style, preserved regs)
; ---------------------------------------------------------------------

; void fill_rect(ptr, bw, bh, x, y, w, h, color)
;   Rows are filled with 16-byte SSE2 stores (4 pixels at a time).
fill_rect:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov eax, [ebp+20]       ; x
    mov ecx, [ebp+24]       ; y
    mov edx, eax
    add edx, [ebp+28]       ; x1
    mov ebx, ecx
    add ebx, [ebp+32]       ; y1
    test eax, eax
    jns .x0ok
    xor eax, eax
.x0ok:
    test ecx, ecx
    jns .y0ok
    xor ecx, ecx
.y0ok:
    cmp edx, 0
    jle .done
    cmp ebx, 0
    jle .done
    mov esi, [ebp+12]       ; bw
    cmp edx, esi
    jle .x1ok
    mov edx, esi
.x1ok:
    mov esi, [ebp+16]       ; bh
    cmp ebx, esi
    jle .y1ok
    mov ebx, esi
.y1ok:
    cmp eax, edx
    jge .done
    cmp ecx, ebx
    jge .done
    mov esi, ebx
    sub esi, ecx            ; rows
    sub edx, eax            ; cols
    ; dest = ptr + (y*bw + x)*4
    mov edi, ecx
    imul edi, [ebp+12]
    add edi, eax
    shl edi, 2
    add edi, [ebp+8]
    mov eax, [ebp+36]       ; color
    movd xmm1, eax
    pshufd xmm1, xmm1, 0
    ; edx = cols, esi = rows
.row:
    mov ecx, edx
    mov eax, ecx
    shr eax, 2
    jz .tail
.grp:
    movdqu [edi], xmm1
    add edi, 16
    dec eax
    jnz .grp
.tail:
    and ecx, 3
    jz .nextrow
    mov eax, [ebp+36]
.tail_lp:
    mov [edi], eax
    add edi, 4
    dec ecx
    jnz .tail_lp
.nextrow:
    mov ecx, [ebp+12]
    sub ecx, edx
    shl ecx, 2
    add edi, ecx
    dec esi
    jnz .row
.done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; ---------------------------------------------------------------------
; int draw_text(font, ptr, bw, bh, x, y, color, str)
;   returns pen X after the string
; Antialiased renderer: glyph rows store one 8-bit coverage byte per
; pixel (gamma-sharpened, faint fringe already removed), the colour is
; alpha-blended over the destination.
; Locals:
;  -16 font, -20 ptr, -24 bw, -28 bh, -32 penx, -36 peny, -40 color,
;  -44 line_height, -48 str, -52 glyph_w, -56 gx, -60 rowsptr,
;  -64 r, -68 py, -72 c, -76 dstrow, -80 rowptr, -84 outpx,
;  -88 rowbytes, -100 oldpx
; ---------------------------------------------------------------------
draw_text:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 112
    mov eax, [ebp+8]
    mov [ebp-16], eax
    movzx ecx, byte [eax]
    mov [ebp-44], ecx
    mov eax, [ebp+12]
    mov [ebp-20], eax
    mov eax, [ebp+16]
    mov [ebp-24], eax
    mov eax, [ebp+20]
    mov [ebp-28], eax
    mov eax, [ebp+24]
    mov [ebp-32], eax
    mov eax, [ebp+28]
    mov [ebp-36], eax
    mov eax, [ebp+32]
    mov [ebp-40], eax
    mov eax, [ebp+36]
    mov [ebp-48], eax
.char:
    mov esi, [ebp-48]
    movzx eax, byte [esi]
    inc esi
    mov [ebp-48], esi
    test eax, eax
    jz .done
    cmp eax, 32
    jae .chok
    mov eax, '?'
.chok:
    cmp eax, 126
    jbe .chok2
    mov eax, '?'
.chok2:
    sub eax, 32
    shl eax, 3
    add eax, [ebp-16]
    add eax, 4              ; glyph entry
    movzx ecx, byte [eax+4] ; ink width
    mov [ebp-52], ecx
    movsx edx, byte [eax+5] ; x offset
    add edx, [ebp-32]
    mov [ebp-56], edx       ; gx
    movzx ecx, byte [eax+6] ; advance
    add [ebp-32], ecx
    cmp dword [ebp-52], 0
    je .char
    mov ecx, [eax]          ; row data offset from font base
    add ecx, [ebp-16]
    mov [ebp-60], ecx
    mov eax, [ebp-52]
    mov [ebp-88], eax       ; row bytes = w (one byte per pixel)
    mov dword [ebp-64], 0   ; r = 0
.row:
    mov ecx, [ebp-64]
    cmp ecx, [ebp-44]       ; line height
    jae .char
    mov eax, [ebp-36]
    add eax, ecx
    mov [ebp-68], eax       ; py
    cmp eax, 0
    jl .nextrow
    cmp eax, [ebp-28]       ; bh
    jge .nextrow
    ; dstrow = ptr + (py * bw) * 4
    imul eax, [ebp-24]
    shl eax, 2
    add eax, [ebp-20]
    mov [ebp-76], eax
    ; rowptr = rowsptr + r * rowbytes
    mov eax, [ebp-88]
    imul eax, ecx
    add eax, [ebp-60]
    mov [ebp-80], eax
    ; skip row when the glyph is completely off-screen horizontally
    mov eax, [ebp-56]
    add eax, [ebp-52]
    test eax, eax
    jle .nextrow
    mov dword [ebp-72], 0   ; c = 0
.px:
    mov ecx, [ebp-72]
    cmp ecx, [ebp-52]
    jae .nextrow
    mov eax, [ebp-56]
    add eax, ecx            ; screen x
    cmp eax, 0
    jl .nextpx
    cmp eax, [ebp-24]
    jge .nextpx
    ; coverage byte
    mov edx, [ebp-80]
    movzx eax, byte [edx+ecx]
    test eax, eax
    jz .nextpx
    ; dest pointer = dstrow + (gx + c) * 4
    mov ecx, [ebp-56]
    add ecx, [ebp-72]
    mov edi, [ebp-76]
    lea edi, [edi+ecx*4]
    mov ecx, [ebp-40]       ; fg colour
    cmp eax, 250
    jae .full_ink
    jmp .blend
.full_ink:
    mov [edi], ecx          ; fully covered pixel
    jmp .nextpx
.blend:
    ; eax = coverage (1..249), ecx = fg, edx = dst pixel
    mov edx, [edi]
    mov ebx, ecx
    ; --- B ---
    mov ecx, ebx
    and ecx, 0xFF
    mov esi, edx
    and esi, 0xFF
    sub ecx, esi
    imul ecx, eax
    add ecx, 128
    sar ecx, 8
    add ecx, esi
    mov [ebp-84], ecx
    ; --- G ---
    mov ecx, ebx
    shr ecx, 8
    and ecx, 0xFF
    mov esi, edx
    shr esi, 8
    and esi, 0xFF
    sub ecx, esi
    imul ecx, eax
    add ecx, 128
    sar ecx, 8
    add ecx, esi
    shl ecx, 8
    or [ebp-84], ecx
    ; --- R ---
    mov ecx, ebx
    shr ecx, 16
    and ecx, 0xFF
    mov esi, edx
    shr esi, 16
    and esi, 0xFF
    sub ecx, esi
    imul ecx, eax
    add ecx, 128
    sar ecx, 8
    add ecx, esi
    shl ecx, 16
    or [ebp-84], ecx
    mov ecx, [ebp-84]
    mov [edi], ecx
.nextpx:
    inc dword [ebp-72]
    jmp .px
.nextrow:
    inc dword [ebp-64]
    jmp .row
.done:
    mov eax, [ebp-32]
    add esp, 112
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; ---------------------------------------------------------------------
; int draw_text_clock(font, ptr, bw, bh, x, y, color, str)
; int text_width_clock(font, str)
;   The big desktop clock now uses the same standard antialiased font
;   format (glyphs up to 63 px wide), so these are plain aliases.
; ---------------------------------------------------------------------
draw_text_clock:
    jmp draw_text

text_width_clock:
    jmp text_width

; ---------------------------------------------------------------------
; int text_width(font, str)
; ---------------------------------------------------------------------
text_width:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    mov esi, [ebp+12]
    xor eax, eax
.loop:
    movzx ecx, byte [esi]
    inc esi
    test ecx, ecx
    jz .done
    cmp ecx, 32
    jb .skip
    cmp ecx, 126
    ja .skip
    sub ecx, 32
    shl ecx, 3
    add ecx, [ebp+8]
    movzx edx, byte [ecx+10]  ; entry base +4, advance at +6 => +10 from font
    add eax, edx
.skip:
    jmp .loop
.done:
    pop esi
    pop ebx
    pop ebp
    ret

; ---------------------------------------------------------------------
; void sprite_blit(src, dst, dw, dh, x, y, sw, sh)
;  RGBA source (little-endian 0xAARRGGBB) alpha-blended onto 0x00RRGGBB.
;  Locals: -16 dst, -20 dw, -24 dh, -28 x, -32 y, -36 sw, -40 sh,
;          -44 sy, -48 sx, -52 srcptr, -56 alpha, -60 inv, -64 srcpix,
;          -68 destptr, -72 dy, -76 dx
; ---------------------------------------------------------------------
sprite_blit:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 80
    mov eax, [ebp+12]
    mov [ebp-16], eax
    mov eax, [ebp+16]
    mov [ebp-20], eax
    mov eax, [ebp+20]
    mov [ebp-24], eax
    mov eax, [ebp+24]
    mov [ebp-28], eax
    mov eax, [ebp+28]
    mov [ebp-32], eax
    mov eax, [ebp+32]
    mov [ebp-36], eax
    mov eax, [ebp+36]
    mov [ebp-40], eax
    mov dword [ebp-44], 0   ; sy
.sy:
    mov eax, [ebp-44]
    cmp eax, [ebp-40]
    jae .done
    mov eax, [ebp-32]
    add eax, [ebp-44]
    mov [ebp-72], eax       ; dy
    cmp eax, 0
    jl .nextsy
    cmp eax, [ebp-24]
    jge .nextsy
    ; src row pointer = src + sy*sw*4
    mov eax, [ebp-44]
    imul eax, [ebp-36]
    shl eax, 2
    add eax, [ebp+8]
    mov [ebp-52], eax
    mov dword [ebp-48], 0   ; sx
.sx:
    mov eax, [ebp-48]
    cmp eax, [ebp-36]
    jae .nextsy
    mov eax, [ebp-28]
    add eax, [ebp-48]
    mov [ebp-76], eax       ; dx
    cmp eax, 0
    jl .nextsx
    mov ecx, [ebp-20]
    cmp eax, ecx
    jge .nextsx
    ; src pixel
    mov eax, [ebp-48]
    mov edx, [ebp-52]
    mov eax, [edx+eax*4]
    test eax, eax
    jz .nextsx
    mov ecx, eax
    shr ecx, 24
    test ecx, ecx
    jz .nextsx
    mov [ebp-64], eax       ; srcpx
    ; dest pointer
    mov edx, [ebp-72]
    imul edx, [ebp-20]
    add edx, [ebp-76]
    mov edi, [ebp-16]
    lea edi, [edi+edx*4]
    mov [ebp-68], edi
    cmp ecx, 255
    jne .blend
    and eax, 0x00FFFFFF
    mov [edi], eax
    jmp .nextsx
.blend:
    mov [ebp-56], ecx       ; alpha
    mov eax, 256
    sub eax, ecx
    mov [ebp-60], eax       ; inv
    mov edx, [edi]          ; dst pixel
    ; B
    mov ebx, [ebp-64]
    and ebx, 0xFF
    imul ebx, [ebp-56]
    mov ecx, edx
    and ecx, 0xFF
    imul ecx, [ebp-60]
    add ebx, ecx
    shr ebx, 8
    mov eax, ebx
    ; G
    mov ebx, [ebp-64]
    shr ebx, 8
    and ebx, 0xFF
    imul ebx, [ebp-56]
    mov ecx, edx
    shr ecx, 8
    and ecx, 0xFF
    imul ecx, [ebp-60]
    add ebx, ecx
    shr ebx, 8
    shl ebx, 8
    or eax, ebx
    ; R
    mov ebx, [ebp-64]
    shr ebx, 16
    and ebx, 0xFF
    imul ebx, [ebp-56]
    mov ecx, edx
    shr ecx, 16
    and ecx, 0xFF
    imul ecx, [ebp-60]
    add ebx, ecx
    shr ebx, 8
    shl ebx, 16
    or eax, ebx
    mov edi, [ebp-68]
    mov [edi], eax
.nextsx:
    inc dword [ebp-48]
    jmp .sx
.nextsy:
    inc dword [ebp-44]
    jmp .sy
.done:
    add esp, 80
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; ---------------------------------------------------------------------
; void draw_line(ptr, bw, bh, x0, y0, x1, y1, color)
;   Bresenham line with clipping at buffer edges.
;   Locals: -16 ptr, -20 bw, -24 bh, -28 x0, -32 y0, -36 x1, -40 y1,
;           -44 dx, -48 dy, -52 sx, -56 sy, -60 err, -64 e2
; ---------------------------------------------------------------------
draw_line:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 64
    mov eax, [ebp+8]
    mov [ebp-16], eax
    mov eax, [ebp+12]
    mov [ebp-20], eax
    mov eax, [ebp+16]
    mov [ebp-24], eax
    mov eax, [ebp+20]
    mov [ebp-28], eax
    mov eax, [ebp+24]
    mov [ebp-32], eax
    mov eax, [ebp+28]
    mov [ebp-36], eax
    mov eax, [ebp+32]
    mov [ebp-40], eax
    ; dx = abs(x1-x0)
    mov eax, [ebp-36]
    sub eax, [ebp-28]
    mov edx, eax
    sar eax, 31
    xor edx, eax
    sub edx, eax
    mov [ebp-44], edx
    ; dy = abs(y1-y0)
    mov eax, [ebp-40]
    sub eax, [ebp-32]
    mov edx, eax
    sar eax, 31
    xor edx, eax
    sub edx, eax
    mov [ebp-48], edx
    ; sx
    mov dword [ebp-52], 1
    mov eax, [ebp-28]
    cmp eax, [ebp-36]
    jl .sxok
    mov dword [ebp-52], -1
.sxok:
    ; sy
    mov dword [ebp-56], 1
    mov eax, [ebp-32]
    cmp eax, [ebp-40]
    jl .syok
    mov dword [ebp-56], -1
.syok:
    mov eax, [ebp-44]
    sub eax, [ebp-48]
    mov [ebp-60], eax       ; err = dx - dy
.loop:
    mov eax, [ebp-28]
    cmp eax, 0
    jl .skip
    cmp eax, [ebp-20]
    jge .skip
    mov edx, [ebp-32]
    cmp edx, 0
    jl .skip
    cmp edx, [ebp-24]
    jge .skip
    imul edx, [ebp-20]
    add edx, eax
    mov eax, [ebp-16]
    mov ecx, [ebp+36]
    mov [eax+edx*4], ecx
.skip:
    mov eax, [ebp-28]
    cmp eax, [ebp-36]
    jne .step
    mov eax, [ebp-32]
    cmp eax, [ebp-40]
    je .done
.step:
    mov eax, [ebp-60]
    add eax, eax
    mov [ebp-64], eax       ; e2 = 2*err
    mov edx, [ebp-48]
    neg edx
    cmp eax, edx
    jle .skipx
    mov edx, [ebp-48]
    mov ecx, [ebp-60]
    sub ecx, edx            ; err -= dy
    mov [ebp-60], ecx
    mov eax, [ebp-28]
    add eax, [ebp-52]
    mov [ebp-28], eax
.skipx:
    mov eax, [ebp-64]
    cmp eax, [ebp-44]
    jge .skipy              ; step Y only when e2 < dx (was jle -> infinite loop)
    mov ecx, [ebp-60]
    add ecx, [ebp-44]       ; err += dx
    mov [ebp-60], ecx
    mov eax, [ebp-32]
    add eax, [ebp-56]
    mov [ebp-32], eax
.skipy:
    jmp .loop
.done:
    add esp, 64
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

; ---------------------------------------------------------------------
; void blit_rect(src, dst, src_stride_dw, dst_stride_dw, w_dw, h)
;  Opaque w*h dword copy, row by row (src/dst may have different strides).
;  Uses 16-byte SSE2 moves for the bulk of each row.
; ---------------------------------------------------------------------
blit_rect:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    push edx
    mov esi, [ebp+8]       ; src
    mov edi, [ebp+12]      ; dst
    mov ebx, [ebp+24]      ; w (dwords per row)
    mov edx, [ebp+28]      ; h (rows)
    test ebx, ebx
    jle .br_done
    test edx, edx
    jle .br_done
.br_row:
    mov ecx, ebx
    shl ecx, 2             ; bytes in row
    mov eax, ecx
    shr eax, 4
    jz .br_tail
.br_grp:
    movdqu xmm0, [esi]
    movdqu [edi], xmm0
    add esi, 16
    add edi, 16
    dec eax
    jnz .br_grp
.br_tail:
    and ecx, 15
    jz .br_after
.br_tb:
    mov al, [esi]
    mov [edi], al
    inc esi
    inc edi
    dec ecx
    jnz .br_tb
.br_after:
    mov eax, [ebp+16]      ; src_stride_dw
    sub eax, ebx
    shl eax, 2
    add esi, eax
    mov eax, [ebp+20]      ; dst_stride_dw
    sub eax, ebx
    shl eax, 2
    add edi, eax
    dec edx
    jnz .br_row
.br_done:
    pop edx
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

