LUMOS - Sifirdan yazilmis isletim sistemi
=========================================

Bu ISO, kendi bootloader'i ve cekirdegi sifirdan yazilmis bir
isletim sistemini icerir. GRUB yok, terminal yok, gelistirici
ekrani yok: son kullanicima yonelik acilis akisi (OOBE) var.

Ne yapabilirsiniz
-----------------
  * Ilk acilista cihaz modu secimi: Masaustu (PC), Dokunmatik,
    TV Box, Konsol. Tercih kalici olarak CMOS'a yazilir.
  * Masaustu: 8 uygulama karti (Ayarlar, Dosyalar, Magaza,
    Tarayici, Medya, Oyunlar, Bluetooth, Guc).
  * Tarayici: yerel sayfalar (lumos://ana, lumos://hakkinda,
    lumos://yardim, lumos://sdk, lumos://surum).
  * Dosyalar: dosya birlestirme - .txt kendi goruntuleyicisinde,
    .png galeride, .md tarayicida, .lapp Magaza'da acilir.
  * Ayarlar: tema rengi (mavi/yesil/mor) kalici; OOBE sifirlama.
  * Oyunlar: Pong oynanabilir (konsol SDK ornegi).

Klasorler
---------
  README.TXT      bu dosya
  KULLANIM.TXT    kisayollar ve ipuclari
  HARITA.TXT      yol haritasi / surum notlari
  SDK/            gelistirici SDK'si (Android benzeri + konsol)
  GORSELLER/      ekran goruntuleri
  LUMOS.IMG       sistem imaji (El Torito boot)

Gelistirme
----------
  https://github.com/cnrcrm20-ctrl/LUMOS
  https://github.com/cnrcrm20-ctrl/LUMOS-SDK

Kapali kaynak. Telif hakki saklidir. GPL/AGPL kullanilmaz.
