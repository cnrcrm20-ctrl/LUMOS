/* LUMOS SDK host mock — LUMOS_HOST_MOCK ile derleme/ic testi icin.
 * Gorsel cagrilar bos doner; yasam dongusu ve mantik test edilir. */
#include "lumos_sdk.h"
#include <stdio.h>
#include <string.h>

void lumos_rect(LumosCanvas *c, int x, int y, int w, int h, uint32_t argb)
{
    (void)c; (void)x; (void)y; (void)w; (void)h; (void)argb;
}

void lumos_text(LumosCanvas *c, const char *s, int x, int y, int scale,
                uint32_t argb)
{
    (void)c; (void)s; (void)x; (void)y; (void)scale; (void)argb;
}

void lumos_text_center(LumosCanvas *c, const char *s, int cx, int y,
                       int scale, uint32_t argb)
{
    (void)c; (void)s; (void)cx; (void)y; (void)scale; (void)argb;
}

uint32_t lumos_accent(const LumosApp *app)
{
    (void)app;
    return 0x004F8CFF;
}

void lumos_open(LumosApp *app, const char *path)
{
    (void)app;
    printf("[mock] lumos_open: %s\n", path);
}

void lumos_toast(LumosApp *app, const char *msg)
{
    (void)app;
    printf("[mock] toast: %s\n", msg);
}
