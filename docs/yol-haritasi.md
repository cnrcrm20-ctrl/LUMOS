# LUMOS Yol Haritası

İlke: **son kullanıcı** hedef. Terminal, konsol ve geliştirici ekranları yok.
Dağıtılabilir (Windows gibi), 64-bit, fare + klavye + dokunmatik girişli.

## Tamamlananlar

### M1 — Temel: boot + açılış ekranı ✅
- Kendi bootloader'ı (GRUB yok): stage1 → stage2 → VBE → long mode
- 64-bit çekirdek, framebuffer üzerinde tüketiciye yönelik splash
  (degrade, orb logo, antialias'lı wordmark, animasyonlu ilerleme çubuğu)
- QEMU gerektirmeyen tam-zincir test (Unicorn emülasyon + PNG çıktısı)

## Sıradakiler

### M2 — Kesintiler ve giriş aygıtları
- IDT + PIC yeniden hizalama, exception'lar (koruma hatası raporlaması)
- PIT zamanlayıcı
- PS/2 klavye (IRQ1) ve fare (IRQ12) sürücüleri — ilk tuş/gösterge simülasyonu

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
