# Generates DemoOS 2.0 assets:
#   font_ui.bin / font_bold.bin / font_mono.bin / font_big.bin
#   icons32.bin, icons48.bin, cursor.bin
#   sine.asm (unsigned sine table for plasma / visualizer)
import math, os, struct, sys
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
WIN = r"C:\Windows\Fonts"

# ---------------------------------------------------------------------
#  1. Fonts: antialiased (8-bit alpha, gamma-sharpened) bitmap fonts
#  Binary format (all little-endian):
#    byte 0: line height H
#    byte 1: ascent (unused)
#    byte 2..3: reserved
#    then 95 entries (chars 32..126 = 0x20..0x7E), 8 bytes each:
#      dd row_offset (relative to font start)
#      db ink_width (0 = no pixels, max 63)
#      db x_offset (signed, relative to pen)
#      db advance
#      db 0
#    then H rows per non-empty glyph, each row ink_width bytes:
#      8-bit coverage per pixel (0..255, gamma-sharpened, faint fringe cut).
#    draw_text blends the colour over the destination using that coverage.
# ---------------------------------------------------------------------
def make_font(path, size, fixed_adv=None, name="", clock=False, gamma=1.85, cutoff=10):
    font = ImageFont.truetype(path, size)
    ascent, descent = font.getmetrics()
    line_h = ascent + descent
    pad = 12
    if clock:
        adv0 = int(round(font.getlength('0')))
        fixed_adv = None
    entries = []
    data = bytearray()
    for code in range(32, 127):
        ch = chr(code)
        if clock and not (ch.isdigit() or ch == ':'):
            entries.append((len(data), 0, 0, (adv0 // 2) if ch == ' ' else 0))
            continue
        adv = int(round(font.getlength(ch)))
        if fixed_adv:
            adv = fixed_adv
        if ch == ' ':
            entries.append((len(data), 0, 0, max(adv, 1)))
            continue
        cw = adv + 2 * pad + 24
        img = Image.new('L', (cw, line_h + 8), 0)
        ImageDraw.Draw(img).text((pad, 0), ch, font=font, fill=255)
        # bbox of visibly covered pixels (ignore tiny AA fringe)
        bb = img.point(lambda p: 255 if p >= cutoff else 0).getbbox()
        if not bb:
            entries.append((len(data), 0, 0, max(adv, 1)))
            continue
        x0, y0, x1, y1 = bb
        w = x1 - x0
        if w > 63:
            raise ValueError("glyph too wide: %r width %d" % (ch, w))
        xoff = x0 - pad
        off = len(data)
        for y in range(line_h):
            row = bytearray(w)
            for c in range(w):
                p = img.getpixel((x0 + c, y)) if y < img.height else 0
                if p:
                    a = int(round(255.0 * ((p / 255.0) ** gamma)))
                    if a < cutoff:
                        a = 0
                    elif a > 255:
                        a = 255
                    row[c] = a
            data += row
        entries.append((off, w, xoff, max(adv, 1)))
    out = bytearray()
    out += bytes([line_h, ascent, 0, 0])
    base = 4 + 95 * 8
    for (off, w, xoff, adv) in entries:
        out += struct.pack('<I', base + off)
        out += struct.pack('<B', w & 0xFF)
        out += struct.pack('<b', xoff)
        out += struct.pack('<B', min(adv, 255))
        out += b'\x00'
    out += data
    with open(name, "wb") as f:
        f.write(out)
    print("font %-12s: %dx line_h=%d entries=%d size=%d bytes" %
          (name, size, line_h, len(entries), len(out)))

# UI body text: Segoe UI Semibold 17px, 8-bit gamma-sharpened antialiasing.
make_font(WIN + r"\seguisb.ttf", 17, None, "font_ui.bin")
make_font(WIN + r"\segoeuib.ttf", 18, None, "font_bold.bin")
make_font(WIN + r"\consola.ttf", 16, 10, "font_mono.bin")
make_font(WIN + r"\segoeuib.ttf", 32, None, "font_big.bin")
# Desktop date line.
make_font(WIN + r"\seguisb.ttf", 21, None, "font_date.bin")
# Big desktop clock: 112px Bold digits + ':' (same standard 95-entry format).
make_font(WIN + r"\segoeuib.ttf", 112, None, "font_clock.bin", clock=True, gamma=1.7)

# ---------------------------------------------------------------------
#  2. Icons (32x32 and 48x48, RGBA stored as little-endian 0xAARRGGBB)
# ---------------------------------------------------------------------
ICON_NAMES = ["start", "terminal", "paint", "music", "demos",
              "settings", "about", "restart", "shutdown", "calc", "cal", "snake", "tmgr"]
ICON_PX = 32                       # design grid
SS = 4                             # supersampling
BIGFONT = WIN + r"\segoeuib.ttf"
MONOFONT = WIN + r"\consolab.ttf"
SANSFONT = WIN + r"\segoeuib.ttf"

def P(v, S):
    return int(round(v * S / 32.0))

def grad_rounded(S, c1, c2, radius=7):
    """Vertical gradient rounded square, returns RGBA image at S x S."""
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    grad = Image.new("RGBA", (S, S))
    gd = ImageDraw.Draw(grad)
    for y in range(S):
        t = y / max(1, S - 1)
        col = tuple(int(round(c1[i] + (c2[i] - c1[i]) * t)) for i in range(3)) + (255,)
        gd.line([(0, y), (S, y)], fill=col)
    mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, S - 1, S - 1], radius=P(radius, S), fill=255)
    img.paste(grad, (0, 0), mask)
    return img

def txt_center(img, text, font, cx, cy, fill):
    d = ImageDraw.Draw(img)
    bb = d.textbbox((0, 0), text, font=font)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    d.text((cx - tw / 2 - bb[0], cy - th / 2 - bb[1]), text, font=font, fill=fill)

def draw_icon(name, size):
    S = size * SS
    if name == "start":
        img = grad_rounded(S, (28, 36, 66), (18, 22, 44), 7)
        d = ImageDraw.Draw(img)
        cols = [(255, 95, 109), (255, 195, 113), (77, 208, 225), (124, 108, 255)]
        pos = [(6, 6), (16.6, 6), (6, 16.6), (16.6, 16.6)]
        for (x, y), c in zip(pos, cols):
            d.rounded_rectangle([P(x, S), P(y, S), P(x + 9.4, S), P(y + 9.4, S)],
                                radius=P(2.2, S), fill=c + (255,))
    elif name == "terminal":
        img = grad_rounded(S, (23, 33, 58), (12, 18, 34), 7)
        d = ImageDraw.Draw(img)
        d.rounded_rectangle([P(5, S), P(5, S), P(27, S), P(27, S)], radius=P(3, S),
                            outline=(77, 208, 225, 255), width=max(1, P(0.9, S)))
        for i, c in enumerate([(255, 95, 109), (255, 195, 113), (105, 240, 174)]):
            cx, cy, r = 8.5 + i * 2.6, 8.0, 0.85
            d.ellipse([P(cx - r, S), P(cy - r, S), P(cx + r, S), P(cy + r, S)], fill=c + (255,))
        f = ImageFont.truetype(MONOFONT, P(12, S))
        d.text((P(8, S), P(11, S)), ">_", font=f, fill=(124, 252, 154, 255))
    elif name == "paint":
        img = grad_rounded(S, (38, 48, 82), (19, 25, 48), 7)
        d = ImageDraw.Draw(img)
        # palette
        d.ellipse([P(5, S), P(7, S), P(25, S), P(26, S)], fill=(250, 244, 230, 255))
        d.ellipse([P(17.5, S), P(17.5, S), P(22, S), P(22, S)], fill=(38, 48, 82, 255))
        dots = [((10, 13), (255, 82, 82)), ((14.5, 10.5), (255, 193, 7)),
                ((19.5, 12), (76, 217, 100)), ((9.5, 18.5), (64, 196, 255)),
                ((14, 21.5), (186, 104, 255))]
        for (cx, cy), c in dots:
            d.ellipse([P(cx - 1.6, S), P(cy - 1.6, S), P(cx + 1.6, S), P(cy + 1.6, S)], fill=c + (255,))
        # brush
        d.line([(P(20, S), P(27, S)), (P(27, S), P(20, S))], fill=(255, 152, 0, 255), width=max(1, P(2.2, S)))
        d.ellipse([P(25.4, S), P(18.4, S), P(29.4, S), P(22.4, S)], fill=(255, 213, 79, 255))
    elif name == "music":
        img = grad_rounded(S, (88, 40, 150), (38, 20, 84), 7)
        d = ImageDraw.Draw(img)
        wcol = (255, 255, 255, 255)
        # two note heads + stems + beam
        d.ellipse([P(7, S), P(19, S), P(14, S), P(25, S)], fill=wcol)
        d.ellipse([P(18, S), P(16, S), P(25, S), P(22, S)], fill=wcol)
        d.rounded_rectangle([P(12.2, S), P(8, S), P(14, S), P(22.5, S)], radius=P(0.9, S), fill=wcol)
        d.rounded_rectangle([P(23.2, S), P(5, S), P(25, S), P(19.5, S)], radius=P(0.9, S), fill=wcol)
        d.polygon([(P(12.2, S), P(7, S)), (P(25, S), P(4, S)), (P(25, S), P(8.5, S)), (P(12.2, S), P(12, S))],
                  fill=(255, 110, 199, 255))
        # small sparkle
        cx, cy, r = 8.0, 8.0, 1.4
        d.ellipse([P(cx - r, S), P(cy - r, S), P(cx + r, S), P(cy + r, S)], fill=(124, 252, 255, 255))
    elif name == "demos":
        img = grad_rounded(S, (16, 42, 67), (9, 20, 40), 7)
        d = ImageDraw.Draw(img)
        # colored play triangles
        d.polygon([(P(10, S), P(7, S)), (P(25, S), P(16, S)), (P(10, S), P(25, S))], fill=(77, 208, 225, 255))
        d.polygon([(P(12.5, S), P(10, S)), (P(22.5, S), P(16, S)), (P(12.5, S), P(22, S))], fill=(255, 209, 102, 255))
        # sparkles
        for (cx, cy, r) in [(24, 7, 1.2), (7, 25, 1.0), (25.5, 24, 0.9)]:
            d.ellipse([P(cx - r, S), P(cy - r, S), P(cx + r, S), P(cy + r, S)], fill=(255, 255, 255, 255))
    elif name == "settings":
        img = grad_rounded(S, (55, 71, 79), (27, 38, 46), 7)
        d = ImageDraw.Draw(img)
        cx = cy = 16.0
        pts = []
        teeth = 8
        for i in range(teeth * 4):
            ang = 2 * math.pi * i / (teeth * 4)
            r = 10.2 if (i % 4) in (0, 1) else 7.2
            pts.append((P(cx + r * math.cos(ang), S), P(cy + r * math.sin(ang), S)))
        d.polygon(pts, fill=(207, 216, 220, 255))
        d.ellipse([P(cx - 4.4, S), P(cy - 4.4, S), P(cx + 4.4, S), P(cy + 4.4, S)], fill=(55, 71, 79, 255))
        d.ellipse([P(cx - 2.2, S), P(cy - 2.2, S), P(cx + 2.2, S), P(cy + 2.2, S)], fill=(77, 208, 225, 255))
    elif name == "about":
        img = grad_rounded(S, (25, 118, 210), (13, 71, 161), 7)
        d = ImageDraw.Draw(img)
        d.ellipse([P(6, S), P(6, S), P(26, S), P(26, S)], outline=(255, 255, 255, 255), width=max(1, P(1.5, S)))
        f = ImageFont.truetype(SANSFONT, P(17, S))
        txt_center(img, "i", f, S * 0.5, S * 0.5, (255, 255, 255, 255))
    elif name == "restart":
        img = grad_rounded(S, (46, 125, 50), (27, 94, 32), 7)
        d = ImageDraw.Draw(img)
        w = max(1, P(2.6, S))
        d.arc([P(6, S), P(6, S), P(26, S), P(26, S)], start=40, end=330, fill=(255, 255, 255, 255), width=w)
        # arrow head near the opening (upper right)
        d.polygon([(P(26.5, S), P(6, S)), (P(19.5, S), P(7.5, S)), (P(23.5, S), P(13, S))], fill=(255, 255, 255, 255))
    elif name == "shutdown":
        img = grad_rounded(S, (229, 57, 53), (183, 28, 28), 7)
        d = ImageDraw.Draw(img)
        w = max(1, P(2.6, S))
        d.arc([P(7.5, S), P(8.5, S), P(24.5, S), P(25.5, S)], start=300, end=240, fill=(255, 255, 255, 255), width=w)
        d.line([(P(16, S), P(5.5, S)), (P(16, S), P(15, S))], fill=(255, 255, 255, 255), width=w)
        d.ellipse([P(14.7, S), P(5.2, S), P(17.3, S), P(7.8, S)], fill=(255, 255, 255, 255))
        d.ellipse([P(14.7, S), P(13, S), P(17.3, S), P(15.6, S)], fill=(255, 255, 255, 255))
    elif name == "calc":
        img = grad_rounded(S, (52, 68, 114), (24, 32, 62), 7)
        d = ImageDraw.Draw(img)
        # display strip
        d.rounded_rectangle([P(6, S), P(6, S), P(26, S), P(12.5, S)], radius=P(1.6, S),
                            fill=(226, 232, 240, 255))
        d.rounded_rectangle([P(17, S), P(8, S), P(24, S), P(10.6, S)], radius=P(0.8, S),
                            fill=(56, 189, 248, 255))
        # 3 x 3 keypad, last key accented orange
        for r in range(3):
            for c in range(3):
                x = 6.6 + c * 6.6
                y = 15.2 + r * 4.9
                if r == 2 and c == 2:
                    col = (251, 146, 60, 255)
                elif c == 2:
                    col = (125, 211, 252, 255)
                else:
                    col = (148, 163, 184, 255)
                d.rounded_rectangle([P(x, S), P(y, S), P(x + 4.8, S), P(y + 3.4, S)],
                                    radius=P(0.9, S), fill=col)
    elif name == "cal":
        img = grad_rounded(S, (14, 116, 144), (21, 51, 92), 7)
        d = ImageDraw.Draw(img)
        # page
        d.rounded_rectangle([P(6, S), P(7, S), P(26, S), P(27, S)], radius=P(2.2, S),
                            fill=(248, 250, 252, 255))
        # red header band (rounded top, square bottom)
        d.rounded_rectangle([P(6, S), P(7, S), P(26, S), P(13.5, S)], radius=P(2.2, S),
                            fill=(239, 68, 68, 255))
        d.rectangle([P(6, S), P(11, S), P(26, S), P(13.5, S)], fill=(239, 68, 68, 255))
        # binder rings
        d.rounded_rectangle([P(10.2, S), P(4.5, S), P(12, S), P(8.5, S)], radius=P(0.8, S),
                            fill=(226, 232, 240, 255))
        d.rounded_rectangle([P(20, S), P(4.5, S), P(21.8, S), P(8.5, S)], radius=P(0.8, S),
                            fill=(226, 232, 240, 255))
        # day grid dots (today highlighted)
        for r in range(3):
            for c in range(4):
                x = 9.2 + c * 4.6
                y = 16.6 + r * 3.4
                col = (56, 189, 248, 255) if (r == 0 and c == 1) else (148, 163, 184, 255)
                d.rounded_rectangle([P(x, S), P(y, S), P(x + 2.4, S), P(y + 2.0, S)],
                                    radius=P(0.5, S), fill=col)
    elif name == "snake":
        img = grad_rounded(S, (13, 22, 38), (8, 12, 24), 7)
        d = ImageDraw.Draw(img)
        body = (76, 175, 80, 255)      # 0x4CAF50 - in-game body green
        head = (124, 252, 154, 255)    # 0x7CFC9A - in-game head green
        food = (255, 95, 109, 255)     # 0xFF5F6D - in-game food red
        # body: three rounded cells in a row, head leading to the right
        cs = 4.6
        for x in [6.2, 11.0, 15.8]:
            d.rounded_rectangle([P(x, S), P(17.2, S), P(x + cs, S), P(17.2 + cs, S)],
                                radius=P(1.3, S), fill=body)
        hx, hy = 20.6, 16.8
        d.rounded_rectangle([P(hx, S), P(hy, S), P(hx + cs + 0.6, S), P(hy + cs + 0.6, S)],
                            radius=P(1.5, S), fill=head)
        # eyes (facing right)
        d.ellipse([P(hx + 2.6, S), P(hy + 1.1, S), P(hx + 3.7, S), P(hy + 2.2, S)],
                  fill=(10, 15, 26, 255))
        d.ellipse([P(hx + 2.6, S), P(hy + 3.0, S), P(hx + 3.7, S), P(hy + 4.1, S)],
                  fill=(10, 15, 26, 255))
        # tongue
        d.line([(P(hx + cs + 0.6, S), P(hy + cs / 2 + 0.3, S)),
                (P(hx + cs + 2.4, S), P(hy + cs / 2 + 0.3, S))],
               fill=food, width=max(1, P(0.7, S)))
        # food pellet, upper right, with a highlight
        d.ellipse([P(22.5, S), P(6.5, S), P(26.3, S), P(10.3, S)], fill=food)
        d.ellipse([P(23.4, S), P(7.2, S), P(24.4, S), P(8.2, S)], fill=(255, 200, 205, 255))
    elif name == "tmgr":
        img = grad_rounded(S, (16, 44, 74), (9, 22, 44), 7)
        d = ImageDraw.Draw(img)
        # axis
        ax = (148, 163, 184, 255)
        d.line([(P(6, S), P(6, S)), (P(6, S), P(26, S)), (P(27, S), P(26, S))],
               fill=ax, width=max(1, P(1.0, S)))
        # activity bars (CPU-style)
        bars = [(8.5, 14), (12.5, 9), (16.5, 17), (20.5, 11), (24.0, 19)]
        for i, (x, top) in enumerate(bars):
            col = (56, 189, 248, 255) if i % 2 == 0 else (124, 252, 154, 255)
            d.rounded_rectangle([P(x, S), P(top, S), P(x + 2.6, S), P(25.2, S)],
                                radius=P(0.7, S), fill=col)
        # pulse / ECG line over the bars
        pc = (255, 209, 102, 255)
        d.line([(P(6.5, S), P(11, S)), (P(11, S), P(11, S)), (P(13.5, S), P(5.5, S)),
                (P(16, S), P(15.5, S)), (P(18.5, S), P(9.5, S)), (P(21, S), P(9.5, S)),
                (P(23, S), P(12.5, S)), (P(26.5, S), P(12.5, S))],
               fill=pc, width=max(1, P(1.1, S)), joint="curve")
    else:
        raise ValueError(name)
    return img.resize((size, size), Image.LANCZOS)

def pack_icons(next_size, filename):
    out = bytearray()
    sheet = Image.new("RGBA", (len(ICON_NAMES) * (next_size + 8) + 8, next_size + 16), (36, 40, 56, 255))
    for i, n in enumerate(ICON_NAMES):
        im = draw_icon(n, next_size)
        sheet.alpha_composite(im, (8 + i * (next_size + 8), 8))
        px = im.load()
        for y in range(next_size):
            for x in range(next_size):
                r, g, b, a = px[x, y]
                out += struct.pack('<I', (a << 24) | (r << 16) | (g << 8) | b)
    with open(filename, "wb") as f:
        f.write(out)
    print("icons %s: %d icons x %dx%d = %d bytes" % (filename, len(ICON_NAMES), next_size, next_size, len(out)))
    return sheet

sheet32 = pack_icons(32, "icons32.bin")
sheet48 = pack_icons(48, "icons48.bin")
# preview sheet (not used at runtime)
prev = Image.new("RGBA", (max(sheet32.width, sheet48.width), sheet32.height + sheet48.height), (36, 40, 56, 255))
prev.alpha_composite(sheet32, (0, 0)); prev.alpha_composite(sheet48, (0, sheet32.height))
prev.save("icons_preview.png")

# ---------------------------------------------------------------------
#  3. Mouse cursor (24x36, RGBA; hotspot top-left at 1,1)
# ---------------------------------------------------------------------
CW, CH = 24, 36
cs = 8
cim = Image.new("RGBA", (CW * cs, CH * cs), (0, 0, 0, 0))
cd = ImageDraw.Draw(cim)
pts = [(1.5, 1.5), (1.5, 27.5), (8.2, 21.6), (13.2, 33.5), (18.2, 31.4), (13.2, 20.2), (22.5, 19.2)]
pts_s = [(x * cs, y * cs) for x, y in pts]
# soft shadow
cd.polygon([(x + 1.2 * cs, y + 1.6 * cs) for x, y in pts], fill=(0, 0, 0, 110))
cd.line(pts_s + [pts_s[0]], fill=(10, 12, 20, 255), width=int(2.4 * cs), joint="curve")
cd.polygon(pts_s, fill=(255, 255, 255, 255))
# subtle inner highlight stripe
cd.line([(3.2 * cs, 5 * cs), (3.2 * cs, 22 * cs)], fill=(210, 225, 255, 255), width=int(0.7 * cs))
cim = cim.resize((CW, CH), Image.LANCZOS)
cout = bytearray()
px = cim.load()
for y in range(CH):
    for x in range(CW):
        r, g, b, a = px[x, y]
        cout += struct.pack('<I', (a << 24) | (r << 16) | (g << 8) | b)
with open("cursor.bin", "wb") as f:
    f.write(cout)
print("cursor.bin: %dx%d = %d bytes" % (CW, CH, len(cout)))

# ---------------------------------------------------------------------
#  4. Sine table (unchanged): sine_u8, 2048 bytes = 256-entry sine x8
# ---------------------------------------------------------------------
vals = [int(round(128 + 127 * math.sin(2 * math.pi * i / 256))) for i in range(256)]
rep = vals * 8
lines = ["; AUTO-GENERATED by gen_assets.py - do not edit",
         "; unsigned sine table x8 (2048 bytes): 128+round(127*sin(2*pi*i/256))",
         "sine_u8:"]
for i in range(0, 2048, 16):
    lines.append("    db " + ",".join(str(v) for v in rep[i:i + 16]))
with open("sine.asm", "w") as f:
    f.write("\n".join(lines) + "\n")

# ---------------------------------------------------------------------
#  5. Keyboard scancode set 1 -> ASCII / special key tables (US layout)
#     Special codes: 8 BS, 9 TAB, 10 ENTER, 27 ESC, 128..131 arrows.
# ---------------------------------------------------------------------
NORM = [0] * 128
SHIFT = [0] * 128

def setk(sc, n, s=None):
    NORM[sc] = ord(n) if isinstance(n, str) else n
    v = n if s is None else s
    SHIFT[sc] = ord(v) if isinstance(v, str) else v

setk(0x01, 27)
for i, (a, b) in enumerate(zip("1234567890-=", "!@#$%^&*()_+")):
    setk(0x02 + i, a, b)
setk(0x0E, 8)
setk(0x0F, 9)
for i, (a, b) in enumerate(zip("qwertyuiop", "QWERTYUIOP")):
    setk(0x10 + i, a, b)
setk(0x1A, '[', '{')
setk(0x1B, ']', '}')
setk(0x1C, 10)
for i, a in enumerate("asdfghjkl"):
    setk(0x1E + i, a, a.upper())
setk(0x27, ';', ':')
setk(0x28, "'", '"')
setk(0x29, '`', '~')
setk(0x2B, '\\', '|')
for i, a in enumerate("zxcvbnm"):
    setk(0x2C + i, a, a.upper())
setk(0x33, ',', '<')
setk(0x34, '.', '>')
setk(0x35, '/', '?')
setk(0x37, '*', '*')
setk(0x39, ' ', ' ')
setk(0x48, 128)   # up
setk(0x50, 129)   # down
setk(0x4B, 130)   # left
setk(0x4D, 131)   # right
klines = ["; AUTO-GENERATED by gen_assets.py - do not edit",
          "; scancode set 1 -> ASCII/special key (index = make code 0..127)"]
for name, tbl in (("keymap_norm", NORM), ("keymap_shift", SHIFT)):
    klines.append(name + ":")
    for i in range(0, 128, 16):
        klines.append("    db " + ",".join(str(v) for v in tbl[i:i + 16]))
with open("keymap.asm", "w") as f:
    f.write("\n".join(klines) + "\n")
print("OK: fonts, icons, cursor, sine.asm, keymap.asm generated")
