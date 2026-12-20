# LUMOS SDK

LUMOS için resmi uygulama ve oyun geliştirme SDK'sı. İki SDK var:

| SDK | Kime | Nerede |
|-----|------|--------|
| **Android-benzeri uygulama SDK** | PC / TV Box / Dokunmatik | `android/` |
| **Konsol oyun SDK'sı** | Oyun konsolu | `console/` |

İkisi de açık kaynak, telif size ait (GPL/AGPL **yok**).

## Neden Android'e benziyor?

Geçiş yapan geliştirici afallamasın diye uygulama SDK'sının yaşam döngüsü
birebir Android'e benzer:

```c
#include "lumos_sdk.h"

void onCreate(LumosApp *app)            /* ekran acildi       */
void onInput(LumosApp *app, LumosInput in)  /* tus/dokunma   */
void onDraw(LumosApp *app, LumosCanvas *c)  /* her kare ciz   */
void onDestroy(LumosApp *app)           /* uygulama kapandi   */
```

- `LumosInput` — Android `KeyEvent`/`MotionEvent` gibi: `LUMOS_KEY_ENTER`,
  `LUMOS_KEY_BACK`, `LUMOS_KEY_UP`... ok tuşları, Enter, Esc, harfler.
- `LumosCanvas` — `canvas_rect/text/bitmap` çağrıları, akrilik renkler
  (`0xAARRGGBB`) ve tema aksanı `lumos_accent(app)`.
- Dosya açma — Android `Intent` gibi: `lumos_open(app, "gorsel/logo.png")`
  → dosya kendi uygulamasında açılır (dosya birleştirme).

## Konsol oyun SDK'sı

Tamamen oyuna özel, sade:

```c
#include "lumos_game.h"

void game_init(LumosGame *g);
void game_tick(LumosGame *g, LumosPad pad, float dt);  /* mantik */
void game_render(LumosGame *g, LumosCanvas *c);        /* cizim  */
```

## Paketleme (.lapp)

Uygulamanız bir **`.lapp` dosyasıdır** (ZIP + manifest) — Android APK'nın
karşılığı:

```bash
python3 tools/lapp.py build uygulamam/ -o uygulamam.lapp
python3 tools/lapp.py info uygulamam.lapp
```

Manifest (`lumos-app.json`):

```json
{
  "name": "Uygulamam",
  "version": "1.0",
  "sdk": "android",
  "entry": "main.c"
}
```

`.lapp` dosyaları LUMOS'ta **Dosyalar** uygulaması üzerinden kendi türünde
açılır (dosya birleştirme: `.lapp` → Magaza/paket detayı, `.txt` →
görüntüleyici, `.png` → galeri, `.md` → tarayıcı).

## Derleme (geliştirme sırasında)

Örnekler herhangi bir modern C derleyicisiyle derlenir (CI'da doğrulanır):

```bash
# uygulama (android SDK):
gcc -I sdk/android -D LUMOS_HOST_MOCK sdk/android/ornek.c \
    sdk/android/lumos_sdk_host.c -o ornek
# oyun (konsol SDK):
gcc -I sdk/console -D LUMOS_HOST_MOCK sdk/console/ornek_pong.c \
    sdk/console/lumos_game_host.c -o ornek_pong
```

`LUMOS_HOST_MOCK` başlığı, SDK'yı kendi makinenizde penceresiz test
etmenizi sağlar; LUMOS üzerinde mock yoktur, API aynıdır.

## LUMOS'ta çalıştırma

1. `.lapp` dosyanızı USB/disc üzerinden LUMOS'a kopyalayın (ISO'daki
   `GORSHELLER/` ve `SDK/` klasörleri gibi ISO9660 dosyaları olarak).
2. **Dosyalar** → paketiniz → **Magaza** detay ekranı.
3. **Oyunlar** konsol modunda oynanır.

Yol haritası (M4+) gerçek yükleyici: `.lapp` içindeki kaynak kod, cihaz
üzerinde derlenecek. Şu an SDK örnekleri kaynak olarak dağıtılır; paket
biçimi ve araçlar hazırdır.
