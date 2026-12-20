/* LUMOS Android-benzeri SDK — ornek uygulama.
 * Bir sayac uygulamasi: Enter ile artirir, Esc ile kapanir.
 * Derleme: gcc -I . -D LUMOS_HOST_MOCK ornek.c -o ornek
 */
#include "lumos_sdk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int count;
    char last_open[128];
} CounterState;

void onCreate(LumosApp *app)
{
    CounterState *st = (CounterState *)calloc(1, sizeof *st);
    app->state = st;
    lumos_toast(app, "Sayaç açıldı");
}

void onInput(LumosApp *app, LumosInput in)
{
    CounterState *st = (CounterState *)app->state;
    if (!in.down)
        return;
    if (in.key == LUMOS_KEY_ENTER || in.key == LUMOS_KEY_SPACE)
        st->count++;
    if (in.key == LUMOS_KEY_BACK)
        lumos_open(app, "lumos://kapat");   /* Android'de finish() gibi */
    if (in.key == 'r' || in.key == 'R') {
        st->count = 0;
        lumos_open(app, "gorsel/logo.png"); /* Intent: dosya ac */
    }
}

void onDraw(LumosApp *app, LumosCanvas *c)
{
    CounterState *st = (CounterState *)app->state;
    char buf[64];
    lumos_rect(c, 0, 0, app->width, app->height, 0xFF101828);
    lumos_text(c, "Sayaç — LUMOS SDK örneği", 40, 40, 3, 0xFFFFFFFF);
    snprintf(buf, sizeof buf, "Sayım: %d", st->count);
    lumos_text_center(c, buf, app->width / 2, app->height / 2, 6,
                      lumos_accent(app));
    lumos_text(c, "Enter: artır   R: sıfırla + dosya aç   Esc: geri",
               40, app->height - 60, 2, 0xFF8A93A6);
    if (st->last_open[0])
        lumos_text(c, st->last_open, 40, app->height - 100, 1, 0xFF9FC1FF);
}

void onDestroy(LumosApp *app)
{
    free(app->state);
    app->state = 0;
}

/* --------------------------------------------------- host mock testi */
#ifdef LUMOS_HOST_MOCK
/* Basit yasam dongusu testi — CI bunu calistirir. */
static LumosApp app;
static LumosCanvas *canvas_stub;

int main(void)
{
    app.name = "Sayaç";
    app.width = 1024;
    app.height = 768;
    onCreate(&app);
    onInput(&app, (LumosInput){ LUMOS_KEY_ENTER, 1, -1, -1 });
    onInput(&app, (LumosInput){ LUMOS_KEY_ENTER, 1, -1, -1 });
    CounterState *st = (CounterState *)app.state;
    if (!st || st->count != 2) {
        fprintf(stderr, "TEST FAIL: sayac=2 olmali\n");
        return 1;
    }
    onDraw(&app, canvas_stub);     /* NULL canvas: mock bos doner */
    onDestroy(&app);
    if (app.state != NULL) {
        fprintf(stderr, "TEST FAIL: state serbest birakilmadi\n");
        return 1;
    }
    printf("TEST PASS: onCreate/onInput/onDraw/onDestroy dongusu\n");
    return 0;
}
#endif
