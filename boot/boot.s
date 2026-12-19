/* LUMOS bootloader — asamadan amaca (sifirdan, GRUB yok).
 *
 * Stage1 (512B, 0x7C00): BIOS'tan gelir, stage2'yi diskten yukler, jumper verir.
 * Stage2 (0x7E00):  A20 -> VBE grafik modu -> cekirdek yukleme -> koruma modu
 *                   -> long mode (64-bit) -> cekirdege jump (RDI = boot_info).
 *
 * Bellek haritasi:
 *   0x1000-0x6FFF  sayfa tablolari (PML4, PDPT, 4xPD — 4GiB identity map)
 *   0x7000         boot_info (cekirdek giris kontrati)
 *   0x7100         VBE mode info gecici tamponu
 *   0x7C00         stage1
 *   0x7E00         stage2 (en fazla 16 sector / 8KiB)
 *   0x20000        cekirdek (flat binary, entry ilk bayt)
 *   0x90000        gecici koruma-modu yigini
 */

/* ------------------------------ STAGE1 ------------------------------ */
.section .stage1, "ax"
.code16
.global _start
_start:
    ljmp    $0x0000, $1f            /* CS'yi 0x0000'a sabitle (07C0:0000 girisi de olsa) */
1:
    cli
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss
    movw    $0x7C00, %sp
    sti

    /* stage2'yi yukle: LBA 1..16 -> 0x7E00 */
    movw    $dap_stage2, %si
    movb    $0x42, %ah
    int     $0x13
    jc      disk_fail

    movb    %dl, boot_drive         /* disk surucusunu stage2'ye birak */
    ljmp    $0x0000, $stage2_entry

disk_fail:
    cli
2:  hlt
    jmp     2b

.align 4
dap_stage2:
    .byte   0x10, 0x00
    .word   16                      /* sector sayisi */
    .word   0x7E00                  /* ofset */
    .word   0x0000                  /* segment */
    .quad   1                       /* LBA */

/* ------------------------------ STAGE2 ------------------------------ */
.section .stage2, "ax"
.code16
.global stage2_entry
stage2_entry:
    /* boot_drive bayti stage1 tarafindan yukleme sonrasi yazildi. */

    /* --- Hizli A20 (port 0x92) --- */
    inb     $0x92, %al
    orb     $0x02, %al
    andb    $0xFE, %al               /* reset bitini tetikleme */
    outb    %al, $0x92

    /* --- Cekirdek basligi: LBA 17 -> 0x7000 --- */
    movw    $dap_hdr, %si
    movb    $0x42, %ah
    movb    boot_drive, %dl
    int     $0x13
    jc      boot_fail
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es
    cmpl    $0x4B4D554C, 0x7000      /* "LUMK" (LE) */
    jne     boot_fail
    movl    0x7004, %eax
    movl    %eax, kern_sectors

    /* --- Cekirdegi 0x20000'e yukle (64K sinirini asmayan parcalar) --- */
    movl    $18, cur_lba
    movl    $0x20000, cur_lin
load_loop:
    movl    kern_sectors, %eax
    testl   %eax, %eax
    jz      load_done

    movl    cur_lin, %edx
    andl    $0xFFFF, %edx
    movl    $0x10000, %ecx
    subl    %edx, %ecx
    shrl    $9, %ecx                 /* bu 64K penceresine kalan sector */
    cmpl    %ecx, %eax
    jbe     3f
    movl    %ecx, %eax
3:  cmpl    $64, %eax                /* tek INT13 icin en fazla 64 sector */
    jbe     4f
    movl    $64, %eax
4:  movw    %ax, dap_kern+2          /* count */
    movl    cur_lin, %edx
    shrl    $4, %edx                 /* linear -> segment (ofset 0) */
    movw    %dx, dap_kern+6
    movl    cur_lba, %edx
    movl    %edx, dap_kern+8         /* LBA 32-bit (disk kucuk) */
    movl    $0, dap_kern+12

    movw    $dap_kern, %si
    movb    $0x42, %ah
    movb    boot_drive, %dl
    int     $0x13
    jc      boot_fail
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es

    movzwl  dap_kern+2, %ecx
    addl    %ecx, cur_lba
    subl    %ecx, kern_sectors
    shll    $9, %ecx
    addl    %ecx, cur_lin
    jmp     load_loop
load_done:

    /* --- VBE grafik modu sec: 1024x768x32 -> 800x600x32 -> ... --- */
    movw    $vbe_modes, %si
vbe_try:
    movw    (%si), %cx
    testw   %cx, %cx
    jz      boot_fail                /* hicbiri olmadi */
    addw    $2, %si
    pushw   %si

    movw    $0x4F01, %ax             /* mod bilgisi */
    movw    $0x7100, %di
    int     $0x10
    pushw   %ax                      /* donus degerini koru */
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es
    popw    %ax
    cmpw    $0x004F, %ax
    jne     vbe_next
    movw    0x7100, %ax              /* ozellikler */
    andw    $0x0091, %ax             /* destekli + grafik + LFB */
    cmpw    $0x0091, %ax
    jne     vbe_next

    movw    -2(%si), %cx
    orw     $0x4000, %cx             /* banka degil, lineer framebuffer */
    movw    $0x4F02, %ax             /* modu kur */
    int     $0x10
    pushw   %ax
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es
    popw    %ax
    cmpw    $0x004F, %ax
    jne     vbe_next

    movw    0x7110, %ax              /* pitch */
    movw    %ax, vbe_pitch
    movw    0x7112, %ax              /* genislik */
    movw    %ax, vbe_width
    movw    0x7114, %ax              /* yukseklik */
    movw    %ax, vbe_height
    movb    0x7119, %al              /* bpp */
    movb    %al, vbe_bpp
    movl    0x7127, %eax             /* LFB fiziksel adresi */
    movl    %eax, vbe_lfb
    popw    %si
    jmp     vbe_ok
vbe_next:
    popw    %si
    jmp     vbe_try
vbe_ok:

    /* --- boot_info (0x7000): artik baslik tuketildi, uzerine yaz --- */
    movl    $0x4C554D4F, 0x7000      /* magic 'LUMO' */
    movl    $0x00000001, 0x7004      /* version */
    movl    vbe_lfb, %eax
    movl    %eax, 0x7008
    movzwl  vbe_pitch, %eax
    movl    %eax, 0x700C
    movzwl  vbe_width, %eax
    movl    %eax, 0x7010
    movzwl  vbe_height, %eax
    movl    %eax, 0x7014
    movzbl  vbe_bpp, %eax
    movl    %eax, 0x7018

    /* --- Sayfa tablolari: 0x1000-0x6FFF sifirla, 4GiB identity map --- */
    xorl    %eax, %eax
    movl    $0x1000, %edi
    movl    $6144, %ecx              /* 24576 bayt / 4 */
    cld
    rep stosl
    movl    $0x2003, 0x1000          /* PML4[0] -> PDPT */
    movl    $0x3003, 0x2000          /* PDPT[0] -> PD0 (0-1GiB) */
    movl    $0x4003, 0x2008          /* PDPT[1] -> PD1 (1-2GiB) */
    movl    $0x5003, 0x2010          /* PDPT[2] -> PD2 (2-3GiB) */
    movl    $0x6003, 0x2018          /* PDPT[3] -> PD3 (3-4GiB, LFB burada) */

    xorl    %ebx, %ebx               /* PD indeksi 0..3 */
pd_loop:
    movl    %ebx, %edi
    shll    $12, %edi                /* PD adresi = 0x3000 + i*0x1000 */
    addl    $0x3000, %edi
    xorl    %ecx, %ecx               /* girdi indeksi 0..511 */
pe_loop:
    movl    %ebx, %eax
    shll    $30, %eax                /* 1GiB adimlari */
    movl    %ecx, %edx
    shll    $21, %edx                /* 2MiB adimlari */
    addl    %edx, %eax
    orl     $0x83, %eax              /* P|W|PS (2MiB sayfa) */
    movl    %eax, (%edi,%ecx,8)
    movl    $0, 4(%edi,%ecx,8)
    incl    %ecx
    cmpl    $512, %ecx
    jne     pe_loop
    incl    %ebx
    cmpl    $4, %ebx
    jne     pd_loop

    /* --- Koruma moduna gec --- */
    cli
    lgdt    gdt_desc
    movl    %cr0, %eax
    orl     $1, %eax
    movl    %eax, %cr0
    ljmp    $0x08, $pm_entry

/* ------------------------- 32-BIT KORUMA MODU ------------------------- */
.code32
pm_entry:
    movw    $0x10, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss
    movl    $0x90000, %esp

    movl    $0x1000, %eax            /* CR3 = PML4 */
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

/* --------------------------- 64-BIT LONG MODE -------------------------- */
.code64
lm_entry:
    /* Unicorn 2.x long mode'de mov %ax,%ds istisna attigi icin DS/ES/SS
       tekrar yuklenmiyor (koruma modundaki 0x10 degeri gecerli kalir). */
    movl    $0x7000, %edi            /* Arg1: boot_info* (SysV ABI) */
    cld
    movabs  $0x20000, %rax           /* cekirdek entry (flat binary ilk bayt) */
    jmp     *%rax

/* --------------------------- ORTAK (16-bit) ---------------------------- */
.code16
boot_fail:
    cli
5:  hlt
    jmp     5b

.align 4
dap_hdr:
    .byte   0x10, 0x00
    .word   1                        /* 1 sector: baslik */
    .word   0x0000                   /* ofset */
    .word   0x0700                   /* segment: 0x7000 */
    .quad   17                       /* LBA */

.align 4
dap_kern:
    .byte   0x10, 0x00
    .word   64                       /* count (dongude guncellenir) */
    .word   0x0000                   /* ofset */
    .word   0x2000                   /* segment (dongude guncellenir) */
    .quad   18                       /* LBA (dongude guncellenir) */

vbe_modes:
    .word   0x0117                    /* 1024x768x32 */
    .word   0x0115                    /* 800x600x32 */
    .word   0x0118                    /* 1280x1024x32 */
    .word   0x0112                    /* 640x480x32 */
    .word   0x0000

boot_drive:     .byte 0
                .align 2
kern_sectors:   .long 0
cur_lba:        .long 0
cur_lin:        .long 0
vbe_lfb:        .long 0
vbe_pitch:      .word 0
vbe_width:      .word 0
vbe_height:     .word 0
vbe_bpp:        .byte 0

.align 8
gdt:
    .quad   0x0000000000000000       /* 0x00: null */
    .quad   0x00CF9A000000FFFF       /* 0x08: 32-bit kod */
    .quad   0x00CF92000000FFFF       /* 0x10: 32-bit veri */
    .quad   0x00AF9A000000FFFF       /* 0x18: 64-bit kod (L=1) */
    .quad   0x00CF92000000FFFF       /* 0x20: veri (64-bit uyumlu) */
gdt_desc:
    .word   gdt_desc - gdt - 1
    .long   gdt

    .section .note.GNU-stack, "", @progbits
