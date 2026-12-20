/* LUMOS cekirdek girisi — bootloader long mode'de RDI = boot_info ile gelir. */
    .section .text.boot, "ax"
    .code64
    .global _start
    .type   _start, @function
_start:
    cli
    movq    %rdi, %rbx               /* boot_info* sakla */

    /* Yigini kur (16 hizala) */
    leaq    __stack_top(%rip), %rsp
    andq    $-16, %rsp

    /* BSS'i sifirla (yigin dahil — henuz kullanilmadi) */
    leaq    __bss_start(%rip), %rdi
    leaq    __bss_end(%rip), %rcx
    subq    %rdi, %rcx
    cld
    xorl    %eax, %eax
    rep stosb

    movq    %rbx, %rdi               /* ilk arguman: boot_info* */
    call    kernel_main

1:  hlt
    jmp     1b

    .size   _start, . - _start

    .section .note.GNU-stack, "", @progbits
