/* LUMOS shell — secili moda gore ana ekran (4 mod).
   Uygulamalar kernel/apps.c kayit defterinden gelir: ayni kartlar
   PC/dokunmatik/TV/konsol modlarinda taninir (global kart sistemi).
   Ok tuslari + Enter ile gezinme; Enter bir uygulamayi baslatir. */
#include "shell.h"
#include "kbd.h"
#include "fb.h"
#include "settings.h"
#include "apps.h"
#include "assets.h"
#include "texts.h"

extern void e9_puts(const char *s);
extern void delay_loops(int n);
extern fb_t g_fb;
extern int kbd_poll(void);

static const image_t img_logo  = { lumos_logo, LUMOS_LOGO_W, LUMOS_LOGO_H };
static const image_t img_power = { icon_power, ICON_POWER_W, ICON_POWER_H };

/* Mod bazli gorunur kart listeleri (defterden gelir) */
static const app_id_t list_desktop[] = {
    APP_SETTINGS, APP_FILES, APP_STORE, APP_BROWSER,
    APP_MEDIA, APP_GAMES, APP_BLUETOOTH, APP_POWER,
};
static const app_id_t list_touch[] = {
    APP_SETTINGS, APP_FILES, APP_STORE, APP_BROWSER,
    APP_MEDIA, APP_GAMES, APP_BLUETOOTH, APP_POWER,
};
static const app_id_t list_tv[] = {
    APP_MEDIA, APP_STORE, APP_BROWSER, APP_AI,
};
static const app_id_t list_console[] = {
    APP_GAMES, APP_STORE, APP_POWER,
};

static void bg_dark(fb_t *f)
{
    fb_vgradient(f, 0x000B1226, 0x00141E38);
}

static void bg_tv(fb_t *f)
{
    fb_vgradient(f, 0x00070B18, 0x00101A33);
}

static const image_a4_t txt_touch = {
    text_touch_title, TEXT_TOUCH_TITLE_W, TEXT_TOUCH_TITLE_H };
static const image_a4_t txt_tv = {
    text_tv_title, TEXT_TV_TITLE_W, TEXT_TV_TITLE_H };
static const image_a4_t txt_console = {
    text_console_title, TEXT_CONSOLE_TITLE_W, TEXT_CONSOLE_TITLE_H };

static void clock_text(char *buf, int n)
{
    int h = -1, m = -1;
    extern int rtc_hour(void);
    extern int rtc_minute(void);
    h = rtc_hour();
    m = rtc_minute();
    if (h < 0 || m < 0 || n < 6) {
        buf[0] = '-'; buf[1] = '-'; buf[2] = ':'; buf[3] = '-';
        buf[4] = '-'; buf[5] = 0;
        return;
    }
    buf[0] = '0' + h / 10;
    buf[1] = '0' + h % 10;
    buf[2] = ':';
    buf[3] = '0' + m / 10;
    buf[4] = '0' + m % 10;
    buf[5] = 0;
}

/* ------------------------------------------------------------- masaustu */
static void render_desktop(fb_t *f, int sel)
{
    bg_dark(f);

    int x0 = 48, y0 = 44, dx = 152, dy = 172;
    for (int i = 0; i < 8; i++) {
        int cx = x0 + (i % 4) * dx;
        int cy = y0 + (i / 4) * dy;
        const app_def_t *d = app_def(list_desktop[i]);
        if (i == sel) {
            fb_round_rect(f, cx - 8, cy - 8, 96, 96 + 44, 14,
                          0x001A2338, 200);
            fb_rect_outline(f, cx - 8, cy - 8, 96, 96 + 44, 2,
                            g_accent, 235);
        }
        fb_blit(f, d->icon, cx, cy);
        fb_text_centered(f, d->label, cx + 40, cy + 92, 1, 0x00E6ECF8);
    }

    /* gorev cubugu */
    int th = 64, ty = (int)f->h - th;
    fb_rect(f, 0, ty, (int)f->w, th, 0x000E1424, 235);
    fb_rect(f, 0, ty, (int)f->w, 1, g_accent, 140);
    fb_blit_scaled(f, &img_logo, 14, ty + 12, 40, 40);
    fb_text_at(f, "LUMOS", 64, ty + 20, 2, 0x00FFFFFF);

    char clk[8];
    clock_text(clk, sizeof clk);
    fb_text_at(f, clk, (int)f->w - 160, ty + 20, 2, 0x00D7DEEC);
    fb_blit_scaled(f, &img_power, (int)f->w - 52, ty + 12, 40, 40);

    fb_text_at(f, "Masaustu Modu", 48, (int)f->h - th - 40, 2, 0x005D6B84);
    fb_text_at(f, "Oklar: gez  |  Enter: ac", (int)f->w - 340,
               (int)f->h - th - 40, 1, 0x005D6B84);
}

/* ------------------------------------------------------------ dokunmatik */
static void render_touch(fb_t *f, int sel)
{
    bg_dark(f);
    fb_image_a4(f, &txt_touch, 48, 36, 0x00FFFFFF);
    fb_text_at(f, "Dokunun veya oklarla secin, Enter ile acin", 50, 96, 2,
               0x0093A1BD);

    int cw = 210, ch = 210, gap = 24;
    int total = 4 * cw + 3 * gap;
    int x0 = (int)f->w / 2 - total / 2;
    int y0 = 170, dy = 250;
    for (int i = 0; i < 8; i++) {
        int x = x0 + (i % 4) * (cw + gap);
        int y = y0 + (i / 4) * dy;
        const app_def_t *d = app_def(list_touch[i]);
        int on = (i == sel);
        fb_round_rect(f, x, y, cw, ch, 18, on ? 0x001A2338 : 0x00151A2A,
                      235);
        fb_rect_outline(f, x, y, cw, ch, on ? 3 : 1,
                        on ? g_accent : 0x00FFFFFF, on ? 255 : 36);
        fb_blit_scaled(f, d->icon, x + (cw - 88) / 2, y + 30, 88, 88);
        fb_text_centered(f, d->label, x + cw / 2, y + 142, 2,
                         on ? 0x00FFFFFF : 0x00E6ECF8);
    }
    fb_text_centered(f, "Gezinme: ok tuslari, Enter", (int)f->w / 2,
                     (int)f->h - 56, 2, 0x005D6B84);
}

/* --------------------------------------------------------------- TV 10ft */
static void sparkle(fb_t *f, int cx, int cy, int r, uint32_t col)
{
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
            int d = ax + ay;
            int a = 0;
            if (d <= r)
                a = 255 * (r - d) / (r + 1) + 60;
            if (a > 255) a = 255;
            if (a > 0)
                fb_blend(f, cx + x, cy + y, col, a);
        }
}

static void render_tv(fb_t *f, int sel)
{
    bg_tv(f);
    fb_blit_scaled(f, &img_logo, 44, 36, 52, 52);
    fb_image_a4(f, &txt_tv, 110, 44, 0x00FFFFFF);
    fb_text_at(f, "Nereden baslamak istersiniz?", 50, 116, 2, 0x0093A1BD);

    int n = (int)(sizeof list_tv / sizeof list_tv[0]);
    int gap = 24;
    int cw = ((int)f->w - 80 - gap * (n - 1)) / n;
    int ch = 260;
    int x0 = 40, y = 210;

    for (int i = 0; i < n; i++) {
        const app_def_t *d = app_def(list_tv[i]);
        int x = x0 + i * (cw + gap);
        int on = (i == sel);
        if (on) {
            fb_round_rect(f, x - 5, y - 5, cw + 10, ch + 10, 22,
                          g_accent, 70);
            fb_round_rect(f, x, y, cw, ch, 18, 0x001A2338, 245);
            fb_rect_outline(f, x, y, cw, ch, 3, g_accent, 255);
        } else {
            fb_round_rect(f, x, y, cw, ch, 18, 0x00121728, 230);
            fb_rect_outline(f, x, y, cw, ch, 1, 0x00FFFFFF, 34);
        }
        if (d->icon)
            fb_blit_scaled(f, d->icon, x + (cw - 96) / 2, y + 40, 96, 96);
        else
            sparkle(f, x + cw / 2, y + 88, 46, 0x007DB2FF);
        fb_text_centered(f, d->label, x + cw / 2, y + 170, 2,
                         on ? 0x00FFFFFF : 0x00D7DEEC);
        fb_text_centered(f, d->sub, x + cw / 2, y + 210, 1,
                         on ? 0x009FC1FF : 0x008A93A6);
    }

    fb_text_at(f, "Kumanda: ok tuslari, Enter", 50, (int)f->h - 64, 2,
               0x005D6B84);
    fb_blit_scaled(f, &img_power, (int)f->w - 76, (int)f->h - 76, 44, 44);
}

/* ------------------------------------------------------------- konsol */
static void render_console(fb_t *f, int sel)
{
    bg_dark(f);
    int cx = (int)f->w / 2;
    fb_image_a4_centered(f, &txt_console, cx, 134, 0x00FFFFFF);
    fb_text_centered(f, "Kumandaya hazir", cx, 210, 2, 0x0093A1BD);

    int n = (int)(sizeof list_console / sizeof list_console[0]);
    int bw = 240, bh = 240, gap = 44;
    int total = n * bw + (n - 1) * gap;
    int x0 = cx - total / 2, y = 300;
    for (int i = 0; i < n; i++) {
        const app_def_t *d = app_def(list_console[i]);
        int x = x0 + i * (bw + gap);
        int on = (i == sel);
        fb_round_rect(f, x, y, bw, bh, 20, on ? 0x001A2338 : 0x00151A2A,
                      235);
        fb_rect_outline(f, x, y, bw, bh, on ? 3 : 1,
                        on ? g_accent : 0x00FFFFFF, on ? 250 : 40);
        fb_blit_scaled(f, d->icon, x + (bw - 104) / 2, y + 44, 104, 104);
        fb_text_centered(f, d->label, x + bw / 2, y + 178, 2,
                         on ? 0x00FFFFFF : 0x00E6ECF8);
        fb_text_centered(f, d->sub, x + bw / 2, y + 212, 1, 0x008A93A6);
    }
    fb_text_centered(f, "Baslamak icin Enter", cx, (int)f->h - 70, 2,
                     0x005D6B84);
}

/* ------------------------------------------------------------- calistir */
void shell_run(uint8_t mode)
{
    fb_t *f = &g_fb;
    const app_id_t *list;
    int n, cols;
    const char *evt;

    switch (mode) {
    case MODE_TOUCH:
        list = list_touch; n = 8; cols = 4;
        evt = "LUMOS_EVT:SHELL:TOUCH\n";
        break;
    case MODE_TV:
        list = list_tv; n = 4; cols = 4;
        evt = "LUMOS_EVT:SHELL:TV\n";
        break;
    case MODE_CONSOLE:
        list = list_console; n = 3; cols = 3;
        evt = "LUMOS_EVT:SHELL:CONSOLE\n";
        break;
    case MODE_DESKTOP:
    default:
        list = list_desktop; n = 8; cols = 4;
        mode = MODE_DESKTOP;
        evt = "LUMOS_EVT:SHELL:DESKTOP\n";
        break;
    }

    int sel = 0;

    for (;;) {
        switch (mode) {
        case MODE_TOUCH:   render_touch(f, sel);   break;
        case MODE_TV:      render_tv(f, sel);      break;
        case MODE_CONSOLE: render_console(f, sel); break;
        default:           render_desktop(f, sel); break;
        }
        e9_puts(evt);

        int k;
        while (!(k = kbd_poll()))
            delay_loops(8000);

        if (k == KEY_UP || k == KEY_DOWN) {
            int dir = (k == KEY_DOWN) ? 1 : -1;
            int nsel = sel + dir * (mode == MODE_TV || mode == MODE_CONSOLE
                                    ? 1 : cols);
            if (nsel >= 0 && nsel < n)
                sel = nsel;
        } else if (k == KEY_LEFT || k == KEY_RIGHT) {
            int dir = (k == KEY_RIGHT) ? 1 : -1;
            if (mode == MODE_TV || mode == MODE_CONSOLE) {
                int nsel = sel + dir;
                if (nsel >= 0 && nsel < n)
                    sel = nsel;
            } else {
                /* yatay gezinme: satir icinde sinirli */
                int row = sel / cols, col = sel % cols;
                int ncol = col + dir;
                if (ncol >= 0 && ncol < cols) {
                    int nsel = row * cols + ncol;
                    if (nsel < n)
                        sel = nsel;
                }
            }
        } else if (k == '\r' || k == ' ') {
            app_launch(list[sel]);          /* Esc ile donunce yeniden ciz */
        }
        /* diger tuslar yok sayilir */
    }
}
