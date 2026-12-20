#!/usr/bin/env python3
"""LUMOS varlık üreticisi: logo + sistem/mod ikonları (özgün tasarım, Pillow).

Tasarım dili:
  - Koyu, cam (glass) yüzeyler; yumuşak dikey degrade
  - Işık/parlama temalı mavi aksan (#4F8CFF ailesi)
  - Yuvarlatılmış kare köşeler, ince kenarlık, üstte hafif parlama
  - Geometrik, minimal beyaz glifler

Çıktılar:
  assets/logo.png            (512x512, şeffaf — orb + LUMOS wordmark)
  assets/icons/<ad>.png      (256x256, şeffaf arka plan)
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
ICONS = os.path.join(ASSETS, "icons")
FONT_SB = os.path.join(ROOT, "third_party", "fonts", "Poppins-SemiBold.ttf")

# Buyuk basliklar: Poppins ile onceden render (4-bit alfa PNG)
TEXTS = [
    ("splash_status", "Sistem başlatılıyor", 22, False),
    ("oobe_title", "LUMOS'a Hoş Geldiniz", 40, True),
    ("oobe_sub", "Bu cihazı nasıl kullanacaksınız?", 22, False),
    ("oobe_hint", "Oklarla seçin, Enter ile onaylayın", 18, False),
    ("confirm_title", "Seçiminizi Onaylayın", 36, True),
    ("confirm_warn", "Bu seçim kurulumdan sonra değiştirilemez.", 20, False),
    ("noinput_main", "Bir klavye, fare veya kumanda bağlayın", 30, True),
    ("noinput_sub", "Bağlandığında bir tuşa basın", 18, False),
    ("touch_title", "Dokunmatik Mod", 36, True),
    ("tv_title", "LUMOS TV", 34, True),
    ("console_title", "OYUN MODU", 36, True),
]
FONT_RG = os.path.join(ROOT, "third_party", "fonts", "Poppins-Regular.ttf")

ACCENT = (79, 140, 255)         # #4F8CFF
ACCENT_LT = (125, 178, 255)     # #7DB2FF
GLASS_TOP = (35, 44, 64)        # #232C40
GLASS_BOT = (21, 26, 42)        # #151A2A
WHITE = (255, 255, 255)

SS = 4  # suprornornek katsayısı (çizim kalitesi)


# ---------------------------------------------------------------- yardımcılar
def rounded_gradient_tile(size, radius, top=GLASS_TOP, bot=GLASS_BOT):
    """Şeffaf zeminde, dikey degrade + kenarlık + üst parlama yapan karo."""
    s = size * SS
    grad = Image.new("RGB", (s, s))
    d = ImageDraw.Draw(grad)
    for y in range(s):
        t = y / max(1, s - 1)
        c = tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3))
        d.line([(0, y), (s, y)], fill=c)

    mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask).rounded_rectangle(
        [0, 0, s - 1, s - 1], radius=radius * SS, fill=255)

    tile = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    tile.paste(grad, (0, 0), mask)

    dd = ImageDraw.Draw(tile)
    # kenarlık: yumuşak beyaz %10
    r = radius * SS
    dd.rounded_rectangle([0, 0, s - 1, s - 1], radius=r,
                         outline=(255, 255, 255, 26), width=max(2, SS * 2))
    # üst iç parlama
    hl = Image.new("L", (s, s), 0)
    ImageDraw.Draw(hl).rounded_rectangle(
        [SS * 4, SS * 4, s - SS * 4, s // 2], radius=r, fill=44)
    hl = hl.filter(ImageFilter.GaussianBlur(SS * 6))
    glow = Image.new("RGBA", (s, s), (255, 255, 255, 0))
    glow.putalpha(hl)
    tile = Image.alpha_composite(tile, glow)
    return tile


def downscale(img, size):
    return img.resize((size, size), Image.LANCZOS)


def make_texts():
    """Poppins ile basliklari beyaz metin / saydam zeminli PNG olarak uret."""
    from PIL import ImageDraw, ImageFont
    out = os.path.join(ASSETS, "text")
    os.makedirs(out, exist_ok=True)
    SS = 4
    for name, text, size, bold in TEXTS:
        path = FONT_SB if bold else FONT_RG
        fnt = ImageFont.truetype(path, size * SS)
        probe = ImageDraw.Draw(Image.new("RGBA", (8, 8)))
        bbox = probe.textbbox((0, 0), text, font=fnt)
        pad = size * SS
        big = Image.new("RGBA", (bbox[2] - bbox[0] + 2 * pad,
                                 bbox[3] - bbox[1] + 2 * pad), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        d.text((pad - bbox[0], pad - bbox[1]), text, font=fnt,
               fill=(255, 255, 255, 255))
        small = big.resize((big.width // SS, big.height // SS), Image.LANCZOS)
        bb = small.split()[3].getbbox()
        if bb:
            small = small.crop(bb)
        small.save(os.path.join(out, name + ".png"))
        print(f"  text/{name}: {small.size[0]}x{small.size[1]}")


def centered_font(size, bold=True):
    path = FONT_SB if bold else FONT_RG
    return ImageFont.truetype(path, size)


# ---------------------------------------------------------------- glifler
def glyph_settings(d, S, col):
    cx = cy = S / 2
    ro, ri = S * 0.30, S * 0.155
    tw = S * 0.105          # dis diş genisligi
    for i in range(8):
        a = i * math.pi / 4
        x1 = cx + math.cos(a) * (ro - S * 0.02)
        y1 = cy + math.sin(a) * (ro - S * 0.02)
        x2 = cx + math.cos(a) * (ro + S * 0.10)
        y2 = cy + math.sin(a) * (ro + S * 0.10)
        d.line([(x1, y1), (x2, y2)], fill=col, width=int(tw))
    d.ellipse([cx - ro, cy - ro, cx + ro, cy + ro], outline=col,
              width=int(S * 0.085))
    d.ellipse([cx - ri, cy - ri, cx + ri, cy + ri], fill=col)


def glyph_files(d, S, col):
    # klasör: arka kapak + on planda dosya
    x0, y0 = S * 0.18, S * 0.26
    x1, y1 = S * 0.82, S * 0.76
    tab_w = S * 0.26
    d.polygon([
        (x0, y0 + S * 0.04), (x0, y0), (x0 + tab_w, y0),
        (x0 + tab_w + S * 0.06, y0 + S * 0.07), (x1, y0 + S * 0.07),
        (x1, y0 + S * 0.20), (x0, y0 + S * 0.20),
    ], fill=col)
    d.rounded_rectangle([x0 + S * 0.05, y0 + S * 0.17, x1 - S * 0.02, y1],
                        radius=int(S * 0.06), fill=col)
    # iç ayraç çizgileri (karo rengiyle oyulmuş)
    return


def glyph_store(d, S, col, cut):
    # alışveriş çantası
    x0, y0, x1, y1 = S * 0.24, S * 0.34, S * 0.76, S * 0.80
    d.rounded_rectangle([x0, y0, x1, y1], radius=int(S * 0.07), fill=col)
    # sap
    cx = (x0 + x1) / 2
    r = S * 0.13
    d.arc([cx - r, y0 - r * 1.35, cx + r, y0 + r * 0.65],
          start=180, end=360, fill=col, width=int(S * 0.055))
    # gülümseme
    d.arc([x0 + S * 0.10, y0 + S * 0.10, x1 - S * 0.10, y0 + S * 0.34],
          start=20, end=160, fill=cut, width=int(S * 0.05))


def glyph_browser(d, S, col):
    cx = cy = S / 2
    r = S * 0.31
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=col, width=int(S * 0.055))
    d.ellipse([cx - r * 0.42, cy - r, cx + r * 0.42, cy + r],
              outline=col, width=int(S * 0.045))
    d.line([(cx - r, cy), (cx + r, cy)], fill=col, width=int(S * 0.045))
    d.line([(cx - r * 0.93, cy - r * 0.45), (cx + r * 0.93, cy - r * 0.45)],
           fill=col, width=int(S * 0.04))
    d.line([(cx - r * 0.93, cy + r * 0.45), (cx + r * 0.93, cy + r * 0.45)],
           fill=col, width=int(S * 0.04))


def glyph_media(d, S, col, accent):
    cx = cy = S / 2
    r = S * 0.32
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=accent)
    tri = [(cx - r * 0.32, cy - r * 0.48), (cx - r * 0.32, cy + r * 0.48),
           (cx + r * 0.55, cy)]
    d.polygon(tri, fill=WHITE)


def glyph_games(d, S, col):
    # oyun kolu
    y0, y1 = S * 0.34, S * 0.70
    d.rounded_rectangle([S * 0.14, y0, S * 0.86, y1], radius=int(S * 0.16),
                        fill=col)
    # saplar
    d.ellipse([S * 0.10, y0 + S * 0.06, S * 0.34, y1 + S * 0.24], fill=col)
    d.ellipse([S * 0.66, y0 + S * 0.06, S * 0.90, y1 + S * 0.24], fill=col)
    cut = GLASS_BOT
    # arti (dpad)
    cx, cy = S * 0.32, (y0 + y1) / 2
    t, L = S * 0.045, S * 0.11
    d.rounded_rectangle([cx - L, cy - t, cx + L, cy + t], radius=int(t),
                        fill=cut)
    d.rounded_rectangle([cx - t, cy - L, cx + t, cy + L], radius=int(t),
                        fill=cut)
    # butonlar
    d.ellipse([S * 0.60 - t, cy - S * 0.10 - t, S * 0.60 + t, cy - S * 0.10 + t],
              fill=cut)
    d.ellipse([S * 0.70 - t, cy + S * 0.02 - t, S * 0.70 + t, cy + S * 0.02 + t],
              fill=cut)


def glyph_bluetooth(d, S, col):
    cx = S / 2
    top, bot = S * 0.20, S * 0.80
    mid = (top + bot) / 2
    w = S * 0.16
    d.line([(cx, top), (cx, bot)], fill=col, width=int(S * 0.06))
    d.line([(cx, top), (cx + w, top + (mid - top) * 0.55)], fill=col,
           width=int(S * 0.06))
    d.line([(cx + w, top + (mid - top) * 0.55), (cx, mid)], fill=col,
           width=int(S * 0.06))
    d.line([(cx, mid), (cx + w, bot - (bot - mid) * 0.55)], fill=col,
           width=int(S * 0.06))
    d.line([(cx + w, bot - (bot - mid) * 0.55), (cx, bot)], fill=col,
           width=int(S * 0.06))


def glyph_power(d, S, col):
    cx = cy = S / 2
    r = S * 0.27
    d.arc([cx - r, cy - r, cx + r, cy + r], start=-55, end=235,
          fill=col, width=int(S * 0.075))
    d.line([(cx, cy - r * 1.12), (cx, cy + r * 0.10)], fill=col,
           width=int(S * 0.075))


def glyph_desktop(d, S, col):
    # monitör
    d.rounded_rectangle([S * 0.16, S * 0.22, S * 0.84, S * 0.66],
                        radius=int(S * 0.05), fill=col)
    d.rounded_rectangle([S * 0.44, S * 0.66, S * 0.56, S * 0.78],
                        radius=int(S * 0.02), fill=col)
    d.rounded_rectangle([S * 0.32, S * 0.78, S * 0.68, S * 0.85],
                        radius=int(S * 0.03), fill=col)
    # ekran ici (karo rengi)
    d.rounded_rectangle([S * 0.21, S * 0.27, S * 0.79, S * 0.61],
                        radius=int(S * 0.03), fill=GLASS_BOT)
    # ekranda mini pencere
    d.rounded_rectangle([S * 0.27, S * 0.33, S * 0.55, S * 0.47],
                        radius=int(S * 0.02), fill=ACCENT)
    d.rounded_rectangle([S * 0.58, S * 0.33, S * 0.73, S * 0.47],
                        radius=int(S * 0.02), fill=ACCENT_LT)


def glyph_touch(d, S, col):
    # tablet + dokunma dalgası
    d.rounded_rectangle([S * 0.26, S * 0.14, S * 0.74, S * 0.86],
                        radius=int(S * 0.06), fill=col)
    d.rounded_rectangle([S * 0.30, S * 0.19, S * 0.70, S * 0.77],
                        radius=int(S * 0.03), fill=GLASS_BOT)
    cx, cy = S * 0.50, S * 0.48
    for i, rr in enumerate((0.06, 0.115, 0.17)):
        a = 200 - i * 55
        d.ellipse([cx - S * rr, cy - S * rr, cx + S * rr, cy + S * rr],
                  outline=(*ACCENT_LT, a) if False else ACCENT_LT,
                  width=int(S * 0.035))
    d.ellipse([cx - S * 0.03, cy - S * 0.03, cx + S * 0.03, cy + S * 0.03],
              fill=WHITE)


def glyph_tv(d, S, col):
    # genis ekran + ayak
    d.rounded_rectangle([S * 0.10, S * 0.22, S * 0.90, S * 0.70],
                        radius=int(S * 0.05), fill=col)
    d.rounded_rectangle([S * 0.14, S * 0.26, S * 0.86, S * 0.66],
                        radius=int(S * 0.03), fill=GLASS_BOT)
    # ekranda play
    cx, cy = S * 0.50, S * 0.46
    d.polygon([(cx - S * 0.05, cy - S * 0.08), (cx - S * 0.05, cy + S * 0.08),
               (cx + S * 0.09, cy)], fill=ACCENT)
    # ayak
    d.polygon([(S * 0.38, S * 0.70), (S * 0.62, S * 0.70),
               (S * 0.70, S * 0.82), (S * 0.30, S * 0.82)], fill=col)


def glyph_console(d, S, col):
    # el konsolu: ortada ekran, yanlarda kontrol
    d.rounded_rectangle([S * 0.18, S * 0.20, S * 0.82, S * 0.80],
                        radius=int(S * 0.14), fill=col)
    d.rounded_rectangle([S * 0.34, S * 0.27, S * 0.66, S * 0.73],
                        radius=int(S * 0.03), fill=GLASS_BOT)
    cut = GLASS_BOT
    # sol: yon ttusu
    cx, cy = S * 0.26, S * 0.50
    t, L = S * 0.028, S * 0.075
    d.rounded_rectangle([cx - L, cy - t, cx + L, cy + t], radius=int(t), fill=cut)
    d.rounded_rectangle([cx - t, cy - L, cx + t, cy + L], radius=int(t), fill=cut)
    # sag: 4 buton
    for dx, dy in ((-0.045, -0.045), (0.045, -0.045), (-0.045, 0.045),
                   (0.045, 0.045)):
        bx, by = S * (0.74 + dx), S * (0.50 + dy)
        r = S * 0.032
        d.ellipse([bx - r, by - r, bx + r, by + r], fill=cut)
    # ekranda mini isik
    d.rounded_rectangle([S * 0.42, S * 0.35, S * 0.58, S * 0.51],
                        radius=int(S * 0.02), fill=ACCENT)


# ---------------------------------------------------------------- ikon uretimi
def make_icon(name, drawer, size=256):
    S = size * SS
    tile = rounded_gradient_tile(size, radius=int(size * 0.225))  # S x S
    layer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    drawer(d, S, WHITE, ACCENT, GLASS_BOT)
    out = Image.alpha_composite(tile, layer)
    return downscale(out, size)


def wrap(fn):
    def f(d, S, col, accent, cut):
        fn(d, S, col, accent, cut)
    return f


ICONS_SPEC = {
    "settings":  lambda d, S, c, a, k: glyph_settings(d, S, c),
    "files":     lambda d, S, c, a, k: glyph_files(d, S, c),
    "store":     lambda d, S, c, a, k: glyph_store(d, S, c, k),
    "browser":   lambda d, S, c, a, k: glyph_browser(d, S, c),
    "media":     lambda d, S, c, a, k: glyph_media(d, S, c, a),
    "games":     lambda d, S, c, a, k: glyph_games(d, S, c),
    "bluetooth": lambda d, S, c, a, k: glyph_bluetooth(d, S, c),
    "power":     lambda d, S, c, a, k: glyph_power(d, S, c),
    "desktop":   lambda d, S, c, a, k: glyph_desktop(d, S, c),
    "touch":     lambda d, S, c, a, k: glyph_touch(d, S, c),
    "tv":        lambda d, S, c, a, k: glyph_tv(d, S, c),
    "console":   lambda d, S, c, a, k: glyph_console(d, S, c),
}


def make_logo(size=512):
    """Parlayan orb + LUMOS wordmark (seffaf zemin)."""
    S = size * SS
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))

    cx, cy = S * 0.5, S * 0.36
    R = S * 0.155

    # genis yumusak parilti
    glow = Image.new("L", (S, S), 0)
    gd = ImageDraw.Draw(glow)
    gd.ellipse([cx - R * 2.5, cy - R * 2.5, cx + R * 2.5, cy + R * 2.5], fill=76)
    glow = glow.filter(ImageFilter.GaussianBlur(R * 0.9))
    gcol = Image.new("RGBA", (S, S), (*ACCENT, 0))
    gcol.putalpha(glow)
    img = Image.alpha_composite(img, gcol)

    # sik parlama
    tight = Image.new("L", (S, S), 0)
    ImageDraw.Draw(tight).ellipse(
        [cx - R * 1.5, cy - R * 1.5, cx + R * 1.5, cy + R * 1.5], fill=130)
    tight = tight.filter(ImageFilter.GaussianBlur(R * 0.35))
    tcol = Image.new("RGBA", (S, S), (160, 200, 255, 0))
    tcol.putalpha(tight)
    img = Image.alpha_composite(img, tcol)

    # govde: dikey degrade icinde beyaz-merkezli
    body = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    bd = ImageDraw.Draw(body)
    steps = 60
    for i in range(steps, 0, -1):
        t = i / steps
        rr = R * t
        # beyaz -> mavi
        r = int(255 + (ACCENT[0] - 255) * (t ** 1.6))
        g = int(255 + (ACCENT[1] - 255) * (t ** 1.6))
        b = int(255 + (ACCENT[2] - 255) * (t ** 1.6))
        alpha = 255 if i < steps else 255
        bd.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], fill=(r, g, b, alpha))
    mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(mask).ellipse([cx - R, cy - R, cx + R, cy + R], fill=255)
    body = Image.composite(body, Image.new("RGBA", (S, S), (0, 0, 0, 0)), mask)
    img = Image.alpha_composite(img, body)

    # ust vurgu
    hl = Image.new("L", (S, S), 0)
    ImageDraw.Draw(hl).ellipse(
        [cx - R * 0.72, cy - R * 0.86, cx + R * 0.2, cy - R * 0.18], fill=150)
    hl = hl.filter(ImageFilter.GaussianBlur(R * 0.22))
    hcol = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    hcol.putalpha(hl)
    img = Image.alpha_composite(img, hcol)

    # wordmark
    fs = int(S * 0.135)
    font = ImageFont.truetype(FONT_SB, fs)
    text = "LUMOS"
    td = ImageDraw.Draw(img)
    # harf araligi
    widths = [td.textlength(ch, font=font) for ch in text]
    gap = fs * 0.14
    total = sum(widths) + gap * (len(text) - 1)
    tx = (S - total) / 2
    ty = S * 0.64
    td = ImageDraw.Draw(img)
    for ch, w in zip(text, widths):
        td.text((tx, ty), ch, font=font, fill=WHITE)
        tx += w + gap

    # alt slogan
    fs2 = int(S * 0.045)
    font2 = ImageFont.truetype(FONT_RG, fs2)
    slogan = "Işık gibi hızlı"
    w2 = td.textlength(slogan, font=font2)
    td.text(((S - w2) / 2, S * 0.84), slogan, font=font2,
            fill=(147, 161, 189))

    # Kare parilti kenarini yok et: radyal yumusak maske (koordinatlar
    # tam sayi olmali — float ellipse Pillow12'de hata veriyor).
    rv = int(S * 0.42)
    cm = S // 2
    v = Image.new("L", (S, S), 0)
    ImageDraw.Draw(v).ellipse([cm - rv, cm - rv, cm + rv, cm + rv], fill=255)
    v = v.filter(ImageFilter.GaussianBlur(S * 0.035))
    a = img.split()[3]
    a = ImageChops.multiply(a, v)
    img.putalpha(a)

    return downscale(img, size)


def main():
    os.makedirs(ICONS, exist_ok=True)

    logo = make_logo(512)
    logo.save(os.path.join(ASSETS, "logo.png"))
    print(f"assets/logo.png ({logo.size[0]}x{logo.size[1]})")

    for name, fn in ICONS_SPEC.items():
        img = make_icon(name, fn)
        path = os.path.join(ICONS, f"{name}.png")
        img.save(path)
        print(f"assets/icons/{name}.png ({img.size[0]}x{img.size[1]})")

    make_texts()
    print("assets: tamam")


if __name__ == "__main__":
    main()
