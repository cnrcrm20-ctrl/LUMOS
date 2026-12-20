#pragma once
#include <stdint.h>

/* CMOS NVRAM ayarlari — kurulum (OOBE) tercihleri.
   Kayitlar: 0x6C/0x6D = magic ('LM'), 0x6E = mod, 0x6F = toplam.
   M7'de (dosya sistemi) dosyaya tasinacak; o zamana kadar CMOS yeterli. */

#define SETTINGS_MAGIC0 0x4C   /* 'L' */
#define SETTINGS_MAGIC1 0x4D   /* 'M' */

#define MODE_DESKTOP 0
#define MODE_TOUCH   1
#define MODE_TV      2
#define MODE_CONSOLE 3

int  settings_load(uint8_t *mode);   /* 1 = gecerli ayar bulundu */
void settings_save(uint8_t mode);

/* RTC saati (BCD -> 0..23 / 0..59); okunamazsa -1 */
/* Tema aksani (0=mavi,1=yesil,2=mor); -1 = kayit yok */
int settings_theme_load(void);
void settings_theme_save(uint8_t idx);
void settings_factory_reset(void);   /* OOBE'yi tekrar zorlar */

int rtc_hour(void);
int rtc_minute(void);
int rtc_month(void);
int rtc_day(void);
