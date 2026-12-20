#pragma once
#include <stdint.h>
#include "fb.h"

/* LUMOS uygulama katmani
   - Tek kayit defteri: her uygulama hangi modlarda gorunur (global tanima)
   - Dosya birlestirme: .txt/.md/.png/.lapp -> acacak uygulama
   - Her uygulama gercek islevli bir ekran (Esc ile shell'e donus) */

typedef enum {
    APP_SETTINGS = 0,
    APP_FILES,
    APP_STORE,
    APP_BROWSER,
    APP_MEDIA,
    APP_GAMES,
    APP_BLUETOOTH,
    APP_POWER,
    APP_AI,
    APP_COUNT
} app_id_t;

/* Mod maskeleri — OOBE'de secilen cihaz sinifi */
#define M_DESKTOP  (1u << 0)
#define M_TOUCH    (1u << 1)
#define M_TV       (1u << 2)
#define M_CONSOLE  (1u << 3)
#define M_ALL      0x0F

typedef struct app_def {
    app_id_t id;
    const char *label;
    const char *sub;
    const image_t *icon;     /* NULL = ikon yok (AI parildisi) */
    uint8_t modes;           /* hangi modlarda gorunur */
    const char *opens;       /* dosya uzantilari: ".txt,.md" (NULL = acmaz) */
    const char *sdk;         /* "android-like" | "console" | NULL */
} app_def_t;

const app_def_t *app_def(app_id_t id);
int app_visible(app_id_t id, uint8_t mode);
app_id_t app_for_file(const char *path);      /* dosya birlestirme */
void app_open_file(const char *path);         /* dosyayi kendi uygulamasinda ac */
void app_launch(app_id_t id);                 /* uygulama ekranini calistir */

/* Tema aksani (Ayarlar'da secilir; shell + OOBE kullanir) */
extern uint32_t g_accent;
void theme_apply(int idx);                    /* 0=mavi 1=yesil 2=mor */
