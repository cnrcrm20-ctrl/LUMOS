#pragma once
#include <stdint.h>

/* OOBE — ilk kurulum akisi (terminal yok, tamamen grafik).
   Kart sec -> onay (Geri/Bitir) -> CMOS'a kalici yaz -> shell'e gec. */
uint8_t oobe_run(void);
