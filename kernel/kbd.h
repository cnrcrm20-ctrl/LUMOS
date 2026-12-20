#pragma once
#include <stdint.h>

/* PS/2 klavye — polling surucusu (kesinti gerekmez).
   Erken boot OOBE icin yeterlidir; IRQ1 yolu M2'de gelir. */

#define KEY_LEFT   0x101
#define KEY_RIGHT  0x102
#define KEY_UP     0x103
#define KEY_DOWN   0x104

/* Kontroller self-test (0xAA): klavye var mi? 1 = var, 0 = yok/bilinmiyor */
int kbd_controller_probe(void);

/* Bir sonraki olayi dondurur: ASCII (1..127) veya KEY_*; 0 = bos.
   Make/break, extended (E0) ve Shift durumu surucu tarafindan islenir. */
int kbd_poll(void);

/* Herhangi bir veri hazir mi (hizli bakis). */
int kbd_data_ready(void);
