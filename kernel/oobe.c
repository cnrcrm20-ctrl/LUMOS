/* LUMOS OOBE — ilk kurulum akisi.
   Akis: mod kartlari -> onay ozeti (Geri/Bitir) -> settings_save -> shell.
   Navigasyon: sol/sag ok, Enter, Esc. */
#include "oobe.h"
#include "fb.h"
#include "kbd.h"
#include "settings.h"
#include "assets.h"
#include "apps.h"
#include "texts.h"

extern void e9_puts(const char *s);       /* kernel.c */
extern void delay_loops(int n);           /* kernel.c */

typedef struct {
    const char *label;
    const char *desc;
    const image_t *icon;
} mode_card_t;

static const image_t img_desktop = { icon_desktop, ICON_DESKTOP_W, ICON_DESKTOP_H };
static const image_t img_touch   = { icon_touch,   ICON_TOUCH_W,   ICON_TOUCH_H };
static const image_t img_tv      = { icon_tv,      ICON_TV_W,      ICON_TV_H };
static const image_t img_console = { icon_console, ICON_CONSOLE_W, ICON_CONSOLE_H };
static const image_t img_logo    = { lumos_logo,   LUMOS_LOGO_W,   LUMOS_LOGO_H };

static const mode_card_t cards[4] = {
    { "Masaüstü",    "PC / klavye-fare",     &img_desktop },
    { "Dokunmatik",  "Tablet / dokunmatik",  &img_touch },
    { "TV Box",      "HDMI / kumanda",       &img_tv },
    { "Konsol",      "Gamepad / el konsolu", &img_console },
};

static void bg(fb_t *f)
{
    fb_bg(f);                       /* gradyan + yumuşak halolar */
}

/* ---------------------------------------------------------------- kartlar */
static void draw_card(fb_t *f, int x, int y, int w, int h, int sel,
                      const image_t *icon, const char *label,
                      const char *desc)
{
    if (sel) {
        fb_round_rect(f, x - 5, y - 5, w + 10, h + 10, 21, g_accent, 70);
        fb_glass(f, x, y, w, h, 16, 240);
        fb_round_outline(f, x, y, w, h, 16, 2, g_accent, 255);
    } else {
        fb_glass(f, x, y, w, h, 16, 168);
    }
    fb_blit_scaled(f, icon, x + (w - 80) / 2, y + 34, 80, 80);
    uint32_t tc = sel ? 0x00FFFFFF : 0x00D7DEEC;
    fb_text_centered(f, label, x + w / 2, y + 138, 2, tc);
    fb_text_centered(f, desc, x + w / 2, y + 176, 1,
                     sel ? 0x009FC1FF : 0x008A93A6);
    if (sel)
        fb_round_rect(f, x + w / 2 - 18, y + h - 26, 36, 6, 3,
                      g_accent, 255);
}

static const image_a4_t txt_oobe_title = {
    text_oobe_title, TEXT_OOBE_TITLE_W, TEXT_OOBE_TITLE_H };
static const image_a4_t txt_oobe_sub = {
    text_oobe_sub, TEXT_OOBE_SUB_W, TEXT_OOBE_SUB_H };
static const image_a4_t txt_oobe_hint = {
    text_oobe_hint, TEXT_OOBE_HINT_W, TEXT_OOBE_HINT_H };
static const image_a4_t txt_confirm_title = {
    text_confirm_title, TEXT_CONFIRM_TITLE_W, TEXT_CONFIRM_TITLE_H };
static const image_a4_t txt_confirm_warn = {
    text_confirm_warn, TEXT_CONFIRM_WARN_W, TEXT_CONFIRM_WARN_H };
static const image_a4_t txt_noinput_main = {
    text_noinput_main, TEXT_NOINPUT_MAIN_W, TEXT_NOINPUT_MAIN_H };
static const image_a4_t txt_noinput_sub = {
    text_noinput_sub, TEXT_NOINPUT_SUB_W, TEXT_NOINPUT_SUB_H };

static void render_modes(fb_t *f, int sel)
{
    bg(f);
    int cx = (int)f->w / 2;
    fb_image_centered(f, &img_logo, cx, 128);
    fb_image_a4_centered(f, &txt_oobe_title, cx, 206, 0x00FFFFFF);
    fb_image_a4_centered(f, &txt_oobe_sub, cx, 270, 0x0093A1BD);

    int cw = 210, ch = 240, gap = 24;
    int total = 4 * cw + 3 * gap;
    int x0 = (int)f->w / 2 - total / 2;
    int y = 330;
    for (int i = 0; i < 4; i++)
        draw_card(f, x0 + i * (cw + gap), y, cw, ch, i == sel,
                  cards[i].icon, cards[i].label, cards[i].desc);

    fb_image_a4_centered(f, &txt_oobe_hint, cx, 616, 0x00D7DEEC);
    fb_text_centered(f, "LUMOS Kurulumu - Sürüm 0.2", cx, 700, 1, 0x005D6B84);
}

/* ---------------------------------------------------------------- onay */
static void draw_button(fb_t *f, int x, int y, int w, int h,
                        const char *label, int focus)
{
    int r = h / 2;                      /* pill */
    if (focus) {
        fb_round_rect(f, x - 3, y - 3, w + 6, h + 6, r + 3, g_accent, 60);
        fb_round_rect(f, x, y, w, h, r, g_accent, 255);
        fb_round_outline(f, x, y, w, h, r, 2, 0x00FFFFFF, 120);
        fb_text_centered(f, label, x + w / 2, y + (h - 24) / 2, 3,
                         0x00FFFFFF);
    } else {
        fb_glass(f, x, y, w, h, r, 210);
        fb_text_centered(f, label, x + w / 2, y + (h - 24) / 2, 3,
                         0x00D7DEEC);
    }
}

static void render_confirm(fb_t *f, int mode, int focus)
{
    bg(f);
    int cx = (int)f->w / 2;
    fb_image_a4_centered(f, &txt_confirm_title, cx, 88, 0x00FFFFFF);

    int cw = 640, ch = 250;
    int x = cx - cw / 2, y = 190;
    fb_glass(f, x, y, cw, ch, 20, 238);
    fb_round_outline(f, x, y, cw, ch, 20, 2, g_accent, 160);

    const mode_card_t *m = &cards[mode];
    fb_blit_scaled(f, m->icon, x + 48, y + (ch - 110) / 2, 110, 110);
    fb_text_at(f, "Seçiminiz:", x + 210, y + 66, 2, 0x0093A1BD);
    fb_text_at(f, m->label, x + 210, y + 104, 4, 0x00FFFFFF);
    fb_text_at(f, m->desc, x + 210, y + 166, 2, 0x009FC1FF);

    fb_image_a4_centered(f, &txt_confirm_warn, cx, 478, 0x00FFC94F);

    int bw = 230, bh = 66, gap = 40;
    int bx = cx - (2 * bw + gap) / 2, by = 560;
    draw_button(f, bx, by, bw, bh, "< Geri", focus == 0);
    draw_button(f, bx + bw + gap, by, bw, bh, "Bitir", focus == 1);

    fb_text_centered(f, "Enter: etkinleştir - Esc: geri", cx, 690, 1,
                     0x005D6B84);
}

/* ------------------------------------------------------- cihaz baglama */
static void render_noinput(fb_t *f, int phase)
{
    bg(f);
    int cx = (int)f->w / 2;
    fb_image_centered(f, &img_logo, cx, 220);
    fb_image_a4_centered(f, &txt_noinput_main, cx, 386, 0x00FFFFFF);
    /* nefes alan ipucu: parlakligi ucgen dalgayla oynat */
    int t = phase % 128;
    if (t > 64)
        t = 128 - t;
    uint32_t r = 0x5D + (0xC8 - 0x5D) * t / 64;
    uint32_t g = 0x6B + (0xD6 - 0x6B) * t / 64;
    uint32_t b = 0x84 + (0xF0 - 0x84) * t / 64;
    fb_image_a4_centered(f, &txt_noinput_sub, cx, 464,
                     (r << 16) | (g << 8) | b);
}

/* ------------------------------------------------------------- ana dongu */
extern fb_t g_fb;

uint8_t oobe_run(void)
{
    fb_t *f = &g_fb;
    int state = 0;                   /* 0 = mod kartlari, 1 = onay */
    int sel = 0, focus = 0;          /* focus: 0 = Geri, 1 = Bitir */

    /* Erken boot: giris cihazi var mi? Yoksa sik bir "baglayin" ekrani. */
    if (!kbd_controller_probe()) {
        int phase = 0;
        render_noinput(f, phase);
        e9_puts("LUMOS_EVT:NOINPUT\n");
        while (!kbd_poll()) {
            if ((phase & 0x3FF) == 0)
                render_noinput(f, phase);
            phase++;
            delay_loops(4000);
        }
        e9_puts("LUMOS_EVT:INPUT_OK\n");
    }

    render_modes(f, sel);
    e9_puts("LUMOS_EVT:MODES\n");

    for (;;) {
        int k = kbd_poll();
        if (state == 0) {
            if (k == KEY_LEFT || k == 'a' || k == 'A') {
                if (sel > 0) sel--;
                render_modes(f, sel);
            } else if (k == KEY_RIGHT || k == 'd' || k == 'D') {
                if (sel < 3) sel++;
                render_modes(f, sel);
            } else if (k == '\r' || k == ' ') {
                state = 1;
                focus = 0;
                render_confirm(f, sel, focus);
                e9_puts("LUMOS_EVT:CONFIRM\n");
            }
        } else {
            if (k == KEY_LEFT || k == KEY_RIGHT) {
                focus ^= 1;
                render_confirm(f, sel, focus);
            } else if (k == 27) {     /* Esc -> geri */
                state = 0;
                render_modes(f, sel);
                e9_puts("LUMOS_EVT:MODES\n");
            } else if (k == '\r') {
                if (focus == 0) {     /* "< Geri" */
                    state = 0;
                    render_modes(f, sel);
                    e9_puts("LUMOS_EVT:MODES\n");
                } else {              /* "Bitir": kalici yaz */
                    settings_save((uint8_t)sel);
                    e9_puts("LUMOS_EVT:SAVED\n");
                    return (uint8_t)sel;
                }
            }
        }
        delay_loops(8000);
    }
}
