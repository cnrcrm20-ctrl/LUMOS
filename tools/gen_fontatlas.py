#!/usr/bin/env python3
"""LUMOS Poppins glif atlası üreticisi — tüm arayüz metni bu atlas'tan çizilir.

Her (stil, boyut) satırı için beyaz şeffaf zeminli glifler tek yatay şeride
dizilir (4-bit alfa), metrikler codepoint -> {x, w, advance}.
Çıktı: build/gen/fontatlas.h + build/gen/fontatlas.c
"""
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "build", "gen")
FONTS = os.path.join(ROOT, "third_party", "fonts")

REG = os.path.join(FONTS, "Poppins-Regular.ttf")
SB = os.path.join(FONTS, "Poppins-SemiBold.ttf")

ROWS = [
    ("FONT_R16", REG, 16),   # gövde, ipuçları (eski ölçek 1)
    ("FONT_B18", SB, 18),    # kart etiketleri (eski ölçek 2)
    ("FONT_B24", SB, 24),    # bölüm başlıkları (eski ölçek 3)
    ("FONT_B32", SB, 32),    # sayfa başlıkları (eski ölçek 4-6)
]

# Tam UTF-8 Türkçe: ASCII + çÇğĞıİöÖşŞüÜ
CHARS = sorted(set(chr(c) for c in range(32, 127)) | set("çÇğĞıİöÖşŞüÜ"))


def build_row(ttf, size, chars):
    """Bir (stil, boyut) için şerit görüntüsü + metrikler."""
    font = ImageFont.truetype(ttf, size)
    box_h = int(size * 1.5) + 1
    baseline = int(size * 1.15)

    cells = []
    pen = 0.0
    for ch in chars:
        adv = font.getlength(ch)
        x0 = int(round(pen))
        pen += adv
        x1 = int(round(pen))
        cells.append((ord(ch), x0, max(1, x1 - x0), max(1, int(round(adv)))))

    total_w = int(round(pen)) + 2
    img = Image.new("RGBA", (total_w, box_h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for (cp, x, w, _adv), ch in zip(cells, chars):
        d.text((x, baseline), ch, font=font,
               fill=(255, 255, 255, 255), anchor="ls")
    return img, cells


def emit_a4_bytes(img):
    """RGBA -> 4-bit alfa baytları (yüksek nibble önce)."""
    w, h = img.size
    a = img.convert("RGBA").split()[3]
    px = a.load()
    stride = (w + 1) >> 1
    data = []
    for y in range(h):
        for x in range(0, w, 2):
            hi = px[x, y] >> 4
            lo = (px[x + 1, y] >> 4) if x + 1 < w else 0
            data.append((hi << 4) | lo)
    return data, stride, w, h


def main():
    os.makedirs(OUT, exist_ok=True)

    h_path = os.path.join(OUT, "fontatlas.h")
    c_path = os.path.join(OUT, "fontatlas.c")

    with open(h_path, "w", encoding="utf-8") as fh:
        fh.write("""#pragma once
/* LUMOS Poppins glif atlası — otomatik üretim (tools/gen_fontatlas.py). */
#include <stdint.h>

typedef struct {
    uint16_t x;      /* şerit içinde X */
    uint16_t w;      /* glif genişliği */
    uint16_t adv;    /* kalem ilerlemesi */
} lumos_glyph_t;

typedef struct {
    const unsigned char *a4;   /* 4-bit alfa pikseller */
    uint16_t stride;           /* satır başı bayt */
    uint16_t w, h;             /* şerit boyutu */
    const lumos_glyph_t *glyphs;
    const uint16_t *cps;       /* codepoint'ler (artan sırada) */
    uint16_t n;
} lumos_font_t;

enum {
    FONT_R16 = 0,   /* Regular 16 — gövde, ipuçları */
    FONT_B18,       /* SemiBold 18 — kart etiketleri */
    FONT_B24,       /* SemiBold 24 — bölüm başlıkları */
    FONT_B32,       /* SemiBold 32 — sayfa başlıkları */
    FONT_COUNT
};

extern const lumos_font_t lumos_fonts[FONT_COUNT];
#define LUMOS_FONT_H(f)  (lumos_fonts[f].h)
""")

    with open(c_path, "w", encoding="utf-8") as fc:
        fc.write('#include "fontatlas.h"\n\n')
        total = 0
        meta = []
        for name, ttf, size in ROWS:
            img, cells = build_row(ttf, size, CHARS)
            data, stride, w, h = emit_a4_bytes(img)
            total += len(data)
            meta.append((name, stride, w, h, len(cells)))

            fc.write(f"static const unsigned char atlas_{name}[{len(data)}] = {{\n")
            for i in range(0, len(data), 16):
                chunk = ",".join(f"0x{b:02X}" for b in data[i:i + 16])
                fc.write(f"    {chunk},\n")
            fc.write("};\n")

            fc.write(f"static const lumos_glyph_t glyphs_{name}[] = {{\n")
            for cp, x, wcell, adv in cells:
                fc.write(f"    {{{x},{wcell},{adv}}},   /* U+{cp:04X} */\n")
            fc.write("};\n")

            fc.write(f"static const uint16_t cps_{name}[] = {{\n    ")
            for i in range(0, len(cells), 12):
                part = ",".join(f"0x{cp:04X}" for cp, *_ in cells[i:i + 12])
                fc.write(part + (",\n    " if i + 12 < len(cells) else "\n"))
            fc.write("};\n\n")
            print(f"  {name}: {w}x{h}, {len(cells)} glif, "
                  f"{len(data)} bayt (boyut {size})")

        fc.write("const lumos_font_t lumos_fonts[FONT_COUNT] = {\n")
        for name, stride, w, h, n in meta:
            fc.write(f"    {{ atlas_{name}, {stride}, {w}, {h}, "
                     f"glyphs_{name}, cps_{name}, {n}}},\n")
        fc.write("};\n")

    print(f"toplam {total} bayt ({total / 1024:.1f} KiB)")


if __name__ == "__main__":
    main()
