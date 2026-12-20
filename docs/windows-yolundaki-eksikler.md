# LUMOS → "Gerçek bir Windows" için eksikler

Bu belge, bugünkü durumdan (M1) tam işlevsel, son kullanıcıya yönelik bir masaüstü
işletim sistemine kadar **eksik olan her şeyi** faz faz listeler.
Her madde: **ne**, **neden gerekli**, **boyut** (S=günler, M=haftalar, L=aylar,
XL=çok aylar) ve bağlantılı yol haritası maddesi.

---

## Bugün ne var (M1 ✅)

- Kendi bootloader'ı: stage1 → stage2 → VBE → 64-bit long mode
- Çekirdek framebuffer üzerinde açılış ekranı (degrade, orb logo, wordmark,
  animasyonlu ilerleme çubuğu) — terminal yok ✅
- Test: Unicorn tabanlı tam-zincir boot testi (QEMU gerekmeden) + PNG doğrulama
- Bellek: 4 GiB identity sayfalama (sabit), boot_info sözleşmesi

**Özetle: ekran açılıyor, geri kalan her şey eksik.**

---

## Faz A — Çalışır çekirdek (önce bunlar, her şeyin temeli)

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| A1 | **IDT + exception'lar** (#PF, #GP, #UD, double-fault) | Hata olunca sessiz çökme yerine kurtarma ekranı/rapor; debug'un temeli | M |
| A2 | **PIC 8259 remap + IRQ yönlendirme** (veya APIC) | Kesintisiz hiçbir aygıt (klavye, fare, timer) çalışmaz | S |
| A3 | **PIT/HPET zamanlayıcı + RTC saati** | Zamanlama, animasyon, gecikme, dosya zaman damgası | S |
| A4 | **Bellek haritası taraması (E820) + PMM** | 12GB makinede RAM'in tamamını yönetmek; sayfa ayırma/bırakma | M |
| A5 | **Kernel heap (kmalloc/kfree)** | Dinamik yapılar (pencereler, süreçler, tamponlar) | M |
| A6 | **VMM: çoklu bölge sayfalama, koruma bitleri** | Write-protect, kullanıcı/kernel ayrımı (Faz E'nin ön koşulu) | L |
| A7 | **Kernel panic + log sistemi (ring buffer, serial)** | Çöküşleri görmek; üretimde teşhis | S |
| A8 | **SMP: 2+ çekirdek, per-CPU veri, IPI** | 12GB VM'de 4 çekirdek boşa gitmesin; paralel çizim/IO | XL |

## Faz B — Giriş (klavye, fare, dokunmatik)

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| B1 | **PS/2 klavye sürücüsü (IRQ1)** | İlk gerçek kullanıcı girdisi; tuş basınca bir şey olması | S |
| B2 | **PS/2 fare sürücüsü (IRQ12)** | İmleç, tıklama, sürükleme — GUI'nin kalbi | S |
| B3 | **Giriş olay kuyruğu** (tek kaynak: klavye/fare/touch → olay) | Pencerelerin girdiyi tek yerden alması (M4'ün ön koşulu) | M |
| B4 | **Tuş haritası + Türkçe klavye** (ş ğ ı İ ö ü ç, dead keys) | Gerçek kullanıcı TR klavyeyle yazabilmeli; unicode | M |
| B5 | **USB yığını: xHCI + HID** | Modern VM/PC'de klavye/fare USB'dir; PS/2 her yerde yok | L |
| B6 | **Dokunmatik (HID multitouch)** | Dokunmatik hedef (M6) | M |
| B7 | **Fare imleç yönetimi**: imleç çizimi, gecikmesiz takip, tıklama eşikleri | "Hissiyat" — Windows'taki akıcılık | M |

## Faz C — GUI (Windows'u Windows yapan katman)

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| C1 | **Çift tampon + compositor** | Tearing'siz çizim; her kareyi sunucu toplar | M |
| C2 | **Pencere yönetimi**: z-order, odak, ikonlaştırma, taşıma/boyutlandırma | Penceresiz masaüstü olmaz | L |
| C3 | **Widget toolkit**: buton, menü, liste, kaydırma, metin kutusu, sağ tık menüsü | Uygulama yazmak için ortak bileşenler | L |
| C4 | **Masaüstü ortamı**: görev çubuğu, başlat menüsü (ızgara), sistem tepsisi, saat | İlk "açılır gibi" his | L |
| C5 | **TrueType font motoru** (FreeType benzeri: glyph outline, antialias, hinting) | 8x8 bitmap ile "ürün" görünmez; metin her yerde | L |
| C6 | **Tema/renk + koyu/açık mod + DPI ölçekleme** | Görsel tutarlılık | M |
| C7 | **Animasyonlar**: pencere açılış/kapanış, geçişler, sürükleme gölgesi | Windows/tvOS hissi | M |
| C8 | **Dosya görüntüleyici, resim görüntüleyici, ayarlar uygulaması** | İlk gerçek uygulamalar | L |
| C9 | **Görev yöneticisi / kaynak izleyici** | Kullanıcı "ne oluyor" görebilmeli | M |

## Faz D — Disk, dosya sistemi, kalıcılık

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| D1 | **PCI taraması + aygıt modeli** | Disk/ses/ağ aygıtlarını bulmanın tek yolu | M |
| D2 | **Disk sürücüsü: AHCI veya virtio-blk** | Diski okumak/yazmak (VM'de virtio-blk en kolay) | L |
| D3 | **Bölümleme: GPT/MBR okuma** | Diski düzenli kullanmak | S |
| D4 | **VFS katmanı** (aç/kapat/oku/yaz/dizin) | Uygulamalar dosyayı diskten değil VFS'ten tanır | M |
| D5 | **Dosya sistemi: FAT32 (kurulum/boot) + LUMOS FS (kalıcı, journal'lı)** | Dosyalar kaybolmasın; çöküşte tutarlılık | XL |
| D6 | **Dosya yöneticisi (GUI)** | Kullanıcının dosyaları görmesi | L |
| D7 | **Swap/paging + bellek sıkıştırma** | 12GB'da çok uygulama | L |

## Faz E — Süreçler, kullanıcı modu, uygulamalar

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| E1 | **Zamanlayıcı (preemptive scheduler)** | Görevler arası geçiş, "her şey donmuyor" | L |
| E2 | **Süreç (PCB) + fork/exec/exit** | Uygulamaların birbirinden bağımsız olması | L |
| E3 | **Ring3 kullanıcı modu + korumalı sayfalar** | Kötü uygulama çekirdeği çökiremesin | L |
| E4 | **syscall arayüzü (syscall/sysret) + ABI** | Uygulama ↔ OS sözleşmesi | M |
| E5 | **ELF yükleyici + süreç adres alanı** | Diskten program çalıştırma | M |
| E6 | **IPC**: pipe, mesaj kutusu, paylaşılan bellek | Uygulamalar konuşsun | L |
| E7 | **Uygulama paket biçimi + kurulumu** | Windows'taki "program kur" akışı | M |

## Faz F — Ürünleştirme (dağıtım)

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| F1 | **UEFI + GOP'ye geçiş** (BIOS yanında) | Modern makine/VM'lerde standart önyükleme | XL |
| F2 | **Kurulum programı**: disk bölümleme sihirbazı, dosya kopyalama, önyükleyici yazma | "İlk açılışta" gerçek kurulum akışı | L |
| F3 | **Sürücü modeli**: yüklenbilir sürücü (.sys benzeri), hot-plug | Donanım çeşitliliği | XL |
| F4 | **ACPI**: güç butonu, kapanma/yeniden başlatma, uyku | Makineyi düzgün kapatmak | L |
| F5 | **Otomatik güncelleme + geri alma** | Sürüm yönetimi | L |
| F6 | **Kurtarma ortamı** (hata durumunda tamir) | Windows'un F8/Diagnostic ekranı karşılığı | M |

## Faz G — Ağ, ses, güvenlik (Windows'un "tam" olması için)

| # | Eksik | Neden | Boyut |
|---|-------|-------|-------|
| G1 | **Ethernet sürücüsü (virtio-net/e1000) + TCP/IP yığını** (Ethernet→IP→TCP/UDP→DNS→DHCP) | İnternet olmadan modern OS olmaz | XL |
| G2 | **Soket API + tarayıcı** (HTML/CSS render) | Gerçek internet deneyimi | XL² |
| G3 | **Ses: AC97/HDA + mikser + PCM** | Ses çıkışı, bildirim sesleri | L |
| G4 | **Kullanıcı hesapları + oturum açma + parola** | Çok kullanıcı, oturum kilidi (Win+L) | M |
| G5 | **Dosya izinleri + UAC benzeri onay** | Güvenlik modeli | L |
| G6 | **Secure Boot / imzalama hattı + şifreleme (BitLocker karşılığı)** | Dağıtım güvenilirliği | XL |

---

## "Windows hissi" için görünür detaylar (çoğu C fazında)

- Görev çubuğu: saat, sistem tepsisi, pencere önizlemeleri
- Başlat menüsü: arama kutusu, sabitlenmiş uygulamalar, "kapat" akışı
- Sağ tık menüleri her yerde, klavye kısayolları (Alt+Tab, Win+D karşılığı)
- Pencere başlığı çift tıkla ikonla/küçült, kenardan boyutlandırma
- Sürükle-bırak dosya, geri dönüşüm kutusu
- Türkçe arayüz tam yerelleştirme (tarih/saat biçimleri, para birimi)
- Açıp/kapanış animasyonları, hover efektleri, gölgeler — **detaylar hissi yaratır**

---

## 12GB VM'de test rehberi

Bu depoda derlediğin `build/lumos.img`'i VM içinde QEMU ile çalıştır:

```bash
# VM'e qemu kur (Debian/Ubuntu):
sudo apt update && sudo apt install -y qemu-system-x86 qemu-utils

# İmajı kopyala ve çalıştır (KVM varsa çok hızlı):
qemu-system-x86_64 -m 2G -smp 4 \
  -drive format=raw,file=lumos.img \
  -boot c -vga std

# İstersen diski kalıcı yap (ileride dosya sistemi testi için):
qemu-img create -f qcow2 lumos-disk.qcow2 20G
qemu-system-x86_64 -m 4G -smp 4 \
  -drive format=raw,file=lumos.img \
  -drive file=lumos-disk.qcow2,if=virtio \
  -boot c
```

Not: Şu anki görüntü yalnızca açılış ekranı — `LUMOS_READY` sonrası ekran donar
(geçici). `make test` bu davranışın PNG kanıtı.

---

## Önerilen sıralama (tek kişi / küçük ekip)

1. **A2+A3+A1+A7** (kesinti, zaman, hata) — "her şeyin" temeli, ~1-2 hafta
2. **A4+A5** (bellek) — heap olmadan GUI imkânsız
3. **B1+B2+B3** (klavye/fare) — ilk gerçek etkileşim
4. **C1+C2+C3** (compositor + pencere + widget) — masaüstü doğar
5. **D1+D2+D4+D5** (disk + dosya sistemi) — kalıcılık
6. **C4+C5** (görev çubuğu + TrueType) — "Windows" görünümü
7. **E1-E5** (süreç + kullanıcı modu) — uygulama çağı
8. **F1+F2** (UEFI + kurulum) — dağıtım

**Tahmini gerçekçi tablo:** yukarıdaki sıralama tek bir yazılımcıyla
12-24 ay ölçeğindedir; Windows seviyesi (G fazı, sürücü ekosistemi, uygulama
uyumluluğu) ayrı bir ölçek — hedef "Windows'un muadili" değil, **kendi
ekosistemi olan kendi OS'unuz** olmalı.
