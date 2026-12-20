# LUMOS Yol Haritası

İlke: **son kullanıcı** hedef. Terminal, konsol ve geliştirici ekranları yok.
Dağıtılabilir (Windows gibi), 64-bit, fare + klavye + dokunmatik girişli.

## Tamamlananlar

### M1 — Temel: boot + açılış ekranı ✅
- Kendi bootloader'ı (GRUB yok): stage1 → stage2 → VBE → long mode
- 64-bit çekirdek, framebuffer üzerinde tüketiciye yönelik splash
  (degrade, orb logo, antialias'lı wordmark, animasyonlu ilerleme çubuğu)
- QEMU gerektirmeyen tam-zincir test (Unicorn emülasyon + PNG çıktısı)

### M2 (kullanıcı katmanı) — OOBE + 4 mod shell + ISO ✅
- **Erken boot girdi**: USB HID/PS2 klavye denetleyici self-test'i; cihaz
  yoksa "bağlayın" ekranı → tuş gelince akışa devam
- **OOBE**: kartlı mod seçimi (Masaüstü/Dokunmatik/TV/Konsol) → özet onay
  (`< Geri` / `Bitir`, Esc geri dönüşlü) → yalnız Bitir kaydeder (salt-okunur
  ayar dosyası) → sonraki açılışta doğrudan seçili shell
- **4 mod arayüzü**: masaüstü (ızgara + görev çubuğu + saat), dokunmatik
  (büyük kartlar), TV (10ft), konsol — son kullanıcıya yönelik, terminal yok
- **Varlıklar**: özgün geometrik logo + 12 flat/glass ikon (Pillow),
  Poppins (OFL) başlıklar 4-bit alfa gömülü, TR 8x8 bitmap küçük metin
- **Disk/ISO**: EDD + CHS fallback (18 spt / 2 head), El Torito
  floppy-emülasyonlu `lumos.iso` (repo kökü, VM'e bağlanır)
- **Test**: OOBE akışı, kalıcılık, cihaz-yok ekranı, CHS yolu — 7 senaryo,
  marker başına PNG

### M3 — Uygulama katmanı + SDK + dolu ISO + Actions ✅
- **Global kart defteri** (`kernel/apps.c`): PC/telefon/TV/konsol aynı
  uygulama kayıtlarını paylaşır; mod = görünürlük maskesi
- **8+1 uygulama**: Ayarlar (tema kalıcı + OOBE sıfırlama), Dosyalar,
  Magaza, **Tarayıcı** (yerel `lumos://` sayfaları, adres yazımı),
  Medya, Oyunlar (**Pong** oynanabilir), Bluetooth (demo), Guc
  (yeniden başlat/kapat), AI (kapalı)
- **Dosya birleştirme**: `.txt`→görüntüleyici, `.png`→galeri,
  `.md`→tarayıcı, `.lapp`→Magaza
- **SDK**: `sdk/` — Android-benzeri yaşam döngüsü (onCreate/onInput/
  onDraw/onDestroy + Intent benzeri `lumos_open`) ve konsol oyun SDK'sı
  (game_init/tick/render); `tools/lapp.py` ile `.lapp` paketi;
  ayrı repo: **github.com/cnrcrm20-ctrl/LUMOS-SDK**
- **Dolu ISO**: `mkis0.py` gerçek ISO9660 (README/DOCS/GORSELLER/SDK +
  LUMOS.IMG), pycdlib doğrulamalı
- **Actions**: `ci.yml` (build + test + SDK testi + ISO doğrulama +
  ekran görüntüleri artifact), `live.yml` (QEMU + noVNC + cloudflared →
  canlı ekran linki, 720p'ye ölçeklenebilir)
- **Test**: 7 senaryo + uygulama turu (Ayarlar → Dosyalar → txt →
  Tarayıcı), FRAME olayları ile doğru kare yakalama

## Sıradakiler

### M2 (çekirdek) — Kesintiler ve giriş aygıtları
- IDT + PIC yeniden hizalama, exception'lar (koruma hatası raporlaması)
- PIT zamanlayıcı
- PS/2 klavye (IRQ1) ve fare (IRQ12) sürücüleri — şimdilik polling;
  IRQ/DMA yolu burada tamamlanacak
- USB xHCI + HID sınıfı tam sürücüsü (şu an erken boot self-test düzeyinde)

### TV — Yerleşik yapay zeka (varsayılan: KAPALI)
- TV modunda yerleşik yapay zeka asistanı — **yol haritası maddesi,
  varsayılan olarak kapalı** (AI Asistan kartı arayüzde "yakında - kapalı"
  olarak görünür); açılması M5+ kullanıcı ayarlarına bağlı olacak

### M3 — Bellek yönetimi
- BIOS bellek haritası (INT 15h E820) taraması
- Sayfalama (PML4), kernel heap (`kmalloc`/`kfree`), bölünmüş havuz
- Kullanıcı/supervisor sayfa ayrımı için temel

### M4 — Giriş katmanı + pencere sistemi (GUI çekirdeği)
- Girdi olayları için tek kaynak (klavye, fare, dokunmatik → ortak olay kuyruğu)
- Kompozitör: çift tampon, pencere (çizim listesi), basit pencereler
- Fare imleci, sürükle-bırak, odak yönetimi — ilk gerçek "masaüstü"

### M5 — Kullanıcı deneyimi
- Uygulama başlatıcı (tvOS/Windows tarzı ızgara), saat, bildirim alanı
- Ayarlar: çözünürlük, tema (açık/koyu), dil (TR/EN)
- Kapanma/yeniden başlatma akışı — kurtarma ekranı yok, temiz geçiş

### M6 — Dokunmatik destek
- USB (xHCI) + HID sınıfı sürücüsü; dokunmatik ekran olaylarını giriş
  katmanına aynı yoluyla enjeksiyon (M4'teki ortak olay kuyruğu)

### M7 — Dağıtım (Windows hedefi)
- UEFI + GPT'ye geçiş (BIOS/MBR M2-M6 boyunca desteklenir)
- Kurulum imajı, disk bölümlendirme sihirbazı, sürücü imzalama hattı
- Kapalı kaynak lisanslama altyapısı

### M8 — Uzun vadeli
- Çoklu çekirdek, dosya sistemi (LUMOS FS) + kalıcı depolama
- Ses (AC97/HDA), ağ, uygulama çalışma zamanı (sandbox'lı süreçler)

## Teknik notlar / riskler

- **Unicorn 2.x tuhaflıkları** (test altyapısı için): long mode'da `mov %ax,%ds`
  istisna atar → veri segmenti yeniden yüklenmiyor; `RFLAGS` yazımı no-op →
  test `EFLAGS` kullanıyor; `RIP`/`RAX` okuması bozuk → `EIP`/`EAX` + bellek
  işaretçileri. Donanım kodu gerçek makinede bu sınırlamalardan etkilenmez.
- BIOS yolu (VBE/INT 13h) dağıtım öncesi UEFI'ye taşınacak (M7).
