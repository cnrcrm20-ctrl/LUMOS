#pragma once
#include <stdint.h>

typedef struct {
    uint32_t *px;      /* LFB baslangici (XRGB8888) */
    uint32_t  w, h;    /* piksel */
    uint32_t  pitch;   /* satir basi bayt */
} fb_t;

void fb_init(fb_t *f, void *lfb, uint32_t w, uint32_t h, uint32_t pitch);

/* Temel cizimler — hepsi tam ekran koordinatinda, 0x00RRGGBB renk. */
void fb_vgradient(fb_t *f, uint32_t top, uint32_t bottom);
/* Poppins atlaslı yeni yüzeyler */
void fb_bg(fb_t *f);                    /* hazır gradyan+halo zemini */
void fb_round_outline(fb_t *f, int x, int y, int w, int h, int r, int t,
                      uint32_t color, uint32_t alpha);
void fb_glass(fb_t *f, int x, int y, int w, int h, int r, uint32_t alpha);
void fb_blend(fb_t *f, int x, int y, uint32_t color, int alpha); /* alpha 0..255 */
void fb_orb(fb_t *f, int cx, int cy, int radius, int glow);      /* parlak top (logo) */
void fb_round_rect(fb_t *f, int x, int y, int w, int h, int r, uint32_t color, int alpha);
void fb_progress(fb_t *f, int x, int y, int w, int h, int pct);  /* %0..100 doluluk */

/* font8x8 (+ Turkce glifler, UTF-8) ile antialias'li metin. */
int  fb_text_w(const char *s, int scale);
void fb_text_centered(fb_t *f, const char *s, int cx, int y, int scale, uint32_t color);
void fb_text_at(fb_t *f, const char *s, int x, int y, int scale, uint32_t color);

/* Gorseller: 0xAARRGGBB piksel dizisi (gomulu PNG varliklari). */
typedef struct {
    const uint32_t *px;
    int w, h;
} image_t;

/* 4-bit alfa gomulu metin (Poppins basliklari — tools/png2c.py --alpha4). */
typedef struct {
    const unsigned char *data;
    int w, h;
} image_a4_t;

void fb_blit(fb_t *f, const image_t *img, int x, int y);
void fb_blit_scaled(fb_t *f, const image_t *img, int x, int y, int w, int h);
void fb_image_centered(fb_t *f, const image_t *img, int cx, int cy);
void fb_image_a4(fb_t *f, const image_a4_t *img, int x, int y, uint32_t color);
void fb_image_a4_centered(fb_t *f, const image_a4_t *img, int cx, int y,
                          uint32_t color);

/* Dikdortgenler */
void fb_rect(fb_t *f, int x, int y, int w, int h, uint32_t color, int alpha);
void fb_rect_outline(fb_t *f, int x, int y, int w, int h, int t,
                     uint32_t color, int alpha);
