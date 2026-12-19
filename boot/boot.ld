/* Bootloader linker betigi: stage1 tam 512B (0xAA55 imzali), stage2 onu takip eder. */
ENTRY(_start)

SECTIONS
{
    . = 0x7C00;

    .stage1 :
    {
        KEEP(*(.stage1))
        /* Not: bu ld surumunde cikti bolumu icinde '.' bolume-gore ofsettir */
        . = 510;
        SHORT(0xAA55);              /* BIOS imzasi */
    }

    .stage2 :
    {
        KEEP(*(.stage2))
    }

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }

    ASSERT(SIZEOF(.stage1) == 512, "stage1 512 bayt olmali")
    ASSERT(SIZEOF(.stage2) <= 8192, "stage2 16 sectorden (8KiB) buyuk")
}
