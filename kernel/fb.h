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
void fb_blend(fb_t *f, int x, int y, uint32_t color, int alpha); /* alpha 0..255 */
void fb_orb(fb_t *f, int cx, int cy, int radius, int glow);      /* parlak top (logo) */
void fb_round_rect(fb_t *f, int x, int y, int w, int h, int r, uint32_t color, int alpha);
void fb_progress(fb_t *f, int x, int y, int w, int h, int pct);  /* %0..100 doluluk */

/* font8x8 ile antialias'li (4x4 supersample) metin; cx = yatay merkez. */
void fb_text_centered(fb_t *f, const char *s, int cx, int y, int scale, uint32_t color);
