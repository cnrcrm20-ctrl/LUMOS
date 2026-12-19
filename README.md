# LUMOS

**Sıfırdan yazılmış, kendi bootloader'ına sahip, x86_64 işletim sistemi.**

Hedef: son kullanıcıya yönelik — terminal/konsol yok, geliştirici boot ekranı yok.
Windows / tvOS gibi "ürün" hissi veren, dağıtılabilir bir masaüstü işletim sistemi.
Kapalı kaynak (proprietary) — tüm hakları saklıdır.

## Şu anki durum (M1 — temel)

`lumos.img` açılışta şunları yapar:

1. **Bootloader (bizim, GRUB yok)** — 512B stage1 → stage2, A20, VBE ile
   1024×768×32 grafik modu, çekirdeği diskten yükler, sayfa tablolarını kurar,
   koruma modundan **64-bit long mode**'a geçer.
2. **Çekirdek (C + asm, freestanding)** — doğrudan framebuffer üzerinde,
   terminal tamamen atlanarak **tüketiciye yönelik açılış ekranı** çizer:
   degrade arka plan, parlayan orb logo, antialias'lı LUMOS wordmark'ı,
   animasyonlu ilerleme çubuğu, alt yazı.
3. **Test altyapısı** — QEMU/KVM gerektirmez: `tools/boot_test.py` Unicorn
   emülatörü üzerinde BIOS servislerini (INT 10h/13h) taklit eder, gerçek
   bootloader + çekirdek kodunu çalıştırır ve framebuffer'ı PNG olarak üretir.

```
$ make            # build/lumos.img (1.44MiB disk imajı)
$ make test       # tam zincir boot testi -> build/boot_splash.png
$ make smoke      # 16->32->64 bit mod geçiş duman testi
```

Gereksinimler: `gcc`, `ld`, `make`, `python3` + `.venv` (otomatik: `unicorn`,
`pillow` — internet erişimiyle kurulur).

## Depo düzeni

```
boot/boot.s, boot/boot.ld   # bootloader (gas + linker betiği)
kernel/                     # 64-bit çekirdek
  entry_64.S                #   giriş: BSS sıfırla, yığın, kernel_main çağır
  kernel.c                  #   açılış ekranı sahnesi
  fb.c, fb.h                #   framebuffer çizim (FP'siz tam sayı matematiği)
  boot_info.h               #   bootloader ↔ çekirdek sözleşmesi (0x7000)
  linker.ld                 #   çekirdek 0x20000'e bağlı
third_party/font8x8_basic.h # public-domain 8x8 font
tools/
  mkimage.py                # disk imajı üretici (LUMK başlık sektörü)
  boot_test.py              # Unicorn tam-zincir boot testi -> PNG
  mode_switch_test.py       # mod geçiş duman testi
docs/yol-haritasi.md        # yol haritası
```

## Bellek haritası (M1)

| Adres        | Ne |
|--------------|----|
| `0x1000-0x6FFF` | sayfa tabloları (4 GiB identity map, 2MiB sayfalar) |
| `0x7000`     | `boot_info_t` (LFB adresi, çözünürlük, pitch, bpp) |
| `0x7C00`     | stage1 (512B, `0x55AA` imzalı) |
| `0x7E00`     | stage2 (≤8KiB) |
| `0x20000`    | çekirdek (flat binary, entry = ilk bayt) |
| `0x90000`    | koruma modu geçiş yığını |
| `0xFD000000` | VBE lineer framebuffer |

## Lisans

Telif hakkı — kapalı kaynak. İzin verilmedikçe çoğaltma, dağıtım veya değiştirme
yapılamaz. `third_party/` içindeki public-domain font bu kısıtlamanın dışındadır.
