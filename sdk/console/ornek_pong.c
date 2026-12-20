/* LUMOS konsol oyun SDK'sı — ornek: basit bir pong mantigi.
 * Derleme: gcc -I . -D LUMOS_HOST_MOCK ornek_pong.c -o ornek_pong
 */
#include "lumos_game.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    float ball_x, ball_y, vx, vy;
    float paddle;       /* oyuncu raketi y (merkez) */
} PongState;

void game_init(LumosGame *g)
{
    PongState *st = (PongState *)calloc(1, sizeof *st);
    st->ball_x = g->width / 2.0f;
    st->ball_y = g->height / 2.0f;
    st->vx = 220.0f;
    st->vy = 140.0f;
    st->paddle = g->height / 2.0f;
    g->state = st;
    g->score = 0;
}

void game_tick(LumosGame *g, LumosPad pad, float dt)
{
    PongState *st = (PongState *)g->state;
    if (pad.dpad_up)   st->paddle -= 320.0f * dt;
    if (pad.dpad_down) st->paddle += 320.0f * dt;
    if (st->paddle < 60) st->paddle = 60;
    if (st->paddle > g->height - 60) st->paddle = g->height - 60;

    st->ball_x += st->vx * dt;
    st->ball_y += st->vy * dt;
    if (st->ball_y < 8 || st->ball_y > g->height - 8)
        st->vy = -st->vy;

    /* oyuncu raketi (sol kenar) */
    if (st->vx < 0 && st->ball_x < 40 &&
        st->ball_y > st->paddle - 50 && st->ball_y < st->paddle + 50) {
        st->vx = -st->vx;
        g->score += 1;
    }
    /* karsi duvar: skor, top ortaya */
    if (st->ball_x > g->width - 8) {
        g->score += 1;
        st->ball_x = g->width / 2.0f;
        st->ball_y = g->height / 2.0f;
    }
    /* kendi kacinirsa: sifirla */
    if (st->ball_x < -20) {
        st->ball_x = g->width / 2.0f;
        st->ball_y = g->height / 2.0f;
        g->score = 0;
    }
}

void game_render(LumosGame *g, LumosCanvas *c)
{
    PongState *st = (PongState *)g->state;
    lumos_rect(c, 0, 0, g->width, g->height, 0xFF0B1226);
    lumos_rect(c, 30, (int)(st->paddle - 50), 14, 100, 0xFF4F8CFF);
    lumos_rect(c, (int)st->ball_x - 6, (int)st->ball_y - 6, 12, 12,
               0xFFFFFFFF);
}

void game_destroy(LumosGame *g)
{
    free(g->state);
    g->state = 0;
}

/* --------------------------------------------------- host mock testi */
#ifdef LUMOS_HOST_MOCK
int main(void)
{
    LumosGame g;
    g.name = "Pong";
    g.width = 1024;
    g.height = 768;
    game_init(&g);

    LumosPad pad = { 0, 0, 0, 0, 0, 0, 0 };
    for (int i = 0; i < 600; i++) {          /* 10 saniye */
        pad.dpad_up = (i % 120) < 60;
        pad.dpad_down = !pad.dpad_up;
        game_tick(&g, pad, 1.0f / 60.0f);
    }
    game_render(&g, NULL);
    game_destroy(&g);
    if (g.state != NULL) {
        fprintf(stderr, "TEST FAIL: state serbest degil\n");
        return 1;
    }
    printf("TEST PASS: game_init/tick/render/destroy (score=%.0f)\n",
           g.score);
    return 0;
}
#endif
