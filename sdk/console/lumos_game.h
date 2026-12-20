/* LUMOS konsol oyun SDK'sı — baslik. Tamamen oyuna özel:
 * oyun dongusu: game_init -> game_tick (mantik) -> game_render (cizim).
 */
#ifndef LUMOS_GAME_H
#define LUMOS_GAME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Konsol kumandasi (Android gamepad gibi basit) */
typedef struct {
    int dpad_up, dpad_down, dpad_left, dpad_right;   /* 0/1 */
    int a, b;        /* A: onayla/atla, B: geri */
    int start;       /* duraklat */
} LumosPad;

typedef struct LumosCanvas LumosCanvas;

void lumos_rect(LumosCanvas *c, int x, int y, int w, int h, uint32_t argb);
void lumos_text_center(LumosCanvas *c, const char *s, int cx, int y,
                       int scale, uint32_t argb);

typedef struct LumosGame {
    const char *name;
    int width, height;      /* 1024x768 konsol cikisi */
    float score;            /* oyun skoru (float: puanimiz) */
    void *state;            /* game_init malloc eder */
} LumosGame;

void game_init(LumosGame *g);
void game_tick(LumosGame *g, LumosPad pad, float dt);   /* saniye */
void game_render(LumosGame *g, LumosCanvas *c);
void game_destroy(LumosGame *g);                        /* free(state) */

#ifdef __cplusplus
}
#endif

#endif /* LUMOS_GAME_H */
