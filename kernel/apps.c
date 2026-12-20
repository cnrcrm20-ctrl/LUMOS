/* LUMOS uygulama katmani — tek kayit defteri +8+1 gercek uygulama ekrani.
   Tum modlar (PC/dokunmatik/TV/konsol) ayni defteri paylasir; her uygulama
   hangi modlarda gorunur, hangi dosyalari acar bilgisini kendi tanimlar.
   Android benzeri yasam dongusu: launch -> ekran -> Esc -> shell'e donus. */
#include "apps.h"
#include "kbd.h"
#include "settings.h"
#include "assets.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

extern fb_t g_fb;
extern void e9_puts(const char *s);
extern void delay_loops(int n);

uint32_t g_accent = 0x004F8CFF;

static const uint32_t theme_colors[3] = {
    0x004F8CFF,   /* mavi  */
    0x002FD08A,   /* yesil */
    0x009B6BFF,   /* mor   */
};
static const char *theme_names[3] = { "Mavi", "Yeşil", "Mor" };

void theme_apply(int idx)
{
    if (idx >= 0 && idx < 3)
        g_accent = theme_colors[idx];
}

/* ------------------------------------------------------------- yardimcilar */
static void evt(const char *name)
{
    e9_puts("LUMOS_EVT:APP:");
    e9_puts(name);
    e9_puts("\n");
}

static void a_bg(fb_t *f)
{
    fb_bg(f);                       /* gradyan + yumuşak halolar */
}

/* yuvarlak köşeli seçim/çerçeve yardımcısı (radius otomatik) */
static void out_r(fb_t *f, int x, int y, int w, int h, int t,
                  uint32_t color, uint32_t alpha)
{
    int r = (w < h ? w : h) / 8;
    if (r > 18) r = 18;
    if (r < 4) r = 4;
    fb_round_outline(f, x, y, w, h, r, t, color, alpha);
}

static void a_head(fb_t *f, const char *title)
{
    /* düz dolu bar yok: başlık doğrudan zeminde, altta ince vurgu çizgisi */
    fb_text_at(f, title, 36, 24, 3, 0x00FFFFFF);
    fb_round_rect(f, 36, 66, 56, 4, 2, g_accent, 255);
    fb_text_at(f, "Esc: geri", (int)f->w - 152, 32, 1, 0x005D6B84);
}

static int wait_key(void)
{
    int k;
    while (!(k = kbd_poll()))
        delay_loops(6000);
    return k;
}

static void put_status(fb_t *f, const char *s)
{
    fb_text_centered(f, s, (int)f->w / 2, (int)f->h - 70, 2, 0x002FD08A);
}

static int streq(const char *a, const char *b)
{
    while (*a && *b && *a == *b) { a++; b++; }
    return *a == *b;
}

static void copy_str(char *dst, const char *src, int max)
{
    int n = 0;
    while (src[n] && n < max - 1) { dst[n] = src[n]; n++; }
    dst[n] = 0;
}

static void append_str(char *dst, const char *src, int max)
{
    int n = 0;
    while (dst[n]) n++;
    while (src[n] && n < max - 1) { dst[n] = src[n]; n++; }
    dst[n] = 0;
}

/* --------------------------------------------------------------- defter */
static const image_t img_settings = { icon_settings, ICON_SETTINGS_W,
                                      ICON_SETTINGS_H };
static const image_t img_files    = { icon_files, ICON_FILES_W, ICON_FILES_H };
static const image_t img_store    = { icon_store, ICON_STORE_W, ICON_STORE_H };
static const image_t img_browser  = { icon_browser, ICON_BROWSER_W,
                                      ICON_BROWSER_H };
static const image_t img_media    = { icon_media, ICON_MEDIA_W, ICON_MEDIA_H };
static const image_t img_games    = { icon_games, ICON_GAMES_W, ICON_GAMES_H };
static const image_t img_bt       = { icon_bluetooth, ICON_BLUETOOTH_W,
                                      ICON_BLUETOOTH_H };
static const image_t img_power    = { icon_power, ICON_POWER_W, ICON_POWER_H };
static const image_t img_logo     = { lumos_logo, LUMOS_LOGO_W, LUMOS_LOGO_H };

static const app_def_t defs[APP_COUNT] = {
    { APP_SETTINGS, "Ayarlar",   "Tema ve sistem",          &img_settings,
      M_DESKTOP | M_TOUCH, NULL, "android-like" },
    { APP_FILES,    "Dosyalar",  "Dosyaları aç",            &img_files,
      M_DESKTOP | M_TOUCH, ".txt,.md,.png,.lapp", "android-like" },
    { APP_STORE,    "Mağaza",    "Uygulamalar",             &img_store,
      M_ALL, NULL, "android-like" },
    { APP_BROWSER,  "Tarayıcı",  "İnternet + yerel sayfalar",&img_browser,
      M_DESKTOP | M_TOUCH | M_TV, ".md", "android-like" },
    { APP_MEDIA,    "Medya",     "Galeri",                  &img_media,
      M_DESKTOP | M_TOUCH | M_TV, ".png", "android-like" },
    { APP_GAMES,    "Oyunlar",   "Kütüphane",               &img_games,
      M_DESKTOP | M_TOUCH | M_CONSOLE, NULL, "console" },
    { APP_BLUETOOTH,"Bluetooth", "Bağlantılar",             &img_bt,
      M_DESKTOP | M_TOUCH, NULL, "android-like" },
    { APP_POWER,    "Güç",       "Kapat / yeniden başlat",  &img_power,
      M_ALL, NULL, NULL },
    { APP_AI,       "AI Asistan","yakında - kapalı",        NULL,
      M_TV, NULL, NULL },
};

static const char *evnames[APP_COUNT] = {
    "SETTINGS", "FILES", "STORE", "BROWSER", "MEDIA",
    "GAMES", "BLUETOOTH", "POWER", "AI"
};

const app_def_t *app_def(app_id_t id)
{
    if (id < 0 || id >= APP_COUNT)
        return 0;
    return &defs[id];
}

int app_visible(app_id_t id, uint8_t mode)
{
    if (id < 0 || id >= APP_COUNT)
        return 0;
    return (defs[id].modes >> mode) & 1;
}

/* -------------------------------------------------- dosya birlestirme */
static const char *ext_of(const char *path)
{
    const char *dot = 0;
    for (const char *p = path; *p; p++)
        if (*p == '.')
            dot = p;
    return dot;
}

app_id_t app_for_file(const char *path)
{
    const char *e = ext_of(path);
    if (!e)
        return APP_FILES;
    if (streq(e, ".txt"))  return APP_FILES;    /* metin goruntuleyici */
    if (streq(e, ".md"))   return APP_BROWSER;  /* yerel sayfa olarak  */
    if (streq(e, ".png"))  return APP_MEDIA;    /* gorsel goruntuleyici */
    if (streq(e, ".lapp")) return APP_STORE;    /* paket detayi        */
    return APP_FILES;
}

/* ------------------------------------------------------- ileri bildirimler */
static void view_text(fb_t *f, const char *title, const char *body);
static void view_image(fb_t *f, const char *title, const image_t *im);
static void browser_jump(fb_t *f, const char *url);
static void store_detail_pong(fb_t *f);

/* ================================================================ EKRANLAR */

/* ------------------------------------------------------------ Ayarlar */
static void scr_settings(fb_t *f)
{
    int row = 0, theme = settings_theme_load();
    char status[64];
    status[0] = 0;
    if (theme < 0)
        theme = 0;

    static const char *mod_names[4] = {
        "Masaüstü", "Dokunmatik", "TV Box", "Konsol" };

    for (;;) {
        a_bg(f);
        a_head(f, "Ayarlar");

        char r0[56];
        copy_str(r0, "Tema rengi:  ", sizeof r0);
        append_str(r0, theme_names[theme], sizeof r0);

        const char *rows[4];
        rows[0] = r0;
        rows[1] = "Cihaz modu (OOBE ile seçilir)";
        rows[2] = "OOBE'yi sıfırla - yeniden başlatta tekrar sor";
        rows[3] = "Sürüm: LUMOS 0.3 - SDK: github.com/.../LUMOS-SDK";

        uint8_t m = 0;
        int has = settings_load(&m);

        for (int i = 0; i < 4; i++) {
            int y = 130 + i * 74;
            int sel = (i == row);
            fb_round_rect(f, 60, y, (int)f->w - 120, 58, 12,
                          sel ? 0x001A2338 : 0x00121728, 235);
            out_r(f, 60, y, (int)f->w - 120, 58, sel ? 2 : 1,
                            sel ? g_accent : 0x00FFFFFF, sel ? 230 : 30);
            fb_text_at(f, rows[i], 84, y + 22, 2,
                       sel ? 0x00FFFFFF : 0x00B9C4DA);
            if (i == 0 && sel)
                fb_text_at(f, "<  >", (int)f->w - 160, y + 22, 2, g_accent);
            if (i == 1)
                fb_text_at(f, has && m < 4 ? mod_names[m] : "?",
                           (int)f->w - 260, y + 22, 2, 0x009FC1FF);
        }

        if (status[0])
            put_status(f, status);
        fb_text_centered(f,
            "Oklar: seç  |  Sol/Sağ: temayı değiştir  |  Enter: uygula",
            (int)f->w / 2, (int)f->h - 40, 1, 0x005D6B84);

        evt("FRAME:SETTINGS");
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_UP)   { row = (row + 3) % 4; status[0] = 0; }
        if (k == KEY_DOWN) { row = (row + 1) % 4; status[0] = 0; }
        if (row == 0 && (k == KEY_LEFT || k == KEY_RIGHT)) {
            theme = (theme + (k == KEY_RIGHT ? 1 : 2)) % 3;
            theme_apply(theme);
            settings_theme_save((uint8_t)theme);
            copy_str(status, "Tema kaydedildi: ", sizeof status);
            append_str(status, theme_names[theme], sizeof status);
        }
        if (k == '\r') {
            if (row == 0) {
                theme_apply(theme);
                settings_theme_save((uint8_t)theme);
                copy_str(status, "Tema kaydedildi", sizeof status);
            } else if (row == 2) {
                settings_factory_reset();
                copy_str(status, "Sıfırlandı - yeniden başlatta OOBE",
                         sizeof status);
            } else if (row == 3) {
                copy_str(status, "SDK: github.com/cnrcrm20-ctrl/LUMOS-SDK",
                         sizeof status);
            }
        }
    }
}

/* ---------------------------------------------------- metin goruntuleyici */
static void view_text(fb_t *f, const char *title, const char *body)
{
    int scroll = 0;
    for (;;) {
        a_bg(f);
        a_head(f, title);

        int line = 0, shown = 0;
        const char *p = body;
        char ln[110];
        int n = 0;
        int per_page = ((int)f->h - 150) / 22;
        for (;;) {
            char c = *p;
            if (c == 0 || c == '\n') {
                ln[n] = 0;
                if (line >= scroll && shown < per_page) {
                    fb_text_at(f, ln, 40, 104 + shown * 22, 2, 0x00D7DEEC);
                    shown++;
                }
                line++;
                n = 0;
                if (c == 0)
                    break;
                p++;
                continue;
            }
            if (n < 108)
                ln[n++] = c;
            p++;
        }

        char foot[72];
        copy_str(foot, "kaydır: yukarı/aşağı  |  Esc: geri  |  satır ",
                 sizeof foot);
        {
            char num[8];
            num[0] = '0' + (scroll / 100) % 10;
            num[1] = '0' + (scroll / 10) % 10;
            num[2] = '0' + scroll % 10;
            num[3] = 0;
            append_str(foot, num, sizeof foot);
        }
        fb_text_at(f, foot, 40, (int)f->h - 40, 1, 0x005D6B84);

        evt("FRAME:VIEWER");
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_UP)   scroll = scroll > 0 ? scroll - 1 : 0;
        if (k == KEY_DOWN) scroll++;
    }
}

/* -------------------------------------------------- gorsel goruntuleyici */
static void view_image(fb_t *f, const char *title, const image_t *im)
{
    for (;;) {
        a_bg(f);
        a_head(f, title);
        fb_image_centered(f, im, (int)f->w / 2, (int)f->h / 2 - 20);
        fb_text_centered(f, "Esc: geri", (int)f->w / 2, (int)f->h - 50, 1,
                         0x005D6B84);
        int k = wait_key();
        if (k == 27 || k == '\r')
            return;
    }
}

/* -------------------------------------------------------------- Dosyalar */
typedef struct {
    const char *path;
    const char *desc;
} vfile_t;

static const vfile_t vfs[] = {
    { "oku/beni.txt",           "LUMOS'a hos geldiniz" },
    { "oku/hızlı-başlangıç.txt","Geliştirici hızlı başlangıç" },
    { "belgeler/tanitim.md",    "Sistem tanıtımı (sayfa açar)" },
    { "gorsel/logo.png",        "LUMOS logosu" },
    { "gorsel/ayarlar.png",     "Ayarlar ikonu" },
    { "uygulama/pong.lapp",     "Pong oyunu (paket)" },
};
#define NVFS ((int)(sizeof vfs / sizeof vfs[0]))

static const char *txt_body(int idx)
{
    if (idx == 0)
        return "LUMOS'a hos geldiniz!\n"
               "\n"
               "Bu, kendi bootloader'ı ve çekirdeği sıfırdan yazılmış bir\n"
               "işletim sistemi. Terminal yok, geliştirici ekranı yok:\n"
               "son kullanıcıya yönelik açılış akışı var.\n"
               "\n"
               "Simdi bakabilirsiniz:\n"
               " - Masaüstü: ikonlara ok tuşlarıyla gidin, Enter ile açın\n"
               " - Ayarlar: tema rengini değiştirin (kalıcı)\n"
               " - Tarayıcı: adres çubuğuna lumos://ana yazın\n"
               " - Oyunlar: Pong oynayın (ok tuşları + Enter)\n"
               "\n"
               "Geliştiriciler için SDK:\n"
               "github.com/cnrcrm20-ctrl/LUMOS-SDK\n";
    if (idx == 1)
        return "LUMOS SDK - Hızlı Başlangıç\n"
               "\n"
               "1) SDK'yi indirin:\n"
               "   git clone https://github.com/cnrcrm20-ctrl/LUMOS-SDK\n"
               "\n"
               "2) Uygulamanızı yazın (Android benzeri yaşam döngüsü):\n"
               "   #include \"lumos_sdk.h\"\n"
               "   onCreate(LumosApp*)\n"
               "   onInput(LumosApp*, LumosInput)\n"
               "   onDraw(LumosApp*, LumosCanvas*)\n"
               "\n"
               "3) Paketleyin:\n"
               "   python3 tools/lapp.py build uyg/ -o uyg.lapp\n"
               "\n"
               "4) Konsol oyunları için ayrı SDK:\n"
               "   sdk/console/README.md\n"
               "   game_init / game_tick / game_render\n"
               "\n"
               "Uygulamalar .lapp dosyasi olarak dagitilir; dosya\n"
               "birleştirme ile kendi uygulamasında açılır.\n";
    return "";
}

static void scr_files(fb_t *f)
{
    int sel = 0;
    for (;;) {
        a_bg(f);
        a_head(f, "Dosyalar");

        for (int i = 0; i < NVFS; i++) {
            int y = 104 + i * 66;
            int on = (i == sel);
            fb_round_rect(f, 48, y, (int)f->w - 96, 54, 10,
                          on ? 0x001A2338 : 0x00121728, 235);
            out_r(f, 48, y, (int)f->w - 96, 54, on ? 2 : 1,
                            on ? g_accent : 0x00FFFFFF, on ? 220 : 30);
            fb_text_at(f, vfs[i].path, 72, y + 10, 2,
                       on ? 0x00FFFFFF : 0x00D7DEEC);
            fb_text_at(f, vfs[i].desc, 72, y + 32, 1, 0x008A93A6);
            const app_def_t *d = app_def(app_for_file(vfs[i].path));
            if (d)
                fb_text_at(f, d->label, (int)f->w - 230, y + 20, 1,
                           0x009FC1FF);
        }
        fb_text_centered(f,
            "Enter: dosyayı kendi uygulamasında aç  |  Esc: geri",
            (int)f->w / 2, (int)f->h - 44, 1, 0x005D6B84);

        evt("FRAME:FILES");
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_UP)   sel = sel > 0 ? sel - 1 : NVFS - 1;
        if (k == KEY_DOWN) sel = (sel + 1) % NVFS;
        if (k == '\r') {
            const char *path = vfs[sel].path;
            const char *e = ext_of(path);
            evt("OPEN_FILE");
            if (e && streq(e, ".txt")) {
                view_text(f, path, txt_body(sel));
            } else if (e && streq(e, ".md")) {
                browser_jump(f, "lumos://hakkinda");
            } else if (e && streq(e, ".png")) {
                if (sel == 3)
                    view_image(f, path, &img_logo);
                else
                    view_image(f, path, &img_settings);
            } else if (e && streq(e, ".lapp")) {
                store_detail_pong(f);
            }
        }
    }
}

/* --------------------------------------------------------------- Mağaza */
static void store_sdk_detail(fb_t *f)
{
    static const char *lines[] = {
        "Uygulama ve oyun geliştirmek için resmi SDK.",
        "",
        "Android benzeri (PC/Dokunmatik/TV):",
        "  onCreate / onInput / onDraw / onDestroy",
        "  Intent benzeri: lumos_open(\"dosya.png\")",
        "",
        "Konsol için özel oyun SDK'si:",
        "  game_init / game_tick(girdi, dt) / game_render",
        "",
        "İndirme:",
        "  git clone https://github.com/cnrcrm20-ctrl/LUMOS-SDK",
        "  python3 tools/lapp.py build ornek/ -o ornek.lapp",
        "",
        "Paketler .lapp uzantilidir; Dosyalar uygulamasi",
        "dosya birleştirme ile otomatik açar.",
    };
    for (;;) {
        a_bg(f);
        a_head(f, "LUMOS SDK");
        for (unsigned i = 0; i < sizeof lines / sizeof lines[0]; i++)
            fb_text_at(f, lines[i], 56, 110 + (int)i * 28, 2,
                       i >= 10 ? 0x009FC1FF : 0x00D7DEEC);
        fb_text_centered(f, "Esc: geri", (int)f->w / 2, (int)f->h - 44, 1,
                         0x005D6B84);
        int k = wait_key();
        if (k == 27 || k == '\r')
            return;
    }
}

static void store_detail_pong(fb_t *f)
{
    for (;;) {
        a_bg(f);
        a_head(f, "pong.lapp");
        fb_text_at(f, "Pong", 56, 130, 5, 0x00FFFFFF);
        fb_text_at(f, "Paket:    uygulama/pong.lapp", 56, 220, 2, 0x0093A1BD);
        fb_text_at(f, "Saglayici: LUMOS Sistem (kurulu)", 56, 260, 2,
                   0x0093A1BD);
        fb_text_at(f, "Tür:      oyun  |  SDK: console", 56, 300, 2,
                   0x0093A1BD);
        fb_text_at(f, "Oynatmak: Oyunlar > Pong", 56, 360, 2, 0x002FD08A);
        fb_text_centered(f, "Esc: geri", (int)f->w / 2, (int)f->h - 44, 1,
                         0x005D6B84);
        int k = wait_key();
        if (k == 27 || k == '\r')
            return;
    }
}

static void scr_store(fb_t *f)
{
    int sel = 0;
    typedef struct { const char *name; const char *state; } srow_t;
    static const srow_t rows[] = {
        { "Tarayıcı",       "Kurulu" },
        { "Pong",           "Kurulu" },
        { "AI Asistan",     "Kapalı - yol haritasında" },
        { "Ağ uygulamaları","Yakında (M4 ağ sürücüsü)" },
        { "LUMOS SDK",      "GitHub - geliştir" },
    };
    const int N = (int)(sizeof rows / sizeof rows[0]);
    for (;;) {
        a_bg(f);
        a_head(f, "Mağaza");
        for (int i = 0; i < N; i++) {
            int y = 104 + i * 74;
            int on = (i == sel);
            fb_round_rect(f, 48, y, (int)f->w - 96, 62, 12,
                          on ? 0x001A2338 : 0x00121728, 235);
            out_r(f, 48, y, (int)f->w - 96, 62, on ? 2 : 1,
                            on ? g_accent : 0x00FFFFFF, on ? 220 : 30);
            fb_text_at(f, rows[i].name, 72, y + 10, 2,
                       on ? 0x00FFFFFF : 0x00D7DEEC);
            fb_text_at(f, rows[i].state, 72, y + 38, 1,
                       (i == 2 || i == 3) ? 0x00FFC94F : 0x002FD08A);
        }
        fb_text_centered(f, "Enter: aç  |  Esc: geri", (int)f->w / 2,
                         (int)f->h - 44, 1, 0x005D6B84);
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_UP)   sel = sel > 0 ? sel - 1 : N - 1;
        if (k == KEY_DOWN) sel = (sel + 1) % N;
        if (k == '\r') {
            if (sel == 0)
                browser_jump(f, "lumos://ana");
            else if (sel == 1)
                store_detail_pong(f);
            else if (sel == 4)
                store_sdk_detail(f);
        }
    }
}

/* -------------------------------------------------------------- Tarayıcı */
typedef struct {
    const char *url;
    const char *title;
    const char *body;
} page_t;

static const page_t pages[] = {
    { "lumos://ana", "Ana Sayfa",
      "LUMOS Tarayıcı - yerel başlangıç sayfası\n"
      "\n"
      "Yerel sayfalar (adres çubuğuna yazın + Enter):\n"
      "  lumos://hakkinda   sistem hakkında\n"
      "  lumos://yardim     tuslar ve ipuclari\n"
      "  lumos://sdk        gelistirici SDK (GitHub)\n"
      "  lumos://surum      sürüm notları\n"
      "\n"
      "Hızlı: tuşlara 1-4 basın.\n"
      "\n"
      "Not: internet ağ sürücüsü M4'te gelecek; şimdi yalnızca\n"
      "yerel sayfalar çalışır." },
    { "lumos://hakkinda", "LUMOS Hakkında",
      "LUMOS - sıfırdan yazılmış işletim sistemi\n"
      "\n"
      "Kendi bootloader'ı (GRUB yok), kendi çekirdeği (C + asm),\n"
      "kendi grafik arayüzü var. Terminal ve geliştirici ekranı\n"
      "yok; son kullanıcıya yönelik açılış akışı var.\n"
      "\n"
      "Dört cihaz sınıfı desteklenir:\n"
      "  Masaüstü (PC), Dokunmatik (tablet), TV Box, Konsol\n"
      "İlk açılışta OOBE hangi cihaz olduğunuzu sorar.\n"
      "\n"
      "Kapalı kaynak, telif hakkı saklıdır." },
    { "lumos://yardim", "Yardim",
      "Kısayollar\n"
      "\n"
      "  Ok tuşları      gezinme / seçim\n"
      "  Enter           aç / onayla\n"
      "  Esc             geri / kapat\n"
      "  Sol/Sağ         tarayıcı adresi, tema seçimi\n"
      "  1-4             tarayıcıda hızlı yer imi\n"
      "\n"
      "Ayarlar'da tema rengi değiştirebilirsiniz (kalıcı).\n"
      "OOBE'yi sıfırlamak için: Ayarlar > OOBE'yi sıfırla,\n"
      "ardından bilgisayarı başlatın." },
    { "lumos://sdk", "LUMOS SDK",
      "Geliştirici SDK'si\n"
      "\n"
      "  git clone https://github.com/cnrcrm20-ctrl/LUMOS-SDK\n"
      "\n"
      "İki SDK var:\n"
      "  - Android benzeri uygulama SDK (PC/TV/Dokunmatik)\n"
      "    onCreate / onInput / onDraw / onDestroy\n"
      "  - Konsol oyun SDK'si\n"
      "    game_init / game_tick / game_render\n"
      "\n"
      "Paketleme:\n"
      "  python3 tools/lapp.py build klasor/ -o x.lapp\n"
      "\n"
      "Uygulamalar .lapp dosyasidir; dosya birlestirme ile\n"
      "Dosyalar uygulaması onları kendi türünde açar." },
    { "lumos://surum", "Sürüm Notları",
      "LUMOS 0.3\n"
      "\n"
      "  + Uygulama katmanı: 8+1 uygulama, dosya birleştirme\n"
      "  + Tarayıcı (yerel sayfalar), Dosyalar, Ayarlar,\n"
      "    Mağaza, Galeri, Bluetooth, Güç, AI (kapalı)\n"
      "  + Pong oynanabilir (konsol/oyun SDK örneği)\n"
      "  + Tema rengi kalıcı (mavi/yeşil/mor)\n"
      "  + El Torito lumos.iso + belge/SDK dosyaları\n"
      "  + GitHub Actions CI + canlı noVNC testi\n"
      "\n"
      "Sıra: ağ sürücüsü (M4), pencere sistemi (M4),\n"
      "kullanıcı modu + gerçek yükleyici (M5)." },
    { "lumos://cevrimdisi", "Çevrimdışı",
      "Bu adreste çevrimiçi içerik yok.\n"
      "\n"
      "LUMOS şu an ağ sürücüsü olmadan çalışır; internet\n"
      "erişimi M4 yol haritasındadır.\n"
      "\n"
      "Yerel sayfalar için: lumos://ana" },
};

static const page_t *find_page(const char *url)
{
    for (unsigned i = 0; i < sizeof pages / sizeof pages[0]; i++)
        if (streq(pages[i].url, url))
            return &pages[i];
    return 0;
}

/* Tarayici: adres çubuğu + yerel sayfalar. start_url ile baslar. */
static void browser_run(fb_t *f, const char *start_url)
{
    char addr[48];
    int alen = 0;
    int scroll = 0;
    int tick = 0;
    addr[0] = 0;
    const page_t *cur = find_page(start_url);
    if (!cur)
        cur = &pages[0];

    for (;;) {
        a_bg(f);
        fb_rect(f, 0, 0, (int)f->w, 74, 0x000E1424, 242);
        fb_rect(f, 0, 73, (int)f->w, 1, g_accent, 150);
        fb_round_rect(f, 24, 16, (int)f->w - 170, 42, 10, 0x00151A2A, 240);
        out_r(f, 24, 16, (int)f->w - 170, 42, 1,
                        alen ? g_accent : 0x00FFFFFF, alen ? 160 : 50);
        fb_text_at(f, alen ? addr : cur->url, 40, 28, 2,
                   alen ? 0x00FFFFFF : 0x009FC1FF);
        if (alen && (tick & 31) < 16)
            fb_rect(f, 40 + alen * 16 + 2, 26, 3, 26, 0x00FFFFFF, 220);
        fb_text_at(f, "[Yerel]", (int)f->w - 130, 30, 1, 0x002FD08A);

        fb_text_at(f, cur->title, 40, 96, 3, 0x00FFFFFF);

        int line = 0, shown = 0;
        const char *src = cur->body;
        char ln[110];
        int n = 0;
        int per_page = ((int)f->h - 200) / 24;
        for (;;) {
            char c = *src;
            if (c == 0 || c == '\n') {
                ln[n] = 0;
                if (line >= scroll && shown < per_page) {
                    fb_text_at(f, ln, 44, 152 + shown * 24, 2, 0x00D7DEEC);
                    shown++;
                }
                line++;
                n = 0;
                if (c == 0)
                    break;
                src++;
                continue;
            }
            if (n < 108)
                ln[n++] = c;
            src++;
        }

        fb_text_at(f, "Yaz + Enter: git | 1-4: yer imi | Yukarı/Aşağı: kaydır"
                      " | Esc: çıkış",
                   44, (int)f->h - 40, 1, 0x005D6B84);

        tick++;
        evt("FRAME:BROWSER");
        int k = kbd_poll();
        if (!k) {
            delay_loops(6000);
            continue;
        }
        if (k == 27)
            return;
        if (k >= '1' && k <= '4') {
            cur = &pages[k - '1'];
            scroll = 0;
            alen = 0;
            addr[0] = 0;
            continue;
        }
        if (k == KEY_UP)   { scroll = scroll > 0 ? scroll - 1 : 0; continue; }
        if (k == KEY_DOWN) { scroll++; continue; }
        if (k == 8) {
            if (alen > 0)
                addr[--alen] = 0;
            continue;
        }
        if (k == '\r') {
            addr[alen] = 0;
            const page_t *q = alen ? find_page(addr) : 0;
            cur = q ? q : find_page("lumos://cevrimdisi");
            scroll = 0;
            alen = 0;
            addr[0] = 0;
            continue;
        }
        if (k > 32 && k < 127 && alen < 44) {
            addr[alen++] = (char)k;
            addr[alen] = 0;
        }
    }
}

static void scr_browser(fb_t *f)
{
    browser_run(f, "lumos://ana");
}

static void browser_jump(fb_t *f, const char *url)
{
    browser_run(f, url);
}

/* ---------------------------------------------------------------- Medya */
static void scr_media(fb_t *f)
{
    static const image_t imgs[4] = {
        { lumos_logo, LUMOS_LOGO_W, LUMOS_LOGO_H },
        { icon_media, ICON_MEDIA_W, ICON_MEDIA_H },
        { icon_games, ICON_GAMES_W, ICON_GAMES_H },
        { icon_browser, ICON_BROWSER_W, ICON_BROWSER_H },
    };
    static const char *caps[4] = {
        "lumos-logo.png", "media-icon.png", "games-icon.png",
        "browser-icon.png",
    };
    int idx = 0;
    for (;;) {
        a_bg(f);
        a_head(f, "Galeri");
        fb_image_centered(f, &imgs[idx], (int)f->w / 2,
                          (int)f->h / 2 - 10);
        fb_text_centered(f, caps[idx], (int)f->w / 2, (int)f->h - 90, 2,
                         0x00FFFFFF);
        fb_text_centered(f,
            "Sol/Sağ: diğer görsel  |  Esc: geri  (video/ses: M5)",
            (int)f->w / 2, (int)f->h - 50, 1, 0x005D6B84);
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_RIGHT) idx = (idx + 1) % 4;
        if (k == KEY_LEFT)  idx = (idx + 3) % 4;
    }
}

/* --------------------------------------------------------------- Oyunlar */
static void play_pong(fb_t *f)
{
    evt("PONG");
    int py = 300, ay = 300;
    int bx = 512, by = 360, vx = 5, vy = 3;
    int mine = 0, theirs = 0;
    for (;;) {
        int k = kbd_poll();
        if (k == 27)
            return;
        if (k == KEY_UP || k == 'w' || k == 'W')   py -= 28;
        if (k == KEY_DOWN || k == 's' || k == 'S') py += 28;
        if (py < 84) py = 84;
        if (py > (int)f->h - 190) py = (int)f->h - 190;

        /* basit yapay zeka rakip */
        int target = by - 50;
        if (ay < target - 6) ay += 6;
        if (ay > target + 6) ay -= 6;
        if (ay < 84) ay = 84;
        if (ay > (int)f->h - 190) ay = (int)f->h - 190;

        bx += vx;
        by += vy;
        if (by < 86 || by > (int)f->h - 14) vy = -vy;

        /* raket carpismalari */
        if (vx < 0 && bx <= 72 && bx >= 44 && by >= py && by <= py + 100) {
            vx = -vx;
            if (vx < 9) vx++;
            vy += (by - (py + 50)) / 26;
        }
        if (vx > 0 && bx >= (int)f->w - 72 && bx <= (int)f->w - 44 &&
            by >= ay && by <= ay + 100) {
            vx = -vx;
            if (vx > -9) vx--;
            vy += (by - (ay + 50)) / 26;
        }
        if (vy > 8)  vy = 8;
        if (vy < -8) vy = -8;

        /* skor */
        if (bx < 8) {
            theirs++;
            bx = 512; by = 360; vx = 5; vy = 3;
        }
        if (bx > (int)f->w - 8) {
            mine++;
            bx = 512; by = 360; vx = -5; vy = 3;
        }

        /* ciz */
        a_bg(f);
        fb_rect(f, 0, 80, (int)f->w, 2, 0x00FFFFFF, 40);
        fb_rect(f, 50, py, 18, 100, g_accent, 255);
        fb_rect(f, (int)f->w - 68, ay, 18, 100, 0x008A93A6, 255);
        fb_rect(f, bx - 7, by - 7, 14, 14, 0x00FFFFFF, 255);
        char sc[8];
        sc[0] = '0' + (mine % 10);
        sc[1] = ' ';
        sc[2] = '-';
        sc[3] = ' ';
        sc[4] = '0' + (theirs % 10);
        sc[5] = 0;
        fb_text_centered(f, sc, (int)f->w / 2, 26, 4, 0x00FFFFFF);
        fb_text_at(f, "Pong | Yukarı/Aşağı: raket | Esc: çıkış",
                   20, (int)f->h - 34, 1, 0x005D6B84);
        delay_loops(12000);
    }
}

static void scr_games(fb_t *f)
{
    int sel = 0;
    static const char *names[3] = {
        "Pong", "Yılan", "Kendi oyununu yap (SDK)" };
    static const char *subs[3] = {
        "Oynanabilir - konsol SDK örneği", "Yakında",
        "console SDK: game_tick + game_render" };
    for (;;) {
        a_bg(f);
        a_head(f, "Oyunlar");
        for (int i = 0; i < 3; i++) {
            int y = 120 + i * 96;
            int on = (i == sel);
            fb_round_rect(f, 60, y, (int)f->w - 120, 78, 14,
                          on ? 0x001A2338 : 0x00121728, 235);
            out_r(f, 60, y, (int)f->w - 120, 78, on ? 2 : 1,
                            on ? g_accent : 0x00FFFFFF, on ? 230 : 40);
            fb_text_at(f, names[i], 84, y + 12, 3,
                       on ? 0x00FFFFFF : 0x00D7DEEC);
            fb_text_at(f, subs[i], 84, y + 52, 1,
                       i == 1 ? 0x00FFC94F : 0x008A93A6);
        }
        fb_text_centered(f, "Enter: oyna  |  Esc: geri", (int)f->w / 2,
                         (int)f->h - 50, 1, 0x005D6B84);
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_UP)   sel = sel > 0 ? sel - 1 : 2;
        if (k == KEY_DOWN) sel = (sel + 1) % 3;
        if (k == '\r') {
            if (sel == 0)
                play_pong(f);
            else if (sel == 2)
                store_sdk_detail(f);
        }
    }
}

/* ------------------------------------------------------------ Bluetooth */
static void scr_bluetooth(fb_t *f)
{
    int ticks = 0, found = 0, paired = 0;
    for (;;) {
        a_bg(f);
        a_head(f, "Bluetooth");

        if (!found) {
            fb_text_centered(f, "Cihaz aranıyor", (int)f->w / 2, 200, 3,
                             0x00FFFFFF);
            char dots[8];
            int d = (ticks / 18) % 4;
            for (int i = 0; i < d; i++)
                dots[i] = '.';
            dots[d] = 0;
            fb_text_centered(f, dots, (int)f->w / 2, 264, 3, g_accent);
            fb_text_centered(f, "Gerçek BLE sürücüsü M4 yol haritasında",
                             (int)f->w / 2, 350, 1, 0x005D6B84);
            ticks++;
            if (ticks > 90)
                found = 1;
            delay_loops(8000);
        } else {
            fb_text_at(f, "Bulunan cihaz:", 80, 170, 2, 0x0093A1BD);
            fb_round_rect(f, 80, 214, (int)f->w - 160, 80, 14,
                          0x001A2338, 240);
            out_r(f, 80, 214, (int)f->w - 160, 80, 2,
                            g_accent, 220);
            fb_text_at(f, paired ? "LUMOS Kumanda  -  Eslestirildi"
                                 : "LUMOS Kumanda  -  (demo)",
                       108, 246, 2, 0x00FFFFFF);
            fb_text_centered(f, paired ? "Enter: ayır  |  Esc: geri"
                                       : "Enter: eşleştir  |  Esc: geri",
                             (int)f->w / 2, 350, 2, 0x005D6B84);
            int k = kbd_poll();
            if (k == 27)
                return;
            if (k == '\r')
                paired = !paired;
            else
                delay_loops(8000);
        }
    }
}

/* ------------------------------------------------------------------ Güç */
static void scr_power(fb_t *f)
{
    int sel = 0;
    static const char *names[3] = {
        "Yeniden başlat", "Kapat", "Geri" };
    for (;;) {
        a_bg(f);
        a_head(f, "Güç");
        for (int i = 0; i < 3; i++) {
            int y = 150 + i * 96;
            int on = (i == sel);
            fb_round_rect(f, 160, y, (int)f->w - 320, 76, 14,
                          on ? 0x001A2338 : 0x00121728, 235);
            out_r(f, 160, y, (int)f->w - 320, 76, on ? 2 : 1,
                            on ? (i == 1 ? 0x00FFC94F : g_accent)
                               : 0x00FFFFFF, on ? 235 : 40);
            fb_text_centered(f, names[i], (int)f->w / 2, y + 22, 3,
                             on ? 0x00FFFFFF : 0x00B9C4DA);
        }
        fb_text_centered(f, "Enter: seç  |  Esc: geri", (int)f->w / 2,
                         (int)f->h - 60, 1, 0x005D6B84);
        int k = wait_key();
        if (k == 27)
            return;
        if (k == KEY_UP)   sel = sel > 0 ? sel - 1 : 2;
        if (k == KEY_DOWN) sel = (sel + 1) % 3;
        if (k == '\r') {
            if (sel == 2)
                return;
            if (sel == 0) {
                e9_puts("LUMOS_EVT:REBOOT\n");
                __asm__ volatile("outb %0, %1" : : "a"((uint8_t)0x06),
                                 "Nd"((uint16_t)0xCF9));
                for (;;)
                    __asm__ volatile("hlt");
            }
            if (sel == 1) {
                e9_puts("LUMOS_EVT:POWER_OFF\n");
                fb_vgradient(f, 0x00000000, 0x00000000);
                fb_text_centered(f, "Kapatıldı", (int)f->w / 2,
                                 (int)f->h / 2, 4, 0x005D6B84);
                __asm__ volatile("cli");
                for (;;)
                    __asm__ volatile("hlt");
            }
        }
    }
}

/* ------------------------------------------------------------ AI (TV) */
static void scr_ai(fb_t *f)
{
    a_bg(f);
    a_head(f, "AI Asistan");
    fb_text_centered(f, "Kapalı", (int)f->w / 2, 220, 5, 0x00FFC94F);
    fb_text_centered(f, "Yerleşik yapay zeka yol haritasındadır.",
                     (int)f->w / 2, 330, 2, 0x00D7DEEC);
    fb_text_centered(f, "Varsayılan durumu: KAPALI.",
                     (int)f->w / 2, 374, 2, 0x00D7DEEC);
    fb_text_centered(f, "Açılması M5+ kullanıcı ayarlarına bağlıdır.",
                     (int)f->w / 2, 418, 2, 0x0093A1BD);
    fb_text_centered(f, "Esc: geri", (int)f->w / 2, (int)f->h - 60, 1,
                     0x005D6B84);
    while (wait_key() != 27)
        ;
}

/* ----------------------------------------------------------- ac/kapat */
void app_launch(app_id_t id)
{
    fb_t *f = &g_fb;
    if (id < 0 || id >= APP_COUNT)
        return;
    evt(evnames[id]);
    switch (id) {
    case APP_SETTINGS:   scr_settings(f);   break;
    case APP_FILES:      scr_files(f);      break;
    case APP_STORE:      scr_store(f);      break;
    case APP_BROWSER:    scr_browser(f);    break;
    case APP_MEDIA:      scr_media(f);      break;
    case APP_GAMES:      scr_games(f);      break;
    case APP_BLUETOOTH:  scr_bluetooth(f);  break;
    case APP_POWER:      scr_power(f);      break;
    case APP_AI:         scr_ai(f);         break;
    default: break;
    }
    e9_puts("LUMOS_EVT:APP_BACK\n");
}

void app_open_file(const char *path)
{
    app_launch(app_for_file(path));
}
