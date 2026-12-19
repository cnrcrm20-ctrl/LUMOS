/* LUMOS cekirdek — son kullaniciya acilis ekrani (terminal yok, konsol yok).
   Amaç: ilk goruntu temiz, sade ve 'urun' gibi gorunsun (Windows/tvOS hissi). */
#include <stdint.h>
#include "boot_info.h"
#include "fb.h"

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline void cpu_halt(void)
{
    __asm__ volatile("cli; hlt");
}

/* QEMU/Bochs debug portu — test aracimiz buradan "hazir" sinyali alir. */
static void e9_puts(const char *s)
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

static void delay_loops(int n)
{
    for (int i = 0; i < n; i++)
        g_delay_sink += i;
}

static void render_splash(const boot_info_t *bi)
{
    fb_t fb;
    fb_init(&fb, (void *)(uintptr_t)bi->lfb_addr, bi->width, bi->height, bi->pitch);

    /* Arka plan: derin lacivert degrade + logo arkasinda yumusak parilti */
    fb_vgradient(&fb, 0x000B1226, 0x00141E38);

    int cx = (int)fb.w / 2;
    int R = (int)fb.h / 12;                 /* 768 -> 64 */
    if (R < 24) R = 24;
    int orb_cy = (int)fb.h * 39 / 100;      /* ~300 */
    fb_orb(&fb, cx, orb_cy, R, R * 2 + 22);

    /* Logo yazisi */
    int word_y = orb_cy + R + (int)fb.h * 7 / 100;
    fb_text_centered(&fb, "LUMOS", cx, word_y, 8, 0x00FFFFFF);

    /* Ilerleme cubugu (animasyonlu) */
    int bar_w = 340, bar_h = 6;
    int bar_y = word_y + 8 * 8 + (int)fb.h * 6 / 100;
    int bar_x = cx - bar_w / 2;

    for (int pct = 0; pct <= 100; pct += 4) {
        fb_progress(&fb, bar_x, bar_y, bar_w, bar_h, pct);
        delay_loops(60000);
    }
    fb_progress(&fb, bar_x, bar_y, bar_w, bar_h, 100);

    /* Alt yazi (sade ASCII) */
    int cap_y = bar_y + bar_h + (int)fb.h * 4 / 100;
    fb_text_centered(&fb, "Sistem baslatiliyor", cx, cap_y, 2, 0x0093A1BD);
}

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

    render_splash(bi);

    /* Cekirdek hazir: test araci burada PNG alir, gercek donanimda ekran kalir. */
    e9_puts("LUMOS_READY\n");
    for (;;)
        cpu_halt();
}
