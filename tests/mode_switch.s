/* Smoke test: real mode -> protected mode -> long mode transition under Unicorn.
   No BIOS involved. If lm_entry runs, RAX will hold MAGIC. */
        .code16
        .global _start
_start:
        cli
        lgdt    gdt_desc
        movl    %cr0, %eax
        orl     $1, %eax
        movl    %eax, %cr0
        ljmp    $0x08, $pm_entry

        .code32
pm_entry:
        movw    $0x10, %ax
        movw    %ax, %ds
        movw    %ax, %es
        movw    %ax, %ss
        movl    $0x90000, %esp

        /* page tables: identity map first 1 GiB with 2 MiB pages */
        movl    $0x1000, %eax            /* PML4[0] -> PDPT |P|W */
        movl    $0x2003, %edx
        movl    %edx, (%eax)
        movl    $0x3003, %edx            /* PDPT[0] -> PD0 |P|W */
        movl    $0x2000, %ecx
        movl    %edx, (%ecx)
        movl    $0x3000, %edi
        xorl    %ecx, %ecx
1:      movl    %ecx, %eax
        shll    $21, %eax
        orl     $0x83, %eax              /* P|W|PS */
        movl    %eax, (%edi,%ecx,8)
        movl    $0, 4(%edi,%ecx,8)
        incl    %ecx
        cmpl    $512, %ecx
        jne     1b

        movl    $0x1000, %eax
        movl    %eax, %cr3
        movl    %cr4, %eax
        orl     $0x20, %eax              /* PAE */
        movl    %eax, %cr4
        movl    $0xC0000080, %ecx        /* EFER */
        rdmsr
        orl     $0x100, %eax             /* LME */
        wrmsr
        movl    %cr0, %eax
        orl     $0x80000000, %eax        /* PG */
        movl    %eax, %cr0
        ljmp    $0x18, $lm_entry

        .code64
lm_entry:
        /* Unicorn 2.x long mode'de mov %ax,%ds istisna atiyor; gercek donanimda
           legal oldugu halde.64-bit'te DS/ES/SS'i tekrar yuklemeye gerek yok:
           koruma modunda birakilan 0x10 degeri gecerli kaliyor. */
        movabs  $0x1122334455667788, %rax
        movq    %rax, 0x400000           /* marker in memory too */
stop_hlt:
        hlt

        .align  8
gdt:
        .quad   0x0000000000000000      /* null */
        .quad   0x00CF9A000000FFFF      /* 0x08: 32-bit code, 4 GiB */
        .quad   0x00CF92000000FFFF      /* 0x10: 32-bit data */
        .quad   0x00AF9A000000FFFF      /* 0x18: 64-bit code (L=1) */
        .quad   0x00CF9200000FFFF      /* 0x20: data (64 uses same) */
gdt_desc:
        .word   gdt_desc - gdt - 1
        .long   gdt
