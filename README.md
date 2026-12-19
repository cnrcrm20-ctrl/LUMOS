# LUMOS

**Sıfırdan yazılmış, kendi bootloader'ına sahip, x86_64 işletim sistemi.**

Hedef: son kullanıcıya yönelik — terminal/konsol yok, geliştirici boot ekranı yok.
Windows / tvOS gibi "ürün" hissi veren, dağıtılabilir bir masaüstü işletim sistemi.
Kapalı kaynak (proprietary) — tüm hakları saklıdır.

## Şu anki durum (M2 — OOBE + 4 mod + ISO)

`lumos.iso` / `lumos.img` açılışta şunları yapar:

1. **Bootloader (bizim, GRUB yok)** — 512B stage1 → stage2, A20, VBE ile
   1024×768×32 grafik modu, çekirdeği diskten yükler, sayfa tablolarını kurar,
   koruma modundan **64-bit long mode**'a geçer. Disk okuma **EDD + CHS
   fallback**'li (ISO/CD ve eski BIOS yolları da destekte).
2. **Erken boot girdi katmanı** — açılışta USB HID/PS2 denetleyici (klavye)
   kendini test eder; hiç giriş cihazı yoksa şık **"bağlayın" ekranı**
   (tuş gelene kadar bekler, sonra akışa devam eder).
3. **OOBE (ilk açılış sihirbazı)** — logo splash → "Bu cihazı ne olarak
   kullanacaksınız?": **Masaüstü / Dokunmatik / TV Box / Konsol** kartları →
   seçim hemen kaydedilmez, **özet onay ekranı** ("Seçiminiz: …, bu seçim
   değiştirilemez" + `< Geri` / `Bitir`) → sadece **Bitir** salt-okunur
   ayar dosyasına yazar. Sonraki açılışta doğrudan seçilen shell.
4. **4 mod shell'i** — masaüstü (ikon ızgarası + görev çubuğu + saat),
   dokunmatik (büyük kartlar), TV (10ft kartlar + **AI Asistan kartı
   kapalı**), konsol (3 buton). Hepsi E9 marker + `LUMOS_READY`.
5. **Varlıklar** — Pillow ile üretilen özgün geometrik logo + 12 flat/glass
   ikon; büyük başlıklar **Poppins** (SOF/OFL) ile önceden render edilip
   4-bit alfa olarak gömülür, küçük metinler TR destekli 8x8 bitmap.
6. **Test altyapısı** — QEMU/KVM gerektirmez: `tools/boot_test.py` Unicorn
   üzerinde INT 10h/13h + klavye portları + CMOS'u taklit eder; OOBE akışını
   (kart seçimi → onay → Bitir → shell), kalıcılığı, "bağlan" ekranını ve
   CHS yolunu senaryolar halinde koşar, her marker'da PNG üretir.

```
$ make            # build/lumos.img (1.44MiB disk imajı)
$ make iso        # lumos.iso (repo kökü — VM'e bağlanabilir teslimat)
$ make test       # tam zincir boot testi (7 senaryo) -> build/shot_*.png
$ make smoke      # 16->32->64 bit mod geçiş duman testi
```

Gereksinimler: `gcc`, `ld`, `make`, `python3` + `.venv` (otomatik: `unicorn`,
`pillow` — internet erişimiyle kurulur).

## Depo düzeni

```
boot/boot.s, boot/boot.ld   # bootloader (gas + linker betiği; EDD+CHS)
kernel/                     # 64-bit çekirdek
  entry_64.S                #   giriş: BSS sıfırla, yığın, kernel_main çağır
  kernel.c                  #   splash + OOBE/shell akış yönetimi
  oobe.c, shell.c           #   ilk açılış sihirbazı + 4 mod arayüzü
  kbd.c                     #   PS/2/USB-HID klavye (erken boot self-test)
  settings.c                #   salt-okunur/korumalı tercih dosyası
  fb.c, fb.h                #   framebuffer çizim (UTF-8, blit, a4 metin)
  font8x8_tr.c              #   TR karakterli 8x8 bitmap font
  boot_info.h               #   bootloader ↔ çekirdek sözleşmesi (0x7000)
  linker.ld                 #   çekirdek 0x100000'e bağlı
assets/                     #   Pillow ile üretilen logo + ikonlar + metinler
third_party/                #   font8x8 (public-domain), Poppins (OFL)
tools/
  mkimage.py                # disk imajı üretici (LUMK + LOAD_WINDOW)
  mkis0.py                  # El Torito ISO üretici -> lumos.iso
  gen_assets.py             # logo/ikona/Poppins metin üretimi
  png2c.py                  # PNG -> C (RGBA + 4-bit alfa)
  boot_test.py              # Unicorn tam-zincir testi (7 senaryo) -> PNG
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
| `0x20000`    | çekirdek yüklemesi (geçici; stage2 → 1MiB kopyalar) |
| `0x100000`   | çekirdek (flat binary, entry = ilk bayt) |
| `0x90000`    | koruma modu geçiş yığını |
| `0xFD000000` | VBE lineer framebuffer |

## Lisans

Telif hakkı — kapalı kaynak (proprietary). İzin verilmedikçe çoğaltma, dağıtım
veya değiştirme yapılamaz. `third_party/` içindeki iki font bu kısıtlamanın
dışındadır:

- `font8x8_basic.h` — public domain.
- `Poppins` (SemiBold/Regular, `third_party/fonts/`) — SIL Open Font License
  1.1 (OFL). Yazılıma gömülü değil, yalnızca varlık üretiminde (araç tarafı)
  kullanılır; OFL metni: https://openfontlicense.org
