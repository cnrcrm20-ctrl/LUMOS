/* LUMOS cekirdek linker betigi: flat binary, entry = ilk bayt (0x100000).
   Bootloader cekirdegi 0x20000 altinda yukler, koruma modunda buraya kopyalar. */
ENTRY(_start)

SECTIONS
{
    . = 0x100000;

    .text :
    {
        KEEP(*(.text.boot))
        *(.text .text.*)
    }

    .rodata : { *(.rodata .rodata.*) }

    .data : { *(.data .data.*) }

    .bss (NOLOAD) :
    {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(16);
        . += 0x8000;                /* 32KiB cekirdek yigini */
        __stack_top = .;
        __bss_end = .;
    }

    __kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }

    ASSERT(__kernel_end < 0x01000000, "cekirdek 16MiB'i asti")
}
