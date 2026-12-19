#!/usr/bin/env python3
"""PNG -> C kaynak donusturucu (LUMOS gomulu varliklari).

Girdi:  assets/logo.png, assets/icons/*.png
Cikti:  build/gen/assets.h + build/gen/assets.c
  - Her piksel 0xAARRGGBB (uint32), satir satir, soldan saga
  - Logo 160x160, ikonlar 80x80 (LANCZOS ile kucultulur)
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
OUT_DIR = os.path.join(ROOT, "build", "gen")

LOGO_SIZE = 160
ICON_SIZE = 80

ICONS = ["settings", "files", "store", "browser", "media", "games",
         "bluetooth", "power", "desktop", "touch", "tv", "console"]


def emit(img, name, fh, fc, size=None):
    if size:
        img = img.resize((size, size), Image.LANCZOS)
    w, h = img.size
    px = img.convert("RGBA").load()
    fc.write(f"const unsigned int {name}[{w * h}] = {{\n")
    for y in range(h):
        row = []
        for x in range(w):
            r, g, b, a = px[x, y]
            row.append(f"0x{a:02X}{r:02X}{g:02X}{b:02X}")
        fc.write("    " + ",".join(row) + ",\n")
    fc.write("};\n\n")
    fh.write(f"extern const unsigned int {name}[{w * h}];\n")
    fh.write(f"#define {name.upper()}_W {w}\n")
    fh.write(f"#define {name.upper()}_H {h}\n")
    print(f"  {name}: {w}x{h}")


def emit_a4(img, name, fh, fc):
    """4-bit alfa paketi: satir basina (w+1)//2 bayt, ust nibble onceki piksel."""
    w, h = img.size
    a = img.convert("RGBA").split()[3]
    px = a.load()
    stride = (w + 1) >> 1
    fc.write(f"const unsigned char {name}[{stride * h}] = {{\n")
    for y in range(h):
        row = []
        for x in range(0, w, 2):
            hi = px[x, y] >> 4
            lo = (px[x + 1, y] >> 4) if x + 1 < w else 0
            row.append(f"0x{hi:X}{lo:X}")
        fc.write("    " + ",".join(row) + ",\n")
    fc.write("};\n\n")
    fh.write(f"extern const unsigned char {name}[];\n")
    fh.write(f"#define {name.upper()}_W {w}\n")
    fh.write(f"#define {name.upper()}_H {h}\n")
    print(f"  {name}: {w}x{h} a4")


def main_alpha4():
    """assets/text/*.png -> build/gen/texts.{c,h} (4-bit alfa)."""
    text_dir = os.path.join(ASSETS, "text")
    if not os.path.isdir(text_dir):
        print("assets/text yok — once 'make assets'", file=sys.stderr)
        return 1
    names = sorted(f[:-4] for f in os.listdir(text_dir)
                   if f.endswith(".png"))
    if not names:
        print("assets/text bos — once 'make assets'", file=sys.stderr)
        return 1
    os.makedirs(OUT_DIR, exist_ok=True)
    h_path = os.path.join(OUT_DIR, "texts.h")
    c_path = os.path.join(OUT_DIR, "texts.c")
    fh = open(h_path, "w")
    fc = open(c_path, "w")
    fh.write("/* Otomatik uretildi — tools/png2c.py --alpha4. DMETME. */\n")
    fh.write("#pragma once\n\n")
    fc.write("/* Otomatik uretildi — tools/png2c.py --alpha4. DMETME. */\n")
    fc.write('#include "texts.h"\n\n')
    for n in names:
        emit_a4(Image.open(os.path.join(text_dir, n + ".png")),
                "text_" + n, fh, fc)
    fh.close()
    fc.close()
    print(f"png2c: {h_path}, {c_path}")
    return 0


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    h_path = os.path.join(OUT_DIR, "assets.h")
    c_path = os.path.join(OUT_DIR, "assets.c")

    fh = open(h_path, "w")
    fc = open(c_path, "w")
    fh.write("/* Otomatik uretildi — tools/png2c.py tarafindan. DMETME. */\n")
    fh.write("#pragma once\n\n")
    fc.write("/* Otomatik uretildi — tools/png2c.py tarafindan. DMETME. */\n")
    fc.write('#include "assets.h"\n\n')

    logo_path = os.path.join(ASSETS, "logo.png")
    if not os.path.exists(logo_path):
        print("logo.png yok — once 'make assets'", file=sys.stderr)
        return 1
    emit(Image.open(logo_path), "lumos_logo", fh, fc, LOGO_SIZE)

    for n in ICONS:
        p = os.path.join(ASSETS, "icons", f"{n}.png")
        if not os.path.exists(p):
            print(f"icons/{n}.png yok — once 'make assets'", file=sys.stderr)
            return 1
        emit(Image.open(p), f"icon_{n}", fh, fc, ICON_SIZE)

    fh.close()
    fc.close()
    print(f"png2c: {h_path}, {c_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main_alpha4() if "--alpha4" in sys.argv else main())
