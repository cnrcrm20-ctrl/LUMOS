/* CMOS/RTC erisimi (port 0x70/0x71) + kalici ayar saklama. */
#include "settings.h"

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static uint8_t cmos_read(uint8_t reg)
{
    outb(0x70, (uint8_t)(reg | 0x80));   /* NMI kapali tut */
    return inb(0x71);
}

static void cmos_write(uint8_t reg, uint8_t val)
{
    outb(0x70, (uint8_t)(reg | 0x80));
    outb(0x71, val);
}

int settings_load(uint8_t *mode)
{
    uint8_t m0 = cmos_read(0x6C);
    uint8_t m1 = cmos_read(0x6D);
    if (m0 != SETTINGS_MAGIC0 || m1 != SETTINGS_MAGIC1)
        return 0;
    uint8_t m = cmos_read(0x6E);
    if (m > MODE_CONSOLE)
        return 0;
    uint8_t sum = (uint8_t)(SETTINGS_MAGIC0 + SETTINGS_MAGIC1 + m);
    if (cmos_read(0x6F) != sum)
        return 0;
    *mode = m;
    return 1;
}

void settings_save(uint8_t mode)
{
    cmos_write(0x6C, SETTINGS_MAGIC0);
    cmos_write(0x6D, SETTINGS_MAGIC1);
    cmos_write(0x6E, mode);
    cmos_write(0x6F, (uint8_t)(SETTINGS_MAGIC0 + SETTINGS_MAGIC1 + mode));
}

static int bcd2bin(uint8_t v)
{
    return (v >> 4) * 10 + (v & 0x0F);
}

int rtc_hour(void)
{
    uint8_t h = cmos_read(0x04);
    if (h & 0x40)                       /* 12 saat modu */
        h &= 0x7F;
    int v = bcd2bin(h);
    return (v >= 0 && v < 24) ? v : -1;
}

int rtc_minute(void)
{
    int v = bcd2bin(cmos_read(0x02));
    return (v >= 0 && v < 60) ? v : -1;
}
