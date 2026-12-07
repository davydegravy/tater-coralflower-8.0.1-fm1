#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Teachie Beachie: the lessons' own fonts, with small letters, for the lesson pack.
#   python3 tools/mklessonfont.py "assets/fonts/google-sans/GoogleSans[GRAD,opsz,wght].ttf" assets/fonts/lessons-font.bin
# Google Sans SemiBold (SIL Open Font License 1.1, (c) The Google Sans Project Authors; assets/fonts/google-sans/OFL.txt),
# rendered into anti-aliased bitmaps exactly as tools/mkfont.py does for SLOOP's own fonts: a small size (cards and
# strips, 3 bits a pixel) and a large one (the big cards, 2 bits a pixel), each with every ASCII letter from the space
# to ~, so that a letter's place is its code less 32 (app/gfx.c). Run by hand when the typeface changes (it needs
# Pillow); the result is kept in the repository, and tools/mkcourse.py puts it in the pack without Pillow.
#
#
# Pictures (2026-11-25, the move to SLOOP 3.4.2): a few characters the lessons' words never use hold a small picture
# in place of their letter, drawn here at each size, as high as a capital, in the letters' own ink. A lesson file
# names one by a word (tutorial/tp/lesson.py, words()), and its width is measured as any letter's is.
#   @   a black key (SLOOP 3.4.2's drum grid picks a drum with one): [BLACK 2] in a lesson file is drawn as this
#       picture and 2 in a frame, the second black key from the left
#   }   a knob turned clockwise, {   counter-clockwise, |   either way (2026-11-29): a round arrow, as high as a
#       capital, its head at the top (the "either way" one open at the bottom, a head at each side, pointing down).
#       A lesson file never writes them: tutorial/tp/lesson.py (turn_icons) puts one in every knob's frame, the way
#       its step turns that knob ([KNOB1 }]), and the FM-1 reads the name in the frame without it (fw/main.c,
#       guide_ctl). A picture taller than a capital (an arrowhead reaching out) is centred on the capitals' height.
#
# The file: "TPF1", then for each font a u16 (where its block starts), then the blocks. A block: n, asc, height, cap,
# cap_top, bpp (one byte each), n glyphs of 8 bytes (w, h, x, y, adv, 0, u16 off: app/gfx.h's gfx_glyph), the bits.
import struct, sys
from PIL import Image, ImageDraw, ImageFont

FONT, OUT = sys.argv[1], sys.argv[2]
WEIGHT = int(sys.argv[3]) if len(sys.argv) > 3 else 600   # SemiBold (a third word on the command line: another weight, 400 to 700)
CHARS = [chr(c) for c in range(32, 127)]
SIZES = [("small", 18, 3), ("large", 34, 2)]           # the same letter heights as SLOOP's font_s and font_l (13 and 25)

SS = 8                                                 # a picture is drawn at 8 times its size, then shrunk: smooth edges
def black_key(cap):
    """the black key's picture, as high as a capital: two white keys in outline and the black key between them, filled
    (chosen 2026-11-25 over the key alone, a bar: "its easier to see that they are keys"). (its image, how far the
    pen moves on)"""
    w = round(cap * 0.85) | 1; t = max(1, round(cap / 13)); im = Image.new("L", (w * SS, cap * SS), 0); d = ImageDraw.Draw(im)
    bw = round(cap * 0.38) | 1; bh = round(cap * 0.62); x0 = (w - bw) // 2
    d.rounded_rectangle((0, 0, w * SS - 1, cap * SS - 1), radius=round(cap * SS * 0.14), outline=255, width=t * SS)
    d.rectangle(((w // 2 - t // 2) * SS, bh * SS, (w // 2 - t // 2 + t) * SS - 1, cap * SS - 1), fill=255)          # the line between the two white keys
    d.rounded_rectangle((x0 * SS, 0, (x0 + bw) * SS - 1, bh * SS - 1), radius=round(cap * SS * 0.07), fill=255)      # the black key
    d.rectangle((x0 * SS, 0, (x0 + bw) * SS - 1, t * SS), fill=255)                                                  # (square at the top edge)
    return im.resize((w, cap), Image.BOX), w + max(2, round(cap * 0.16))

import math
def turn(cap, cw):
    """a knob's turn: a round arrow, the circle as high as a capital, clockwise (cw) or counter-clockwise; the
    arrowhead at the top, pointing the way of the turn. The head reaches above the circle, so the picture is taller
    than a capital by that much (its third value), and is centred on the capitals' height"""
    w = cap + (cap % 2 == 0); t = max(2.0, cap / 6.0) * SS; r = (cap * SS - t) / 2 - 1.1 * SS
    h = t * 2.4; up = max(0, math.ceil((r + h * 0.85 + 0.5 * SS - cap * SS / 2) / SS))
    im = Image.new("L", (w * SS, (cap + up) * SS), 0); d = ImageDraw.Draw(im)
    cx = w * SS / 2; cy = up * SS + cap * SS / 2
    a0, a1 = 15, 270                                   # the arc, clockwise from a0 to a1 (0 is 3 o'clock, PIL's angles): it ends at the top
    d.arc((cx - r - t / 2, cy - r - t / 2, cx + r + t / 2, cy + r + t / 2), a0, a1, fill=255, width=int(t))
    e = math.radians(a1); ex, ey = cx + r * math.cos(e), cy + r * math.sin(e)      # the arc's end: the arrowhead there
    tx, ty = -math.sin(e), math.cos(e)                 # the way clockwise goes at that end
    nx, ny = math.cos(e), math.sin(e)
    tip = (ex + tx * h * 0.95, ey + ty * h * 0.95)
    d.polygon([tip, (ex + nx * h * 0.85 - tx * h * 0.1, ey + ny * h * 0.85 - ty * h * 0.1), (ex - nx * h * 0.85 - tx * h * 0.1, ey - ny * h * 0.85 - ty * h * 0.1)], fill=255)
    if not cw: im = im.transpose(Image.FLIP_LEFT_RIGHT)
    return im.resize((w, cap + up), Image.BOX), w + max(2, round(cap * 0.16)), up
def either(cap):
    """a knob that turns either way: the same circle as a turn's, open at the bottom, an arrowhead at each end level
    with its middle, pointing down the way it turns (chosen 2026-11-29). The heads reach past the circle's sides and
    below it: the picture is made wide and tall enough that none of them is cut, and is centred on the capitals'
    height (its third value: how much taller than a capital it is)"""
    t = max(2.0, cap / 6.0) * SS; r = (cap * SS - t) / 2 - 1.1 * SS; h = t * 1.9
    a0, a1 = 185, 355                                  # the arc, clockwise from a0 over the top to a1 (0 is 3 o'clock, PIL's angles)
    heads = []
    for ang, sgn in ((a1, 1), (a0, -1)):               # each end: its head, pointing the way the arc runs out there (around the circle's middle at 0, 0)
        e = math.radians(ang); ex, ey = r * math.cos(e), r * math.sin(e)
        tx, ty = -math.sin(e) * sgn, math.cos(e) * sgn; nx, ny = math.cos(e), math.sin(e)
        heads.append([(ex + tx * h * 0.95, ey + ty * h * 0.95), (ex + nx * h * 0.85 - tx * h * 0.1, ey + ny * h * 0.85 - ty * h * 0.1), (ex - nx * h * 0.85 - tx * h * 0.1, ey - ny * h * 0.85 - ty * h * 0.1)])
    pts = [p for hd in heads for p in hd]
    half = max(r + t / 2, max(abs(x) for x, _ in pts)) + 0.5 * SS                  # half the width, the heads' outer corners in
    w = math.ceil(2 * half / SS); w += (w % 2 == 0)
    top = -(r + t / 2) - 0.3 * SS; bot = max(r + t / 2, max(y for _, y in pts)) + 0.5 * SS
    hgt = max(cap, math.ceil((bot - top) / SS)); extra = hgt - cap
    im = Image.new("L", (w * SS, hgt * SS), 0); d = ImageDraw.Draw(im)
    cx, cy = w * SS / 2, -top + (hgt * SS - (bot - top)) / 2
    d.arc((cx - r - t / 2, cy - r - t / 2, cx + r + t / 2, cy + r + t / 2), a0, a1, fill=255, width=int(t))
    for hd in heads: d.polygon([(cx + x, cy + y) for x, y in hd], fill=255)
    return im.resize((w, hgt), Image.BOX), w + max(2, round(cap * 0.16)), extra
ICONS = {"@": black_key, "}": lambda cap: turn(cap, True), "{": lambda cap: turn(cap, False), "|": either}

def build(px, bpp):
    f = ImageFont.truetype(FONT, px); f.set_variation_by_axes([18, WEIGHT, 0])   # (the axes: optical size, weight, grade)
    asc, desc = f.getmetrics(); glyphs, bits = [], bytearray()
    hi = Image.new("L", (px * 3, px * 3), 0); ImageDraw.Draw(hi).text((px, px), "H", font=f, fill=255); hb = hi.getbbox()   # a capital: its top, its height
    for ch in CHARS:
        if ch in ICONS:                                # a picture in place of the letter, on the capitals' line
            got = ICONS[ch](hb[3] - hb[1]); pic, adv = got[0], got[1]; up = got[2] if len(got) > 2 else 0
            im = Image.new("L", (px * 3, px * 3), 0); im.paste(pic, (px, hb[1] - (up + 1) // 2))   # (a picture taller than a capital: centred on the capitals)
        else:
            adv = round(f.getlength(ch))
            im = Image.new("L", (px * 3, px * 3), 0); ImageDraw.Draw(im).text((px, px), ch, font=f, fill=255)
        bb = im.getbbox()
        if not bb: glyphs.append((0, 0, 0, 0, adv, len(bits))); continue
        x0, y0, x1, y1 = bb; off = len(bits); acc = n = 0
        for y in range(y0, y1):
            for x in range(x0, x1):                    # (MSB first, a glyph from a byte's start)
                acc = acc << bpp | (im.getpixel((x, y)) * ((1 << bpp) - 1) + 127) // 255; n += bpp
                while n >= 8: n -= 8; bits.append(acc >> n & 255); acc &= (1 << n) - 1
        if n: bits.append(acc << (8 - n) & 255)
        glyphs.append((x1 - x0, y1 - y0, x0 - px, y0 - px, adv, off))   # offsets from the pen (top of the em box)
    bits += b"\0\0"                                    # (gfx.c reads two bytes at a time)
    if len(bits) & 1: bits.append(0)
    if len(bits) > 0xFFFF: sys.exit("the bits are more than a glyph's offset can say")
    H = glyphs[ord("H") - 32]
    head = bytes([len(glyphs), asc, asc + desc, H[1], H[3], bpp])
    return head + b"".join(struct.pack("<BBbbBxH", *g) for g in glyphs) + bytes(bits), (asc, desc, H[1], glyphs)

blocks = []
for name, px, bpp in SIZES:
    b, (asc, desc, cap, glyphs) = build(px, bpp); blocks.append(b)
    print("%s: %d px, capitals %d high, %d bytes; widths: space %d, n %d, M %d" % (name, px, cap, len(b), glyphs[0][4], glyphs[ord("n") - 32][4], glyphs[ord("M") - 32][4]))
at = 4 + 2 * len(blocks); offs = []
for b in blocks: offs.append(at); at += len(b)
open(OUT, "wb").write(b"TPF1" + b"".join(struct.pack("<H", o) for o in offs) + b"".join(blocks))
print("%s: %d bytes" % (OUT, at))
