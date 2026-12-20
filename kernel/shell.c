/* LUMOS shell — secili moda gore ana ekran (4 mod).
   Yeni tasarım: ferah selamlama + dengeli kart ızgarası + yarı saydam
   cam YÜZEN DOCK (masaüstü/dokunmatik); TV geniş kart satırı + odak
   halesi; konsol yatay kartlar + tuş ipucu rozetleri.
   Kayit defteri, app_launch ve E9 olaylari DEĞİŞMEDİ. */
#include "shell.h"
#include "kbd.h"
#include "fb.h"
#include "settings.h"
#include "apps.h"
#include "assets.h"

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

/* --------------------------- küçük yazı araçları ----------------------- */

static int slen(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

static void scpy(char *d, int cap, const char *s)
{
    int i = 0;
    for (; s[i] && i < cap - 1; i++)
        d[i] = s[i];
    d[i] = 0;
}

static void scat(char *d, int cap, const char *s)
{
    int i = slen(d);
    for (int j = 0; s[j] && i < cap - 1; j++)
        d[i++] = s[j];
    d[i] = 0;
}

static void scat_i(char *d, int cap, int v)
{
    char t[16];
    int n = 0, neg = 0;
    if (v < 0) { neg = 1; v = -v; }
    if (v == 0)
        t[n++] = '0';
    char u[16];
    int m = 0;
    while (v && m < 15) { u[m++] = (char)('0' + v % 10); v /= 10; }
    if (neg && n < 15)
        t[n++] = '-';
    while (m > 0 && n < 15)
        t[n++] = u[--m];
    t[n] = 0;
    scat(d, cap, t);
}

/* ---------------------------- saat / selamlama ------------------------- */

static void clock_text(char *buf, int cap)
{
    int h = rtc_hour(), m = rtc_minute();
    if (h < 0 || h > 23 || m < 0 || m > 59 || cap < 6) {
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

static const char *const aylar[12] = {
    "Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran",
    "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık"
};

static const char *greeting(void)
{
    int h = rtc_hour();
    if (h < 0 || h > 23)
        return "Merhaba";
    if (h < 12)
        return "Günaydın";
    if (h < 18)
        return "İyi günler";
    return "İyi akşamlar";
}

/* ------------------------------ ortak başlık --------------------------- */

static void header(fb_t *f, const char *mode, const char *hint)
{
    char clk[8], line[96];
    clock_text(clk, sizeof clk);
    int mo = rtc_month(), dy = rtc_day();

    fb_text_centered(f, greeting(), (int)f->w / 2, 42, 3, 0x00FFFFFF);

    line[0] = 0;
    scat(line, sizeof line, mode);
    scat(line, sizeof line, " · ");
    scat_i(line, sizeof line, dy);
    scat(line, sizeof line, " ");
    scat(line, sizeof line, (mo >= 1 && mo <= 12) ? aylar[mo - 1] : "?");
    scat(line, sizeof line, ", ");
    scat(line, sizeof line, clk);
    fb_text_centered(f, line, (int)f->w / 2, 86, 1, 0x0093A1BD);

    if (hint && hint[0])
        fb_text_centered(f, hint, (int)f->w / 2, 116, 1, 0x005D6B84);
}

/* --------------------------------- DOCK -------------------------------- */
/* İkonlar · dikey ayraç · saat + güç — yarı saydam cam yüzen dock. */

#define DOCK_N 5                 /*4 hızlı uygulama + güç */

static const app_id_t dock_apps[4] = {
    APP_SETTINGS, APP_FILES, APP_BROWSER, APP_GAMES
};

static void dock_draw(fb_t *f, int sel)
{
    int h = 64;
    int y = (int)f->h - 26 - h;
    int icon = 40, pad = 18, gap = 12;

    int w = pad + 34 + 16 + 1 + 18 +
            4 * icon + 3 * gap + 18 + 1 + 16 + 86 + icon + pad;
    int x = ((int)f->w - w) / 2;

    fb_glass(f, x, y, w, h, h / 2, 216);
    fb_blit_scaled(f, &img_logo, x + pad, y + (h - 34) / 2, 34, 34);
    fb_round_rect(f, x + pad + 46, y + 14, 1, h - 28, 0, 0x00FFFFFF, 64);

    int ix = x + pad + 62;
    for (int i = 0; i < 4; i++) {
        const app_def_t *d = app_def(dock_apps[i]);
        if (sel == i) {
            fb_round_rect(f, ix - 7, y + 5, icon + 14, h - 10, 17,
                          g_accent, 60);
            fb_round_outline(f, ix - 7, y + 5, icon + 14, h - 10, 17, 1,
                             g_accent, 225);
        }
        if (d && d->icon)
            fb_blit_scaled(f, d->icon, ix, y + (h - icon) / 2, icon, icon);
        ix += icon + gap;
    }

    int dx = ix + 4;
    fb_round_rect(f, dx, y + 14, 1, h - 28, 0, 0x00FFFFFF, 64);
    char clk[8];
    clock_text(clk, sizeof clk);
    fb_text_at(f, clk, dx + 16, y + (h - 18) / 2, 2, 0x00D7DEEC);

    int px = x + w - pad - icon;
    if (sel == DOCK_N - 1) {
        fb_round_rect(f, px - 7, y + 5, icon + 14, h - 10, 17, g_accent, 60);
        fb_round_outline(f, px - 7, y + 5, icon + 14, h - 10, 17, 1,
                         g_accent, 225);
    }
    fb_blit_scaled(f, &img_power, px, y + (h - icon) / 2, icon, icon);
}

/* --------------------------- masaüstü / dokunmatik --------------------- */

static void draw_tile(fb_t *f, int x, int y, int w, int h, int sel,
                      const app_def_t *d, int big)
{
    if (sel) {
        fb_round_rect(f, x - 4, y - 4, w + 8, h + 8, 27, g_accent, 64);
        fb_glass(f, x, y, w, h, 23, 236);
        fb_round_outline(f, x, y, w, h, 23, 2, g_accent, 255);
    } else {
        fb_glass(f, x, y, w, h, 23, 168);
    }
    int isz = big ? 76 : 62;
    int iy = y + (big ? 24 : 20);
    if (d->icon)
        fb_blit_scaled(f, d->icon, x + (w - isz) / 2, iy, isz, isz);
    int ly = y + (big ? 124 : 100);
    fb_text_centered(f, d->label, x + w / 2, ly, 2,
                     sel ? 0x00FFFFFF : 0x00D7DEEC);
    if (sel)
        fb_round_rect(f, x + w / 2 - 14, y + h - 15, 28, 5, 3, g_accent, 255);
}

static void render_tiles(fb_t *f, const app_id_t *list, int n, int sel,
                         int dock_sel, int big, const char *mode,
                         const char *hint)
{
    fb_bg(f);
    header(f, mode, hint);

    int cw = big ? 214 : 176, ch = big ? 192 : 158;
    int gapx = big ? 32 : 26, gapy = big ? 28 : 26;
    int total = 4 * cw + 3 * gapx;
    int x0 = ((int)f->w - total) / 2;
    int y0 = big ? 166 : 176;

    for (int i = 0; i < n; i++) {
        int x = x0 + (i % 4) * (cw + gapx);
        int y = y0 + (i / 4) * (ch + gapy);
        draw_tile(f, x, y, cw, ch, i == sel && dock_sel < 0,
                  app_def(list[i]), big);
    }
    if (dock_sel >= 0)
        dock_draw(f, dock_sel);
    else
        dock_draw(f, -1);        /* dock her zaman görünür, odak ayrı */
}

/* --------------------------------- TV ---------------------------------- */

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

/* uzun alt başlık satırlara bölünür (taşma yok) */
static void sub_lines(const char *s, int maxw, char *l1, char *l2, int cap)
{
    l1[0] = 0;
    l2[0] = 0;
    if (!s || !s[0])
        return;
    if (fb_text_w(s, 1) <= maxw) {
        scpy(l1, cap, s);
        return;
    }
    int n = slen(s);
    int split = -1;
    for (int i = n / 2; i >= 0; i--) {
        if (s[i] != ' ')
            continue;
        char t1[64], t2[64];
        int j;
        for (j = 0; j < i && j < 63; j++) t1[j] = s[j];
        t1[j] = 0;
        scpy(t2, sizeof t2, s + i + 1);
        if (fb_text_w(t1, 1) <= maxw && fb_text_w(t2, 1) <= maxw) {
            scpy(l1, cap, t1);
            scpy(l2, cap, t2);
            split = i;
            break;
        }
    }
    if (split < 0)
        scpy(l1, cap, s);
}

static void render_tv(fb_t *f, int sel)
{
    fb_bg(f);
    header(f, "TV Modu", "Kumanda: ok tuşları · Enter: aç");

    int n = (int)(sizeof list_tv / sizeof list_tv[0]);
    int cw = 226, ch = 246, gap = 30;
    int total = n * cw + (n - 1) * gap;
    int x0 = ((int)f->w - total) / 2;
    int y = 214;

    for (int i = 0; i < n; i++) {
        const app_def_t *d = app_def(list_tv[i]);
        int foc = (i == sel);
        int x = x0 + i * (cw + gap);
        int cxm = x + cw / 2;
        if (foc) {
            fb_round_rect(f, x - 9, y - 9, cw + 18, ch + 18, 32,
                          g_accent, 76);
            fb_glass(f, x - 9, y - 9, cw + 18, ch + 18, 32, 242);
            fb_round_outline(f, x - 9, y - 9, cw + 18, ch + 18, 32, 2,
                             g_accent, 255);
        } else {
            fb_glass(f, x, y, cw, ch, 25, 150);
        }
        int dx = foc ? -9 : 0;
        int isz = 86;
        if (d->icon)
            fb_blit_scaled(f, d->icon, x + (cw - isz) / 2 + dx / 2,
                           y + (foc ? 34 : 38), isz, isz);
        else
            sparkle(f, cxm + dx / 2, y + (foc ? 76 : 80), 42, 0x007DB2FF);
        fb_text_centered(f, d->label, cxm + dx / 2, y + (foc ? 140 : 144),
                         foc ? 3 : 2, foc ? 0x00FFFFFF : 0x00D7DEEC);
        char l1[64], l2[64];
        sub_lines(d->sub, cw - 52, l1, l2, sizeof l1);
        int sy = y + (foc ? 182 : 186);
        if (l1[0])
            fb_text_centered(f, l1, cxm + dx / 2, sy, 1,
                             foc ? 0x009FC1FF : 0x008A93A6);
        if (l2[0])
            fb_text_centered(f, l2, cxm + dx / 2, sy + 24, 1,
                             foc ? 0x009FC1FF : 0x008A93A6);
        if (foc)
            fb_round_rect(f, cxm + dx / 2 - 16, y + ch - 27, 32, 6, 3,
                          g_accent, 255);
    }

    /* köşe: dekoratif güç rozeti (odaklanmaz) */
    fb_glass(f, (int)f->w - 88, (int)f->h - 76, 56, 44, 22, 140);
    fb_blit_scaled(f, &img_power, (int)f->w - 78, (int)f->h - 67, 26, 26);
}

/* -------------------------------- konsol -------------------------------- */

static void key_badge(fb_t *f, int x, int y, const char *key,
                      const char *text, int active)
{
    int h = 44;
    int kw = fb_text_w(key, 2) + 26;
    int tw = fb_text_w(text, 1);
    int w = 14 + kw + 12 + tw + 18;
    fb_glass(f, x, y, w, h, h / 2, active ? 226 : 150);
    if (active)
        fb_round_outline(f, x, y, w, h, h / 2, 1, g_accent, 230);
    fb_round_rect(f, x + 8, y + 6, kw, h - 12, 10,
                  active ? g_accent : 0x00273452, 240);
    fb_text_centered(f, key, x + 8 + kw / 2, y + (h - 18) / 2, 2,
                     0x00FFFFFF);
    fb_text_at(f, text, x + 8 + kw + 12, y + (h - 16) / 2, 1,
               active ? 0x00FFFFFF : 0x0093A1BD);
}

static void render_console(fb_t *f, int sel)
{
    fb_bg(f);
    header(f, "Konsol Modu", "Kumandaya hazır");

    int n = (int)(sizeof list_console / sizeof list_console[0]);
    int cw = 272, ch = 268, gap = 44;
    int total = n * cw + (n - 1) * gap;
    int x0 = ((int)f->w - total) / 2;
    int y = 190;

    for (int i = 0; i < n; i++) {
        const app_def_t *d = app_def(list_console[i]);
        int foc = (i == sel);
        int x = x0 + i * (cw + gap);
        if (foc) {
            fb_round_rect(f, x - 8, y - 8, cw + 16, ch + 16, 34,
                          g_accent, 76);
            fb_glass(f, x - 8, y - 8, cw + 16, ch + 16, 34, 242);
            fb_round_outline(f, x - 8, y - 8, cw + 16, ch + 16, 34, 2,
                             g_accent, 255);
        } else {
            fb_glass(f, x, y, cw, ch, 28, 150);
        }
        int isz = 108;
        if (d->icon)
            fb_blit_scaled(f, d->icon, x + (cw - isz) / 2, y + 44, isz, isz);
        fb_text_centered(f, d->label, x + cw / 2, y + 180, 3,
                         foc ? 0x00FFFFFF : 0x00D7DEEC);
        if (d->sub)
            fb_text_centered(f, d->sub, x + cw / 2, y + 222, 1,
                             foc ? 0x009FC1FF : 0x008A93A6);
        if (foc)
            fb_round_rect(f, x + cw / 2 - 18, y + ch - 28, 36, 6, 3,
                          g_accent, 255);
    }

    /* alt tuş ipucu rozetleri */
    int by = y + ch + 34;
    int kw1 = fb_text_w("A", 2) + 26, tw1 = fb_text_w("Enter: aç", 1);
    int kw2 = fb_text_w("B", 2) + 26, tw2 = fb_text_w("Esc: geri", 1);
    int bw1 = 14 + kw1 + 12 + tw1 + 18;
    int bw2 = 14 + kw2 + 12 + tw2 + 18;
    int bx = ((int)f->w - (bw1 + bw2 + 24)) / 2;
    key_badge(f, bx, by, "A", "Enter: aç", 1);
    key_badge(f, bx + bw1 + 24, by, "B", "Esc: geri", 0);
}

/* -------------------------------- çalıştır ------------------------------ */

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
    int dock_sel = -1;                    /* -1 = dock odak dışı */

    for (;;) {
        switch (mode) {
        case MODE_TOUCH:
            render_tiles(f, list_touch, 8, sel, dock_sel, 1,
                         "Dokunmatik Modu",
                         "Dokunun veya oklarla seçin, Enter ile açın");
            break;
        case MODE_TV:
            render_tv(f, sel);
            break;
        case MODE_CONSOLE:
            render_console(f, sel);
            break;
        default:
            render_tiles(f, list_desktop, 8, sel, dock_sel, 0,
                         "Masaüstü Modu", "Oklarla gez · Enter ile aç");
            break;
        }
        e9_puts(evt);

        int k;
        while (!(k = kbd_poll()))
            delay_loops(8000);

        int lined = (mode == MODE_TV || mode == MODE_CONSOLE);

        if (k == KEY_UP || k == KEY_DOWN) {
            if (!lined && dock_sel >= 0) {
                /* dock -> ızgara */
                if (k == KEY_UP) {
                    static const int back[4] = { 0, 1, 3, 5 };
                    sel = (dock_sel < 4) ? back[dock_sel] : 4;
                    dock_sel = -1;
                }
                /* DOWN dockta yok sayılır */
            } else if (!lined) {
                int nsel = sel + ((k == KEY_DOWN) ? cols : -cols);
                if (nsel >= 0 && nsel < n)
                    sel = nsel;
                else if (k == KEY_DOWN && sel >= n - cols)
                    dock_sel = 0;        /* son satırdan aşağı: dock */
            } else {
                int nsel = sel + ((k == KEY_DOWN) ? 1 : -1);
                if (nsel >= 0 && nsel < n)
                    sel = nsel;
            }
        } else if (k == KEY_LEFT || k == KEY_RIGHT) {
            int dir = (k == KEY_RIGHT) ? 1 : -1;
            if (!lined && dock_sel >= 0) {
                int ns = dock_sel + dir;
                if (ns >= 0 && ns < DOCK_N)
                    dock_sel = ns;
            } else if (lined) {
                int nsel = sel + dir;
                if (nsel >= 0 && nsel < n)
                    sel = nsel;
            } else {
                int row = sel / cols, col = sel % cols;
                int ncol = col + dir;
                if (ncol >= 0 && ncol < cols) {
                    int nsel = row * cols + ncol;
                    if (nsel < n)
                        sel = nsel;
                }
            }
        } else if (k == '\r' || k == ' ') {
            if (!lined && dock_sel >= 0) {
                if (dock_sel < 4)
                    app_launch(dock_apps[dock_sel]);
                else
                    app_launch(APP_POWER);
            } else {
                app_launch(list[sel]);   /* Esc ile donunce yeniden ciz */
            }
        } else if (k == 27 && !lined && dock_sel >= 0) {
            dock_sel = -1;               /* Esc: dock odakını bırak */
        }
        /* digre tuslar yok sayilir */
    }
}
