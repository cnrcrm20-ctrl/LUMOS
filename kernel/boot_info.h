#pragma once
#include <stdint.h>

/* Bootloader <-> cekirdek anlasmasi. Stage2 0x7000'e yazar,
   cekirdek girisi RDI ile bu isareti alir. */
#define LUMOS_BOOT_MAGIC 0x4C554D4Fu   /* 'LUMO' */

typedef struct __attribute__((packed)) {
    uint32_t magic;        /* LUMOS_BOOT_MAGIC */
    uint32_t version;      /* anlasma surumu */
    uint32_t lfb_addr;     /* lineer framebuffer fiziksel adresi */
    uint32_t pitch;        /* satir basi bayt */
    uint32_t width;        /* piksel */
    uint32_t height;       /* piksel */
    uint8_t  bpp;          /* bit/piksel (32 beklenir) */
    uint8_t  reserved[3];
} boot_info_t;
