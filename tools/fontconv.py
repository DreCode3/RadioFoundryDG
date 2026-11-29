#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""Convert a fixed-cell BDF bitmap font, or a monospaced TrueType font, into the C data the UI draws with
(core/ui/font.h).

    tools/fontconv.py FONT.bdf NAME LICENSE_FILE SPDX_ID > core/ui/fonts/NAME.inc
    tools/fontconv.py --ttf WxH:ASCENT FONT.ttf NAME LICENSE_FILE SPDX_ID > core/ui/fonts/NAME.inc
    tools/fontconv.py --reencode core/ui/fonts/NAME.inc > NAME.inc.new

Output: `NAME_bits[]`, glyphs in the order 0x20..0x7E, the extra code points below, then Latin-1 0xA0..0xFF (inside
`#if FONT_LATIN1`: only a build with a translation links them, core/ui/fonts.c), and `NAME_index[]`, where each
glyph starts in it. A glyph is its first inked row, its number of rows from there to the last inked one, then
those rows of `ceil(width * bpp / 8)` bytes, MSB = leftmost pixel: the blank rows above and below are not stored. A
glyph whose rows another glyph before it already has stores only the rest (bit 7 of its row count, then its runs
borrowed: compose() below; core/ui/fonts.c font_row reads them), and `NAME_ROWS_FNV` is a hash of every glyph's rows
as drawn, which tests/host/fontRowsTest.c checks the reader against. --reencode reads such a file back and writes it
in the current form, the header kept, for a change of form without the font's source. A BDF font gives 1 bit a
pixel. A TrueType font is scaled so its advance is the cell width, drawn anti-aliased with its baseline ASCENT rows
from the top, and kept as 2 bits a pixel (coverage 0..3; four levels look the same as more on the panels, and 16-color
frame buffers have no room for more blends). It needs Pillow with FreeType. Glyphs the font lacks are all zero and
their bit is set in `NAME_MISSING` (the UI then draws a fallback). The font's own copyright and license text are
carried into the header of the generated file.
"""
import re
import sys

# Extra glyphs after ASCII, in slot order (core/ui/font.h GLYPH_*)
EXTRAS = [0x2026, 0x00B7, 0x2192, 0x00B0]
# The accented letters and signs of Western European languages, after the extras (core/ui/font.h FONT_LATIN1_FIRST)
LATIN1 = list(range(0xA0, 0x100))


def parse(path):
    props = {}
    comments = []
    glyphs = {}
    with open(path, encoding="ascii", errors="replace") as f:
        lines = f.read().splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("COMMENT"):
            comments.append(line[8:] if len(line) > 8 else "")
        elif line.startswith("FONTBOUNDINGBOX"):
            props["bbx"] = [int(v) for v in line.split()[1:5]]
        elif line.startswith("FONT_ASCENT"):
            props["ascent"] = int(line.split()[1])
        elif line.startswith("FONT_DESCENT"):
            props["descent"] = int(line.split()[1])
        elif line.startswith("STARTCHAR"):
            enc = None
            bbx = None
            rows = []
            i += 1
            while not lines[i].startswith("ENDCHAR"):
                l = lines[i]
                if l.startswith("ENCODING"):
                    enc = int(l.split()[1])
                elif l.startswith("BBX"):
                    bbx = [int(v) for v in l.split()[1:5]]
                elif l.startswith("BITMAP"):
                    i += 1
                    while not lines[i].startswith("ENDCHAR"):
                        rows.append(lines[i].strip())
                        i += 1
                    break
                i += 1
            if enc is not None and bbx is not None:
                glyphs[enc] = (bbx, rows)
        i += 1
    return props, comments, glyphs


def render(props, glyph):
    cw, ch = props["bbx"][0], props["bbx"][1]
    ascent = props["ascent"]
    (gw, gh, gx, gy), rows = glyph
    cell = [[0] * cw for _ in range(ch)]
    top = ascent - (gy + gh)
    for r, hexrow in enumerate(rows[:gh]):
        bits = int(hexrow, 16) if hexrow else 0
        nbits = len(hexrow) * 4
        for c in range(gw):
            if bits >> (nbits - 1 - c) & 1:
                y, x = top + r, gx + c
                if 0 <= y < ch and 0 <= x < cw:
                    cell[y][x] = 1
    stride = (cw + 7) // 8
    out = []
    for y in range(ch):
        for b in range(stride):
            v = 0
            for k in range(8):
                x = b * 8 + k
                if x < cw and cell[y][x]:
                    v |= 0x80 >> k
            out.append(v)
    return out


def ttf_glyphs(path, cw, ch, ascent):
    """Coverage 0..3 per pixel of each glyph the font has, keyed by code point"""
    from PIL import Image, ImageDraw, ImageFont
    probe = ImageFont.truetype(path, 100)
    font = ImageFont.truetype(path, cw * 100 / probe.getlength("0"))
    cmap = set()
    try:
        from fontTools.ttLib import TTFont
        cmap = set(TTFont(path).getBestCmap())
    except ImportError:
        cmap = None
    glyphs = {}
    for code in list(range(0x20, 0x7F)) + EXTRAS + LATIN1:
        if cmap is not None and code not in cmap:
            continue
        img = Image.new("L", (cw, ch), 0)
        ImageDraw.Draw(img).text((0, ascent), chr(code), font=font, fill=255, anchor="ls")
        px = img.load()
        glyphs[code] = [[(px[x, y] * 3 + 127) // 255 for x in range(cw)] for y in range(ch)]
    return glyphs


def pack(cell, bpp):
    cw = len(cell[0])
    stride = (cw * bpp + 7) // 8
    per = 8 // bpp
    out = []
    for row in cell:
        for b in range(stride):
            v = 0
            for k in range(per):
                x = b * per + k
                if x < cw:
                    v |= row[x] << (8 - bpp * (k + 1))
            out.append(v)
    return out


def fnv(glyphs):
    """FNV-1a over every glyph's first row, row count and rows, as font_row gives them (fontRowsTest.c)"""
    h = 0x811C9DC5
    for top, rows in glyphs:
        for v in [top, len(rows)] + [b for r in rows for b in r]:
            h = ((h ^ v) * 0x01000193) & 0xFFFFFFFF
    return h


def compose(glyphs, stride):
    """Each glyph as stored: [top, n] and its rows, or, where that is shorter, the rows a glyph before it already has
    taken from there. Such a glyph is [top, n | 0x80, runs], then three bytes a run: a 16-bit word, low byte first,
    of its first row here (bits 0-4), its length less one (5-9) and its first row there (10-14), then the glyph it is
    in; then its own rows, the ones no run covers. A run's rows may be borrowed there in turn: the reader follows them
    (core/ui/fonts.c font_row)"""
    out = []
    for slot, (top, rows) in enumerate(glyphs):
        n = len(rows)
        # The longest run of rows from each row on that a glyph before this one has: the first such glyph and row
        best = [(0, 0, 0)] * n
        for i in range(min(n, 32)):
            for src in range(slot):
                srows = glyphs[src][1]
                for b in range(min(len(srows), 32)):	# a run's rows and length fit in 5 bits each
                    k = 0
                    while i + k < n and b + k < len(srows) and k < 32 and rows[i + k] == srows[b + k]:
                        k += 1
                    if k > best[i][0]:
                        best[i] = (k, src, b)
        # The fewest bytes for rows[:i], then the fewest runs: an own row costs its bytes, a run 3
        cost = [(0, 0)] + [None] * n
        how = [None] * (n + 1)
        for i in range(n):
            if cost[i] is None:
                continue
            c, runs = cost[i]
            if cost[i + 1] is None or (c + stride, runs) < cost[i + 1]:
                cost[i + 1], how[i + 1] = (c + stride, runs), None
            k, src, b = best[i]
            for m in range(1, k + 1):
                if cost[i + m] is None or (c + 3, runs + 1) < cost[i + m]:
                    cost[i + m], how[i + m] = (c + 3, runs + 1), (i, src, b)
        plain = [top, n] + [v for r in rows for v in r]
        if n == 0 or cost[n][1] == 0 or cost[n][0] + 1 >= n * stride:
            out.append(plain)
            continue
        runs, own, i = [], [], n
        while i > 0:
            if how[i] is None:
                own.insert(0, rows[i - 1])
                i -= 1
            else:
                at, src, b = how[i]
                v = at | (i - at - 1) << 5 | b << 10
                runs.insert(0, [v & 0xFF, v >> 8, src])
                i = at
        out.append([top, n | 0x80, len(runs)] + [v for r in runs for v in r] + [v for r in own for v in r])
    return out


def write_inc(w, name, cw, ch, ascent, missing, bpp, codes, has_l1, glyphs):
    """The part of NAME.inc after its header: the defines, NAME_bits[] and NAME_index[] (glyphs: (top, rows) each)"""
    N = name.upper()
    w("#define %s_W %d\n#define %s_H %d\n#define %s_ASCENT %d\n#define %s_MISSING 0x%02Xu\n#define %s_BPP %d\n"
      "#define %s_LATIN1 %d\n#define %s_ROWS_FNV 0x%08Xu\n\n"
      % (N, cw, N, ch, N, ascent, N, missing, N, bpp, N, 1 if has_l1 else 0, N, fnv(glyphs)))
    glyphs_out = compose(glyphs, (cw * bpp + 7) // 8)
    index, offset = [], 0
    for glyph in glyphs_out:
        index.append(offset)
        offset += len(glyph)
    if offset > 0xFFFF:
        raise SystemExit("font too large for 16-bit offsets")
    first_l1 = len(codes) - len(LATIN1) if has_l1 else len(codes) + 1
    w("static const uint8_t %s_bits[] = {\n" % name)
    for slot, (code, g) in enumerate(zip(codes, glyphs_out)):
        if slot == first_l1:
            w("#if FONT_LATIN1\n")
        label = chr(code) if 0x20 < code < 0x7F and chr(code) not in "\\" else "U+%04X" % code
        if slot >= first_l1 and code not in (0xA0, 0xAD):
            label += " " + chr(code)
        w("\t" + ",".join("0x%02X" % v for v in g) + ",\t// %s\n" % label)
    w("#endif\n};\n\n" if has_l1 else "};\n\n")
    w("static const uint16_t %s_index[] = {\n" % name)
    parts = ((index[:first_l1], "#if FONT_LATIN1\n"), (index[first_l1:], "#endif\n")) if has_l1 else ((index, ""),)
    for part, close in parts:
        for i in range(0, len(part), 12):
            w("\t" + ",".join("%d" % v for v in part[i:i + 12]) + ",\n")
        w(close)
    w("};\n")


def reencode(path):
    """An existing NAME.inc in the current form: its header as it is, its glyphs read back (borrowed rows too)"""
    with open(path, encoding="utf-8") as f:
        text = f.read()
    header = text[:text.index("#define ")]
    name = re.search(r"static const uint8_t (\w+)_bits\[\]", text).group(1)
    N = name.upper()
    val = {k: int(re.search(r"#define %s_%s (0x[0-9A-Fa-f]+|\d+)u?\n" % (N, k), text).group(1), 0)
           for k in ("W", "H", "ASCENT", "MISSING", "BPP", "LATIN1")}
    stride = (val["W"] * val["BPP"] + 7) // 8
    body = text[text.index("%s_bits[] = {" % name):]
    body = body[:body.index("\n};")]
    glyphs = []
    for line in body.splitlines()[1:]:
        if line.startswith("#"):
            continue
        g = [int(v, 16) for v in re.findall(r"0x([0-9A-F]{2})", line.split("//")[0])]
        top, n = g[0], g[1] & 0x7F
        if not g[1] & 0x80:
            glyphs.append((top, [g[2 + r * stride:2 + (r + 1) * stride] for r in range(n)]))
            continue
        runs = []
        for r in range(g[2]):
            v = g[3 + 3 * r] | g[4 + 3 * r] << 8
            runs.append((v & 31, (v >> 5 & 31) + 1, g[5 + 3 * r], v >> 10 & 31))
        own = g[3 + 3 * len(runs):]
        rows = []
        while len(rows) < n:
            run = next((r for r in runs if r[0] == len(rows)), None)
            if run:
                rows += glyphs[run[2]][1][run[3]:run[3] + run[1]]
            else:
                rows.append(own[:stride])
                own = own[stride:]
        glyphs.append((top, rows))
    has_l1 = bool(val["LATIN1"])
    codes = list(range(0x20, 0x7F)) + EXTRAS + (LATIN1 if has_l1 else [])
    if len(glyphs) != len(codes):
        raise SystemExit("%s: %d glyphs, %d expected" % (path, len(glyphs), len(codes)))
    sys.stdout.write(header)
    write_inc(sys.stdout.write, name, val["W"], val["H"], val["ASCENT"], val["MISSING"], val["BPP"], codes, has_l1,
              glyphs)
    return 0


def main():
    args = sys.argv[1:]
    if len(args) == 2 and args[0] == "--reencode":
        return reencode(args[1])
    ttf = None
    if len(args) == 6 and args[0] == "--ttf":
        size, asc = args[1].split(":")
        ttf = [int(v) for v in size.split("x")] + [int(asc)]
        args = args[2:]
    if len(args) != 4:
        sys.stderr.write(__doc__)
        return 2
    path, name, license_path, spdx = args
    if ttf:
        cw, ch, ascent = ttf
        glyphs, comments, bpp = ttf_glyphs(path, cw, ch, ascent), [], 2
        props = {"ascent": ascent}
    else:
        props, comments, glyphs = parse(path)
        cw, ch, bpp = props["bbx"][0], props["bbx"][1], 1
    with open(license_path, encoding="utf-8") as f:
        license_text = f.read().strip().splitlines()

    # A font without any Latin-1 letter (Spleen 5x8) leaves the range out: the UI shows the letters without accents
    def cell_of(code):
        if code not in glyphs:
            return None
        return pack(glyphs[code], 2) if ttf else render(props, glyphs[code])
    has_l1 = any(any(cell_of(c) or []) for c in LATIN1)
    codes = list(range(0x20, 0x7F)) + EXTRAS + (LATIN1 if has_l1 else [])
    missing = 0
    data = []
    for slot, code in enumerate(codes):
        cell = cell_of(code)
        if cell is not None and (any(cell) or code < 0x7F):
            data.append(cell)
        else:
            # Not in the font, or an extra drawn blank (Spleen 5x8's middle dot and degree): gfx.c draws it
            if code < 0x7F:
                raise SystemExit("font lacks ASCII 0x%02X" % code)
            if slot >= 95 + len(EXTRAS):
                # No-break space and soft hyphen may be blank; so may the degree sign and middle dot, which text
                # reaches through the extras (GLYPH_DEGREE, GLYPH_DOT) instead
                if code not in (0xA0, 0xAD, 0xB0, 0xB7):
                    raise SystemExit("font lacks Latin-1 0x%02X" % code)
                data.append(cell or [0] * (((cw * bpp + 7) // 8) * ch))
                continue
            missing |= 1 << (slot - 95)
            data.append([0] * (((cw * bpp + 7) // 8) * ch))

    out = []
    w = out.append
    # REUSE-IgnoreStart: a header written into the generated file, not this file's
    w("// SPDX-License-Identifier: %s\n" % spdx)
    # REUSE-IgnoreEnd
    if ttf:
        for l in license_text:
            m = re.match(r"Copyright (\d.*)", l)
            if m:
                w("// SPDX-FileCopyrightText: %s\n" % m.group(1))
    for c in comments:
        c = c.strip().lstrip("/*").rstrip("*/").strip()
        if c.startswith("*"):
            c = c[1:].strip()
        if c.startswith("Copyright"):
            w("// SPDX-FileCopyrightText: %s\n" % c[len("Copyright"):].strip(" (c)"))
    w("//\n// Generated by tools/fontconv.py from %s. Do not edit.\n" % path.rsplit("/", 1)[-1])
    if comments:
        w("// Original header:\n")
    for c in comments:
        w("//   %s\n" % c.rstrip())
    w("//\n// License of the font data:\n//\n")
    for l in license_text:
        w(("//   %s" % l).rstrip() + "\n")
    w("\n")
    stride = (cw * bpp + 7) // 8
    glyphs = []
    for g in data:
        rows = [g[r * stride:(r + 1) * stride] for r in range(ch)]
        inked = [r for r in range(ch) if any(rows[r])]
        top, n = (inked[0], inked[-1] - inked[0] + 1) if inked else (0, 0)
        glyphs.append((top, rows[top:top + n]))
    sys.stdout.write("".join(out))
    write_inc(sys.stdout.write, name, cw, ch, props["ascent"], missing, bpp, codes, has_l1, glyphs)
    return 0


if __name__ == "__main__":
    sys.exit(main())
