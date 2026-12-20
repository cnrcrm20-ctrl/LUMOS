/* LUMOS framebuffer cizim kutuphanesi — saf tam sayi matematigi (FP yok). */
#include "fb.h"
#include <stddef.h>
#include "fontatlas.h"

static inline uint32_t *px_at(fb_t *f, int x, int y)
{
    return (uint32_t *)((uint8_t *)f->px + (uint32_t)y * f->pitch) + x;
}

void fb_init(fb_t *f, void *lfb, uint32_t w, uint32_t h, uint32_t pitch)
{
    f->px = (uint32_t *)lfb;
    f->w = w;
    f->h = h;
    f->pitch = pitch;
}

void fb_blend(fb_t *f, int x, int y, uint32_t color, int alpha)
{
    if (x < 0 || y < 0 || (uint32_t)x >= f->w || (uint32_t)y >= f->h)
        return;
    if (alpha <= 0)
        return;
    if (alpha >= 255) {
        *px_at(f, x, y) = color;
        return;
    }
    uint32_t d = *px_at(f, x, y);
    uint32_t inv = 255 - alpha;
    uint32_t r = (((color >> 16) & 0xFF) * alpha + ((d >> 16) & 0xFF) * inv) / 255;
    uint32_t g = (((color >> 8) & 0xFF) * alpha + ((d >> 8) & 0xFF) * inv) / 255;
    uint32_t b = ((color & 0xFF) * alpha + (d & 0xFF) * inv) / 255;
    *px_at(f, x, y) = (r << 16) | (g << 8) | b;
}

void fb_vgradient(fb_t *f, uint32_t top, uint32_t bottom)
{
    uint32_t tr = (top >> 16) & 0xFF, tg = (top >> 8) & 0xFF, tb = top & 0xFF;
    uint32_t br = (bottom >> 16) & 0xFF, bg = (bottom >> 8) & 0xFF, bb = bottom & 0xFF;
    uint32_t denom = f->h > 1 ? f->h - 1 : 1;

    for (uint32_t y = 0; y < f->h; y++) {
        uint32_t t = (y * 255) / denom;
        uint32_t inv = 255 - t;
        uint32_t r = (br * t + tr * inv) / 255;
        uint32_t g = (bg * t + tg * inv) / 255;
        uint32_t b = (bb * t + tb * inv) / 255;
        uint32_t c = (r << 16) | (g << 8) | b;
        uint32_t *row = px_at(f, 0, y);
        for (uint32_t x = 0; x < f->w; x++)
            row[x] = c;
    }
}

/* Parlak logo topu: cekirdek beyaz -> kenar mavi, yumusak dis parilti.
   Tam sayi mesafe-kare + polinomal yayilim (sqrt/FP yok). */
void fb_orb(fb_t *f, int cx, int cy, int radius, int glow)
{
    const uint32_t core = 0x00FFFFFF;
    const uint32_t edge = 0x005B9CFF;
    const uint32_t gcol = 0x003F78FF;
    int64_t R2 = (int64_t)radius * radius;
    int G = radius + glow;
    int64_t G2 = (int64_t)G * G;
    int64_t edge_span = 4LL * radius - 4;

    int x0 = cx - G, x1 = cx + G, y0 = cy - G, y1 = cy + G;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (int)f->w) x1 = (int)f->w;
    if (y1 > (int)f->h) y1 = (int)f->h;

    for (int y = y0; y < y1; y++) {
        int64_t dy = y - cy;
        int64_t dy2 = dy * dy;
        for (int x = x0; x < x1; x++) {
            int64_t dx = x - cx;
            int64_t d2 = dx * dx + dy2;

            if (d2 >= R2) {
                if (d2 >= G2)
                    continue;
                int64_t u = ((G2 - d2) * 255) / G2;
                int64_t a = (u * u * 150) / (255 * 255);
                fb_blend(f, x, y, gcol, (int)a);
            } else {
                int64_t t = (d2 * 255) / R2;
                int64_t t2 = (t * t) / 255;
                uint32_t rr = (uint32_t)((((core >> 16) & 0xFF) * (255 - t2) +
                                          ((edge >> 16) & 0xFF) * t2) / 255);
                uint32_t rg = (uint32_t)((((core >> 8) & 0xFF) * (255 - t2) +
                                          ((edge >> 8) & 0xFF) * t2) / 255);
                uint32_t rb = (uint32_t)(((core & 0xFF) * (255 - t2) +
                                          (edge & 0xFF) * t2) / 255);
                int alpha = 255;
                if (edge_span > 0 && d2 > R2 - edge_span)
                    alpha = (int)(((R2 - d2) * 255) / edge_span);
                fb_blend(f, x, y, (rr << 16) | (rg << 8) | rb, alpha);
            }
        }
    }
}

/* (xx,yy) pikseli icin yuvarlak-dikdortgen maskesi: 0 = disarida, else alpha. */
static int round_mask(const fb_t *f, int x, int y, int w, int h, int r,
                      int xx, int yy, int alpha)
{
    (void)f;
    if (xx < x || yy < y || xx >= x + w || yy >= y + h)
        return 0;
    if (r <= 0)
        return alpha;
    int qx = 0, qy = 0;
    if (xx < x + r) qx = (x + r) - xx;
    else if (xx >= x + w - r) qx = xx - (x + w - r - 1);
    if (yy < y + r) qy = (y + r) - yy;
    else if (yy >= y + h - r) qy = yy - (y + h - r - 1);
    if (qx <= 0 || qy <= 0)
        return alpha;
    int64_t d2 = (int64_t)qx * qx + (int64_t)qy * qy;
    int64_t R2 = (int64_t)r * r;
    if (d2 > R2)
        return 0;
    int64_t inner = (int64_t)(r - 1) * (r - 1);
    if (d2 > inner)
        return (int)(((R2 - d2) * alpha) / (R2 - inner + 1));
    return alpha;
}

void fb_round_rect(fb_t *f, int x, int y, int w, int h, int r, uint32_t color, int alpha)
{
    if (w <= 0 || h <= 0 || r < 0 || alpha <= 0)
        return;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > (int)f->w ? (int)f->w : x + w;
    int y1 = y + h > (int)f->h ? (int)f->h : y + h;

    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++) {
            int a = round_mask(f, x, y, w, h, r, xx, yy, alpha);
            if (a > 0)
                fb_blend(f, xx, yy, color, a);
        }
}

/* İlerleme çubuğu: yarı saydam yuvarlak yol + degrade mavi dolgu. */
void fb_progress(fb_t *f, int x, int y, int w, int h, int pct)
{
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    int r = h / 2;

    fb_round_rect(f, x, y, w, h, r, 0x00FFFFFF, 36);

    int fw = (int)((int64_t)w * pct / 100);
    if (pct > 0 && fw < h)
        fw = h;
    if (fw <= 0)
        return;

    const uint32_t c0 = 0x004F8CFF, c1 = 0x007DB2FF;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + fw > (int)f->w ? (int)f->w : x + fw;
    int y1 = y + h > (int)f->h ? (int)f->h : y + h;

    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++) {
            uint32_t t = (uint32_t)((xx - x) * 255) / (uint32_t)(w > 1 ? w - 1 : 1);
            uint32_t rr = (((c0 >> 16) & 0xFF) * (255 - t) + ((c1 >> 16) & 0xFF) * t) / 255;
            uint32_t gg = (((c0 >> 8) & 0xFF) * (255 - t) + ((c1 >> 8) & 0xFF) * t) / 255;
            uint32_t bb = ((c0 & 0xFF) * (255 - t) + (c1 & 0xFF) * t) / 255;
            int a = round_mask(f, x, y, fw, h, r, xx, yy, 255);
            if (a > 0)
                fb_blend(f, xx, yy, (rr << 16) | (gg << 8) | bb, a);
        }
}

/* ------------------------- metin: Poppins glif atlası ------------------- */

static const lumos_font_t *font_of(int scale)
{
    switch (scale) {
    case 1: return &lumos_fonts[FONT_R16];
    case 2: return &lumos_fonts[FONT_B18];
    case 3: return &lumos_fonts[FONT_B24];
    default: return &lumos_fonts[FONT_B32];
    }
}

/* UTF-8 -> codepoint; s ilerletilir. */
static const char *next_cp(const char *s, uint32_t *cp)
{
    unsigned char b = (unsigned char)*s;
    if (b < 0x80) {
        *cp = b;
        return s + 1;
    }
    if ((b & 0xE0) == 0xC0 && ((unsigned char)s[1] & 0xC0) == 0x80) {
        *cp = (uint32_t)((b & 0x1F) << 6) | ((unsigned char)s[1] & 0x3F);
        return s + 2;
    }
    if ((b & 0xF0) == 0xE0 && ((unsigned char)s[1] & 0xC0) == 0x80 &&
        ((unsigned char)s[2] & 0xC0) == 0x80) {
        *cp = (uint32_t)((b & 0x0F) << 12) |
              (((unsigned char)s[1] & 0x3F) << 6) |
              ((unsigned char)s[2] & 0x3F);
        return s + 3;
    }
    *cp = '?';
    return s + 1;
}

static const lumos_glyph_t *find_glyph(const lumos_font_t *fo, uint32_t cp)
{
    int lo = 0, hi = (int)fo->n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (fo->cps[mid] == cp)
            return &fo->glyphs[mid];
        if (fo->cps[mid] < cp)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return NULL;
}

/* Metin genişliği (piksel); '\n' varsa en uzun satır. */
int fb_text_w(const char *s, int scale)
{
    const lumos_font_t *fo = font_of(scale);
    int best = 0, line = 0;
    while (*s) {
        if (*s == '\n') {
            if (line > best)
                best = line;
            line = 0;
            s++;
            continue;
        }
        if (((unsigned char)*s & 0xC0) == 0x80) {
            s++;
            continue;
        }
        uint32_t cp;
        s = next_cp(s, &cp);
        const lumos_glyph_t *g = find_glyph(fo, cp);
        line += g ? (int)g->adv : 0;
    }
    return line > best ? line : best;
}

/* A4 glif bölgesini renkle boyayarak çiz. */
static void glyph_blit(fb_t *f, const lumos_font_t *fo,
                       const lumos_glyph_t *g, int x0, int y0, uint32_t color)
{
    uint32_t cr = (color >> 16) & 0xFF;
    uint32_t cg = (color >> 8) & 0xFF;
    uint32_t cb = color & 0xFF;
    for (int j = 0; j < (int)fo->h; j++) {
        int yy = y0 + j;
        if (yy < 0 || (uint32_t)yy >= f->h)
            continue;
        const unsigned char *row = fo->a4 + (size_t)j * fo->stride;
        for (int i = 0; i < (int)g->w; i++) {
            int xx = x0 + i;
            if (xx < 0 || (uint32_t)xx >= f->w)
                continue;
            int sx = (int)g->x + i;
            unsigned char a = (unsigned char)
                (((row[sx >> 1] >> ((sx & 1) ? 0 : 4)) & 0xF) * 17);
            if (!a)
                continue;
            uint32_t *p = px_at(f, xx, yy);
            uint32_t br = (*p >> 16) & 0xFF;
            uint32_t bgc = (*p >> 8) & 0xFF;
            uint32_t bb = *p & 0xFF;
            br += ((int)(cr - br) * a) >> 8;
            bgc += ((int)(cg - bgc) * a) >> 8;
            bb += ((int)(cb - bb) * a) >> 8;
            *p = 0xFF000000 | (br << 16) | (bgc << 8) | bb;
        }
    }
}

void fb_text_at(fb_t *f, const char *s, int x, int y, int scale, uint32_t color)
{
    const lumos_font_t *fo = font_of(scale);
    int pen = x, top = y;
    while (*s) {
        if (*s == '\n') {
            pen = x;
            top += (int)fo->h;
            s++;
            continue;
        }
        if (((unsigned char)*s & 0xC0) == 0x80) {
            s++;
            continue;
        }
        uint32_t cp;
        s = next_cp(s, &cp);
        const lumos_glyph_t *g = find_glyph(fo, cp);
        if (!g)
            continue;
        if (g->w && top + (int)fo->h > 0 && top < (int)f->h)
            glyph_blit(f, fo, g, pen, top, color);
        pen += (int)g->adv;
    }
}

void fb_text_centered(fb_t *f, const char *s, int cx, int y, int scale,
                      uint32_t color)
{
    fb_text_at(f, s, cx - fb_text_w(s, scale) / 2, y, scale, color);
}

/* ---------------------------- gorseller ---------------------------- */

void fb_blit(fb_t *f, const image_t *img, int x, int y)
{
    for (int j = 0; j < img->h; j++) {
        int yy = y + j;
        if (yy < 0 || yy >= (int)f->h)
            continue;
        for (int i = 0; i < img->w; i++) {
            int xx = x + i;
            if (xx < 0 || xx >= (int)f->w)
                continue;
            uint32_t p = img->px[j * img->w + i];
            int a = (int)(p >> 24);
            if (a)
                fb_blend(f, xx, yy, p & 0xFFFFFF, a);
        }
    }
}

void fb_blit_scaled(fb_t *f, const image_t *img, int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0)
        return;
    for (int j = 0; j < h; j++) {
        int yy = y + j;
        if (yy < 0 || yy >= (int)f->h)
            continue;
        int sy = j * img->h / h;
        for (int i = 0; i < w; i++) {
            int xx = x + i;
            if (xx < 0 || xx >= (int)f->w)
                continue;
            int sx = i * img->w / w;
            uint32_t p = img->px[sy * img->w + sx];
            int a = (int)(p >> 24);
            if (a)
                fb_blend(f, xx, yy, p & 0xFFFFFF, a);
        }
    }
}

void fb_image_centered(fb_t *f, const image_t *img, int cx, int cy)
{
    fb_blit(f, img, cx - img->w / 2, cy - img->h / 2);
}

/* --------------------------- dikdortgenler --------------------------- */

void fb_rect(fb_t *f, int x, int y, int w, int h, uint32_t color, int alpha)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > (int)f->w ? (int)f->w : x + w;
    int y1 = y + h > (int)f->h ? (int)f->h : y + h;
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            fb_blend(f, xx, yy, color, alpha);
}

void fb_rect_outline(fb_t *f, int x, int y, int w, int h, int t,
                     uint32_t color, int alpha)
{
    if (t <= 0)
        return;
    fb_rect(f, x, y, w, t, color, alpha);
    fb_rect(f, x, y + h - t, w, t, color, alpha);
    fb_rect(f, x, y + t, t, h - 2 * t, color, alpha);
    fb_rect(f, x + w - t, y + t, t, h - 2 * t, color, alpha);
}

/* --------------------- 4-bit alfa metin/grafigi ---------------------- */
void fb_image_a4(fb_t *f, const image_a4_t *img, int x, int y, uint32_t color)
{
    int stride = (img->w + 1) >> 1;
    for (int py = 0; py < img->h; py++) {
        for (int px = 0; px < img->w; px++) {
            unsigned char byte = img->data[py * stride + (px >> 1)];
            int a = (px & 1) ? (byte & 0x0F) : (byte >> 4);
            if (!a)
                continue;
            fb_blend(f, x + px, y + py, color, a * 255 / 15);
        }
    }
}

void fb_image_a4_centered(fb_t *f, const image_a4_t *img, int cx, int y,
                          uint32_t color)
{
    fb_image_a4(f, img, cx - img->w / 2, y, color);
}

/* ----------------------- arka plan / cam yüzeyler ------------------------ */

#define BG_W 1024
#define BG_H 768
static uint32_t bg_cache[BG_W * BG_H];
static int bg_ready;

static void bg_blend(uint32_t *p, uint32_t color, uint32_t a)
{
    uint32_t sr = (color >> 16) & 0xFF;
    uint32_t sg = (color >> 8) & 0xFF;
    uint32_t sb = color & 0xFF;
    uint32_t dr = (*p >> 16) & 0xFF;
    uint32_t dg = (*p >> 8) & 0xFF;
    uint32_t db = *p & 0xFF;
    dr += ((int)(sr - dr) * (int)a) >> 8;
    dg += ((int)(sg - dg) * (int)a) >> 8;
    db += ((int)(sb - db) * (int)a) >> 8;
    *p = 0xFF000000 | (dr << 16) | (dg << 8) | db;
}

/* Yumuşak radyal hale: a = amp * (1 - t^2)^2 benzeri (Q8). */
static void bg_halo(int cx, int cy, int r, uint32_t color, int amp)
{
    int x0 = cx - r, x1 = cx + r, y0 = cy - r, y1 = cy + r;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > BG_W) x1 = BG_W;
    if (y1 > BG_H) y1 = BG_H;
    long r2 = (long)r * r;
    for (int y = y0; y < y1; y++) {
        long dy = y - cy;
        for (int x = x0; x < x1; x++) {
            long dx = x - cx;
            long d2 = dx * dx + dy * dy;
            if (d2 >= r2)
                continue;
            long u = (r2 - d2) * 256 / r2;        /* 0..256 */
            long a = (long)amp * u * u / (256 * 256);
            if (a > 0)
                bg_blend(&bg_cache[y * BG_W + x], color, (uint32_t)a);
        }
    }
}

static void bg_render(void)
{
    /* taban gradyan: #0D1326 (üst) -> #090D1A (alt) */
    for (int y = 0; y < BG_H; y++) {
        int t = y * 255 / (BG_H - 1);
        uint32_t r = (uint32_t)(0x0D + ((0x09 - 0x0D) * t >> 8));
        uint32_t g = (uint32_t)(0x13 + ((0x0D - 0x13) * t >> 8));
        uint32_t b = (uint32_t)(0x26 + ((0x1A - 0x26) * t >> 8));
        uint32_t col = 0xFF000000 | (r << 16) | (g << 8) | b;
        for (int x = 0; x < BG_W; x++)
            bg_cache[y * BG_W + x] = col;
    }
    bg_halo(210, 130, 430, 0x4F8CFF, 60);   /* mavi sol üst */
    bg_halo(880, 210, 380, 0x22D3EE, 42);   /* camgöbeği sağ üst */
    bg_halo(830, 670, 470, 0xA78BFA, 54);   /* mor sağ alt */
    bg_halo(120, 690, 350, 0x4F8CFF, 34);   /* sönük mavi sol alt */
    bg_ready = 1;
}

/* Önceden hesaplanmış gradyan+halo zeminini kopyala (hızlı). */
void fb_bg(fb_t *f)
{
    if (!bg_ready)
        bg_render();
    if (f->w > BG_W || f->h > BG_H) {
        fb_vgradient(f, 0x000D1326, 0x00090D1A);
        return;
    }
    for (uint32_t y = 0; y < f->h; y++) {
        uint32_t *d = (uint32_t *)((uint8_t *)f->px + y * f->pitch);
        const uint32_t *src = &bg_cache[y * BG_W];
        for (uint32_t x = 0; x < f->w; x++)
            d[x] = src[x];
    }
}

/* Yuvarlak köşeli çerçeve (1..t piksel kalınlık). */
void fb_round_outline(fb_t *f, int x, int y, int w, int h, int r, int t,
                      uint32_t color, uint32_t alpha)
{
    if (w <= 0 || h <= 0 || t <= 0)
        return;
    if (t * 2 > w) t = w / 2;
    if (t * 2 > h) t = h / 2;
    if (t <= 0)
        return;
    int ir = r - t;
    if (ir < 0)
        ir = 0;
    int irw = w - 2 * t, irh = h - 2 * t;
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            uint32_t aout = (uint32_t)round_mask(f, x, y, w, h, r, xx, yy, 255);
            uint32_t ain = (irw > 0 && irh > 0)
                ? (uint32_t)round_mask(f, x + t, y + t, irw, irh, ir,
                                       xx, yy, 255) : 0;
            if (aout <= ain)
                continue;
            fb_blend(f, xx, yy, color,
                     (alpha * (aout - ain)) >> 8);
        }
    }
}

/* Yarı saydam cam yüzey: gövde + üst ışık + alt gölge + parlak kenarlık. */
void fb_glass(fb_t *f, int x, int y, int w, int h, int r, uint32_t alpha)
{
    fb_round_rect(f, x, y, w, h, r, 0x0B1120, alpha);
    fb_round_rect(f, x + 1, y + 1, w - 2, (h - 2) / 2,
                  r > 1 ? r - 1 : 1, 0x2A3856, alpha / 3);
    if (h > 14)
        fb_round_rect(f, x + 3, y + h - 8, w - 6, 5, 3, 0x000000, alpha / 3);
    fb_round_outline(f, x, y, w, h, r, 1, 0x00FFFFFF, 96);
}
