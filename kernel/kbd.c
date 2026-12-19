/* PS/2 klavye polling surucusu — scancode set 1.
   Test seam: konsol cihazinin kendi portlari; harici bagimlilik yok. */
#include "kbd.h"

static inline uint8_t inb(uint16_t port)
{
    uint8_t v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

#define ST_OUTPUT 0x01   /* cikti tamponu dolu (okunacak veri var) */
#define ST_INPUT  0x02   /* giris tamponu dolu (komut bekliyor) */

static int wait_output(int want_full)
{
    for (int i = 0; i < 100000; i++) {
        uint8_t st = inb(0x64);
        if (want_full ? (st & ST_OUTPUT) : !(st & ST_INPUT))
            return 1;
    }
    return 0;
}

static int shift_down;
static int ext_next;      /* sonraki bayt E0 uzantisi mi */

int kbd_controller_probe(void)
{
    if (!wait_output(0))
        return 0;
    outb(0x64, 0xAA);                 /* kontrolcu self-test */
    if (!wait_output(1))
        return 0;
    uint8_t r = inb(0x60);
    return r == 0x55;                 /* 0x55 = OK, 0xFC = klavye yok */
}

int kbd_data_ready(void)
{
    return inb(0x64) & ST_OUTPUT;
}

/* US duzen; Turkce ozel harfler icin ayri harita M2'de (AltGr). */
static const char plain[0x40] = {
/* 00 */ 0,   27,  '1', '2', '3', '4', '5', '6',
/* 08 */ '7', '8', '9', '0', '-', '=', 8,   9,
/* 10 */ 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',
/* 18 */ 'o', 'p', '[', ']', 13,  0,   'a', 's',
/* 20 */ 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',
/* 28 */ '\'','`', 0,   '\\','z', 'x', 'c', 'v',
/* 30 */ 'b', 'n', 'm', ',', '.', '/', 0,   ' ',
};

static const char shifted[0x40] = {
/* 00 */ 0,   27,  '!', '@', '#', '$', '%', '^',
/* 08 */ '&', '*', '(', ')', '_', '+', 8,   9,
/* 10 */ 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
/* 18 */ 'O', 'P', '{', '}', 13,  0,   'A', 'S',
/* 20 */ 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',
/* 28 */ '"', '~', 0,   '|', 'Z', 'X', 'C', 'V',
/* 30 */ 'B', 'N', 'M', '<', '>', '?', 0,   ' ',
};

int kbd_poll(void)
{
    if (!(inb(0x64) & ST_OUTPUT))
        return 0;
    uint8_t sc = inb(0x60);

    if (sc == 0xE0) {
        ext_next = 1;
        return 0;
    }

    int ext = ext_next;
    ext_next = 0;

    if (sc & 0x80) {                  /* break */
        uint8_t make = sc & 0x7F;
        if (make == 0x2A || make == 0x36)
            shift_down = 0;
        /* ctrl birakildi: v1'de kullanilmiyor */
        return 0;
    }

    if (sc == 0x2A || sc == 0x36) {
        shift_down = 1;
        return 0;
    }

    if (ext) {
        switch (sc) {
        case 0x4B: return KEY_LEFT;
        case 0x4D: return KEY_RIGHT;
        case 0x48: return KEY_UP;
        case 0x50: return KEY_DOWN;
        default:   return 0;
        }
    }

    if (sc < 0x40) {
        char c = shift_down ? shifted[sc] : plain[sc];
        return (unsigned char)c;
    }
    return 0;
}
