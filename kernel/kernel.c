/* LUMOS cekirdek — son kullaniciya acilis (terminal/konsol yok).
   Akis: splash (logo) -> cihaz kontrolu -> OOBE (ilk acilis) veya
   dogrudan kayitli modun shell'i. */
#include <stdint.h>
#include "boot_info.h"
#include "fb.h"
#include "settings.h"
#include "assets.h"
#include "apps.h"
#include "texts.h"

fb_t g_fb;                            /* OOBE/shell paylasir */

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline void cpu_halt(void)
{
    __asm__ volatile("cli; hlt");
}

/* QEMU/Bochs debug portu — test aracimiz buradan olay sinyalleri alir. */
void e9_puts(const char *s)
{
    while (*s)
        outb(0xE9, (uint8_t)*s++);
}

/* gcc bazen bu sembolleri gomulu cagirir (freestanding). */
void *memset(void *dst, int c, unsigned long n)
{
    unsigned char *d = dst;
    while (n--)
        *d++ = (unsigned char)c;
    return dst;
}

void *memcpy(void *dst, const void *src, unsigned long n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (n--)
        *d++ = *s++;
    return dst;
}

static volatile int g_delay_sink;

void delay_loops(int n)
{
    for (int i = 0; i < n; i++)
        g_delay_sink += i;
}

static const image_t img_logo = {
    lumos_logo, LUMOS_LOGO_W, LUMOS_LOGO_H
};

/* Hizli, temiz acilis: logo + ilerleme cubugu (gereksiz bekleme yok). */
static const image_a4_t txt_splash = {
    text_splash_status, TEXT_SPLASH_STATUS_W, TEXT_SPLASH_STATUS_H };

static void render_splash(const boot_info_t *bi)
{
    (void)bi;
    fb_t *f = &g_fb;
    fb_bg(f);                       /* hazır gradyan + yumuşak halolar */

    int cx = (int)f->w / 2;
    /* parlayan şeffaf logo — hafif büyütülmüş, ferah ortada */
    int lw = 172;
    fb_blit_scaled(f, &img_logo, cx - lw / 2,
                   (int)f->h * 32 / 100 - lw / 2, lw, lw);

    /* ince yükleme çubuğu */
    int bar_w = 360, bar_h = 8;
    int bar_x = cx - bar_w / 2;
    int bar_y = (int)f->h * 60 / 100;
    for (int pct = 0; pct <= 100; pct += 5) {
        fb_progress(f, bar_x, bar_y, bar_w, bar_h, pct);
        delay_loops(30000);
    }
    fb_progress(f, bar_x, bar_y, bar_w, bar_h, 100);

    fb_image_a4_centered(f, &txt_splash, cx, bar_y + 36, 0x0093A1BD);
}

extern uint8_t oobe_run(void);
extern void shell_run(uint8_t mode);

void kernel_main(const boot_info_t *bi)
{
    if (!bi || bi->magic != LUMOS_BOOT_MAGIC) {
        e9_puts("LUMOS_ERR_BAD_BOOTINFO\n");
        cpu_halt();
    }
    if (bi->bpp != 32) {
        e9_puts("LUMOS_ERR_BPP\n");
        cpu_halt();
    }

    fb_init(&g_fb, (void *)(uintptr_t)bi->lfb_addr, bi->width, bi->height,
            bi->pitch);

    render_splash(bi);
    e9_puts("LUMOS_EVT:SPLASH_DONE\n");

    {
        extern void theme_apply(int);
        int th = settings_theme_load();
        if (th >= 0)
            theme_apply(th);
    }

    uint8_t mode;
    if (settings_load(&mode)) {
        /* Sonraki acilislar: OOBE yok, dogrudan secili arayuz */
        shell_run(mode);
    } else {
        mode = oobe_run();             /* cihaz kontrolu + kurulum akisi */
        shell_run(mode);
    }
}
