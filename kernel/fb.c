/* LUMOS framebuffer cizim kutuphanesi — saf tam sayi matematigi (FP yok). */
#include "fb.h"
#include <stddef.h>
#include "font8x8_basic.h"
#include "font8x8_tr.h"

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

static int str_len(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

/* Bir UTF-8 karakter cozumler; glif satirlarini dondurur (yoksa NULL).
   s ilerletilir. */
static const uint8_t *glyph_decode(const char **s)
{
    unsigned char b = (unsigned char)**s;
    if (b == 0)
        return NULL;
    if (b < 0x80) {
        *s += 1;
        return (const uint8_t *)font8x8_basic[b];
    }
    uint16_t cp;
    if ((b & 0xE0) == 0xC0 && ((*s)[1] & 0xC0) == 0x80) {
        cp = (uint16_t)((b & 0x1F) << 6) | ((*s)[1] & 0x3F);
        *s += 2;
    } else {
        *s += 1;
        return NULL;
    }
    for (int i = 0; i < lumos_tr_glyph_count; i++)
        if (lumos_tr_glyphs[i].cp == cp)
            return lumos_tr_glyphs[i].rows;
    return NULL;                       /* bilinmeyen karakter: atla */
}

/* 4x4 supersample ile antialias'li metin (bit0 = sol piksel). */
static void draw_text(fb_t *f, const char *s, int x0, int y, int scale,
                      uint32_t color)
{
    if (scale < 1)
        return;
    int char_w = 8 * scale;
    int spacing = scale;
    int gx = x0;
    const int ss = 4;

    while (*s) {
        const char *before = s;
        const uint8_t *glyph = glyph_decode(&s);
        if (glyph == 0) {
            if (s == before)
                s++;
            continue;
        }
        for (int py = 0; py < char_w; py++) {
            for (int px = 0; px < char_w; px++) {
                int hits = 0;
                for (int sy = 0; sy < ss; sy++) {
                    int src_y = (py * ss + sy) / (scale * ss);
                    uint8_t bits = glyph[src_y];
                    for (int sx = 0; sx < ss; sx++) {
                        int src_x = (px * ss + sx) / (scale * ss);
                        if ((bits >> (src_x & 7)) & 1)
                            hits++;
                    }
                }
                if (!hits)
                    continue;
                fb_blend(f, gx + px, y + py, color, hits * 255 / (ss * ss));
            }
        }
        gx += char_w + spacing;
    }
}

void fb_text_at(fb_t *f, const char *s, int x, int y, int scale, uint32_t color)
{
    draw_text(f, s, x, y, scale, color);
}

/* UTF-8 glyph sayisi (bayit degil) — Turkce harfler 2 bayt. */
static int str_glyphs(const char *s)
{
    int n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80)
            n++;
    return n;
}

void fb_text_centered(fb_t *f, const char *s, int cx, int y, int scale,
                      uint32_t color)
{
    int len = str_glyphs(s);
    if (len == 0)
        return;
    int char_w = 8 * scale;
    int spacing = scale;
    int total = len * char_w + (len - 1) * spacing;
    draw_text(f, s, cx - total / 2, y, scale, color);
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
