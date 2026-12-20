/* LUMOS konsol SDK host mock — derleme/ic testi icin. */
#include "lumos_game.h"

void lumos_rect(LumosCanvas *c, int x, int y, int w, int h, uint32_t argb)
{
    (void)c; (void)x; (void)y; (void)w; (void)h; (void)argb;
}

void lumos_text_center(LumosCanvas *c, const char *s, int cx, int y,
                       int scale, uint32_t argb)
{
    (void)c; (void)s; (void)cx; (void)y; (void)scale; (void)argb;
}
