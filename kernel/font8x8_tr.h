#pragma once
#include <stdint.h>

/* LUMOS Turkce glif uzantisi — font8x8_basic'de olmayan harfler.
   UTF-8 kod noktasi -> 8 satir (bit0 = sol piksel), ayni bit sirasi. */
typedef struct {
    uint16_t cp;         /* Unicode kod noktasi */
    uint8_t  rows[8];
} lumos_tr_glyph_t;

extern const lumos_tr_glyph_t lumos_tr_glyphs[];
extern const int lumos_tr_glyph_count;
