/* LUMOS Android-benzeri uygulama SDK'si — baslik.
 * Yasam dongusu birebir Android'dir: onCreate/onInput/onDraw/onDestroy.
 * LUMOS_HOST_MOCK tanimliyken host'ta derlenir (mock pencere yok, sadece
 * derleme dogrulamasi + basit birim testi).
 */
#ifndef LUMOS_SDK_H
#define LUMOS_SDK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------- girdi */
enum {
    LUMOS_KEY_BACK    = 27,
    LUMOS_KEY_ENTER   = 13,
    LUMOS_KEY_SPACE   = 32,
    LUMOS_KEY_UP      = 0x101,
    LUMOS_KEY_DOWN    = 0x102,
    LUMOS_KEY_LEFT    = 0x103,
    LUMOS_KEY_RIGHT   = 0x104,
};

typedef struct {
    int key;        /* LUMOS_KEY_* veya ASCII; 0 = birakma olayi */
    int down;       /* 1 basildi, 0 birakildi */
    int x, y;       /* dokunmatik koordinat (fare/dokunma), yoksa -1 */
} LumosInput;

/* ------------------------------------------------------------- cizim */
typedef struct LumosCanvas LumosCanvas;

void lumos_rect(LumosCanvas *c, int x, int y, int w, int h, uint32_t argb);
void lumos_text(LumosCanvas *c, const char *s, int x, int y, int scale,
                uint32_t argb);
void lumos_text_center(LumosCanvas *c, const char *s, int cx, int y,
                       int scale, uint32_t argb);

/* ------------------------------------------------------------- uygulama */
typedef struct LumosApp {
    const char *name;       /* uygulama adi (manifest'ten) */
    int width, height;      /* canvas boyutu */
    void *state;            /* onCreate'de malloc edilir, onDestroy'da free */
} LumosApp;

uint32_t lumos_accent(const LumosApp *app);        /* aktif tema rengi */
void lumos_open(LumosApp *app, const char *path);  /* Intent benzeri:
                                                      dosya kendi
                                                      uygulamasinda acilir */
void lumos_toast(LumosApp *app, const char *msg);  /* kisa bildirim */

/* Uygulamanin uyguladigi fonksiyonlar (kullanicinin yazdigi): */
void onCreate(LumosApp *app);
void onInput(LumosApp *app, LumosInput in);
void onDraw(LumosApp *app, LumosCanvas *c);
void onDestroy(LumosApp *app);

#ifdef __cplusplus
}
#endif

#endif /* LUMOS_SDK_H */
