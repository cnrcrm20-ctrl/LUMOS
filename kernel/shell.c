/* LUMOS shell — secili moda gore ilk ana ekran (4 mod).
   M4'te bu ekranlar pencere sistemine tasinacak; simdi mod-ozel
   kimlik + sistem ikonlari + durum bilgisi gosterir. */
#include "shell.h"
#include "fb.h"
#include "settings.h"
#include "assets.h"
#include "texts.h"

extern void e9_puts(const char *s);
extern void delay_loops(int n);
extern fb_t g_fb;

static const image_t img_logo     = { lumos_logo,   LUMOS_LOGO_W,   LUMOS_LOGO_H };
static const image_t img_settings = { icon_settings, ICON_SETTINGS_W, ICON_SETTINGS_H };
static const image_t img_files    = { icon_files,    ICON_FILES_W,    ICON_FILES_H };
static const image_t img_store    = { icon_store,    ICON_STORE_W,    ICON_STORE_H };
static const image_t img_browser  = { icon_browser,  ICON_BROWSER_W,  ICON_BROWSER_H };
static const image_t img_media    = { icon_media,    ICON_MEDIA_W,    ICON_MEDIA_H };
static const image_t img_games    = { icon_games,    ICON_GAMES_W,    ICON_GAMES_H };
static const image_t img_bt       = { icon_bluetooth,ICON_BLUETOOTH_W,ICON_BLUETOOTH_H };
static const image_t img_power    = { icon_power,    ICON_POWER_W,    ICON_POWER_H };

typedef struct {
    const image_t *icon;
    const char *label;
    const char *sub;
} app_t;

static const app_t sys_apps[8] = {
    { &img_settings, "Ayarlar",   "Sistem tercihleri" },
    { &img_files,    "Dosyalar",  "Depolama" },
    { &img_store,    "Mağaza",    "Uygulamalar" },
    { &img_browser,  "Tarayıcı",  "İnternet" },
    { &img_media,    "Medya",     "Video & müzik" },
    { &img_games,    "Oyunlar",   "Kütüphane" },
    { &img_bt,       "Bluetooth", "Bağlantılar" },
    { &img_power,    "Güç",       "Kapat / yeniden başlat" },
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
static void render_desktop(fb_t *f)
{
    bg_dark(f);

    /* ikon izgarasi */
    int x0 = 48, y0 = 44, dx = 152, dy = 172;
    for (int i = 0; i < 8; i++) {
        int cx = x0 + (i % 4) * dx;
        int cy = y0 + (i / 4) * dy;
        fb_blit(f, sys_apps[i].icon, cx, cy);
        fb_text_centered(f, sys_apps[i].label, cx + 40, cy + 92, 1,
                         0x00E6ECF8);
    }

    /* gorev cubugu */
    int th = 64, ty = (int)f->h - th;
    fb_rect(f, 0, ty, (int)f->w, th, 0x000E1424, 235);
    fb_rect(f, 0, ty, (int)f->w, 1, 0x004F8CFF, 110);
    fb_blit_scaled(f, &img_logo, 14, ty + 12, 40, 40);
    fb_text_at(f, "LUMOS", 64, ty + 20, 2, 0x00FFFFFF);

    char clk[8];
    clock_text(clk, sizeof clk);
    fb_text_at(f, clk, (int)f->w - 160, ty + 20, 2, 0x00D7DEEC);
    fb_blit_scaled(f, &img_power, (int)f->w - 52, ty + 12, 40, 40);

    fb_text_at(f, "Masaüstü Modu", 48, (int)f->h - th - 40, 2, 0x005D6B84);
}

/* ------------------------------------------------------------ dokunmatik */
static void render_touch(fb_t *f)
{
    bg_dark(f);
    fb_image_a4(f, &txt_touch, 48, 36, 0x00FFFFFF);
    fb_text_at(f, "Uygulamak için dokunun", 50, 96, 2, 0x0093A1BD);

    int cw = 210, ch = 210, gap = 24;
    int total = 4 * cw + 3 * gap;
    int x0 = (int)f->w / 2 - total / 2;
    int y0 = 170, dy = 250;
    for (int i = 0; i < 8; i++) {
        int x = x0 + (i % 4) * (cw + gap);
        int y = y0 + (i / 4) * dy;
        fb_round_rect(f, x, y, cw, ch, 18, 0x00151A2A, 230);
        fb_rect_outline(f, x, y, cw, ch, 1, 0x00FFFFFF, 36);
        fb_blit_scaled(f, sys_apps[i].icon, x + (cw - 88) / 2, y + 30, 88, 88);
        fb_text_centered(f, sys_apps[i].label, x + cw / 2, y + 142, 2,
                         0x00E6ECF8);
    }
    fb_text_centered(f, "Gezinme: ok tuşları, Enter", (int)f->w / 2,
                     (int)f->h - 56, 2, 0x005D6B84);
}

/* --------------------------------------------------------------- TV 10ft */
static void sparkle(fb_t *f, int cx, int cy, int r, uint32_t col)
{
    /* 4 uclu parildi: iki baklava */
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
            /* baklava maskesi: |x|/r + |y|/r <=1 (elmas) + ince kollar */
            int d = ax + ay;
            int a = 0;
            if (d <= r)
                a = 255 * (r - d) / (r + 1) + 60;
            if (a > 255) a = 255;
            if (a > 0)
                fb_blend(f, cx + x, cy + y, col, a);
        }
}

static void render_tv(fb_t *f)
{
    bg_tv(f);
    fb_blit_scaled(f, &img_logo, 44, 36, 52, 52);
    fb_image_a4(f, &txt_tv, 110, 44, 0x00FFFFFF);
    fb_text_at(f, "Nereden başlamak istersiniz?", 50, 116, 2, 0x0093A1BD);

    int cw = 220, ch = 260, gap = 24;
    int total = 4 * cw + 3 * gap;
    int x0 = (int)f->w / 2 - total / 2;
    int y = 210;

    const app_t row[4] = {
        { &img_media,  "Medya",      "Video & müzik" },
        { &img_store,  "Mağaza",     "Uygulamalar" },
        { &img_browser,"Tarayıcı",   "İnternet" },
        { 0,           "AI Asistan", "yakında - kapalı" },
    };

    for (int i = 0; i < 4; i++) {
        int x = x0 + i * (cw + gap);
        int sel = (i == 0);
        if (sel) {
            fb_round_rect(f, x - 5, y - 5, cw + 10, ch + 10, 22,
                          0x004F8CFF, 70);
            fb_round_rect(f, x, y, cw, ch, 18, 0x001A2338, 245);
            fb_rect_outline(f, x, y, cw, ch, 3, 0x004F8CFF, 255);
        } else {
            fb_round_rect(f, x, y, cw, ch, 18, 0x00121728, 230);
            fb_rect_outline(f, x, y, cw, ch, 1, 0x00FFFFFF, 34);
        }
        if (row[i].icon)
            fb_blit_scaled(f, row[i].icon, x + (cw - 96) / 2, y + 40, 96, 96);
        else
            sparkle(f, x + cw / 2, y + 88, 46, 0x007DB2FF);
        fb_text_centered(f, row[i].label, x + cw / 2, y + 170, 2,
                         sel ? 0x00FFFFFF : 0x00D7DEEC);
        fb_text_centered(f, row[i].sub, x + cw / 2, y + 210, 1,
                         sel ? 0x009FC1FF : 0x008A93A6);
    }

    fb_text_at(f, "Kumanda: ok tuşları, Enter", 50, (int)f->h - 64, 2,
               0x005D6B84);
    fb_blit_scaled(f, &img_power, (int)f->w - 76, (int)f->h - 76, 44, 44);
}

/* ------------------------------------------------------------- konsol */
static void render_console(fb_t *f)
{
    bg_dark(f);
    int cx = (int)f->w / 2;
    fb_image_a4_centered(f, &txt_console, cx, 134, 0x00FFFFFF);
    fb_text_centered(f, "Kumandaya hazır", cx, 210, 2, 0x0093A1BD);

    const app_t row[3] = {
        { &img_games, "Oyunlar",  "Kütüphane" },
        { &img_store, "Mağaza",   "İndir" },
        { &img_power, "Güç",      "Kapat" },
    };
    int bw = 240, bh = 240, gap = 44;
    int total = 3 * bw + 2 * gap;
    int x0 = cx - total / 2, y = 300;
    for (int i = 0; i < 3; i++) {
        int x = x0 + i * (bw + gap);
        fb_round_rect(f, x, y, bw, bh, 20, 0x00151A2A, 235);
        fb_rect_outline(f, x, y, bw, bh, 1, 0x00FFFFFF, 40);
        fb_blit_scaled(f, row[i].icon, x + (bw - 104) / 2, y + 44, 104, 104);
        fb_text_centered(f, row[i].label, x + bw / 2, y + 178, 2,
                         0x00E6ECF8);
        fb_text_centered(f, row[i].sub, x + bw / 2, y + 212, 1, 0x008A93A6);
    }
    fb_text_centered(f, "Başlamak için kumandaya basın", cx,
                     (int)f->h - 70, 2, 0x005D6B84);
}

/* ------------------------------------------------------------- calistir */
void shell_run(uint8_t mode)
{
    fb_t *f = &g_fb;
    const char *evt;

    switch (mode) {
    case MODE_TOUCH:
        render_touch(f);
        evt = "LUMOS_EVT:SHELL:TOUCH\n";
        break;
    case MODE_TV:
        render_tv(f);
        evt = "LUMOS_EVT:SHELL:TV\n";
        break;
    case MODE_CONSOLE:
        render_console(f);
        evt = "LUMOS_EVT:SHELL:CONSOLE\n";
        break;
    case MODE_DESKTOP:
    default:
        render_desktop(f);
        evt = "LUMOS_EVT:SHELL:DESKTOP\n";
        break;
    }

    e9_puts(evt);
    e9_puts("LUMOS_READY\n");

    for (;;) {
        extern int kbd_poll(void);
        kbd_poll();                    /* v1: bos; M2'de etkilesim */
        delay_loops(20000);
    }
}
