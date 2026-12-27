#include <orbis/Pad.h>
#include <orbis/libkernel.h>
#include <orbis/UserService.h>
#include <pthread.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern "C" {
#define ATTR_PUBLIC __attribute__((visibility("default")))

typedef struct {
    int magic;
    int mod;
    int hizS;
    int parS;
    int lSayi;
    uint8_t r[6];
    uint8_t g[6];
    uint8_t b[6];
} RgbAyar;

void AyarKaydet(RgbAyar* a) {
    FILE* f = fopen("/data/ds4_rgb.cfg", "wb");
    if (f) { fwrite(a, sizeof(RgbAyar), 1, f); fclose(f); }
}

bool AyarYukle(RgbAyar* a) {
    FILE* f = fopen("/data/ds4_rgb.cfg", "rb");
    if (!f) return false;
    RgbAyar tmp;
    size_t ok = fread(&tmp, sizeof(RgbAyar), 1, f);
    fclose(f);
    if (ok == 1 && tmp.magic == 0x52474231) {
        *a = tmp;
        return true;
    }
    return false;
}

void HSVtoRGB(float h, uint8_t &r, uint8_t &g, uint8_t &b) {
    float x = 1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f);
    float r1 = 0, g1 = 0, b1 = 0;
    if (h < 60) { r1 = 1; g1 = x; }
    else if (h < 120) { r1 = x; g1 = 1; }
    else if (h < 180) { g1 = 1; b1 = x; }
    else if (h < 240) { g1 = x; b1 = 1; }
    else if (h < 300) { r1 = x; b1 = 1; }
    else { r1 = 1; b1 = x; }
    r = (uint8_t)(r1 * 255); g = (uint8_t)(g1 * 255); b = (uint8_t)(b1 * 255);
}

void* rgb_thread(void* arg) {
    sceKernelSleep(5);
    sceUserServiceInitialize(NULL);
    scePadInit();

    int userId = 0;
    sceUserServiceGetInitialUser(&userId);
    int handle = scePadGetHandle(userId, 0, 0);
    if (handle < 0) handle = scePadOpen(userId, 0, 0, NULL);

    RgbAyar ayar = {
        0x52474231, 0, 2, 0, 3,
        {255, 0, 180, 0, 255, 0},
        {0, 0, 0, 255, 255, 255},
        {0, 255, 255, 0, 0, 255}
    };
    if (!AyarYukle(&ayar)) AyarKaydet(&ayar);

    OrbisPadColor color; OrbisPadData pad;
    float hizC[5] = {0.3f, 0.7f, 1.5f, 3.5f, 7.0f};
    float parO[4] = {1.0f, 0.75f, 0.50f, 0.25f};
    float hue = 0, ilerleme = 0;
    int idx = 0, flas = 0, cd = 0, dosyaSayac = 0;

    while (true) {
        if (handle < 0) {
            sceUserServiceGetInitialUser(&userId);
            handle = scePadGetHandle(userId, 0, 0);
            if (handle < 0) handle = scePadOpen(userId, 0, 0, NULL);
        }

        // Her 1 saniyede bir .pkg uygulamasindan gelen yeni ayarlari kontrol et
        dosyaSayac++;
        if (dosyaSayac >= 30) {
            dosyaSayac = 0;
            AyarYukle(&ayar);
        }

        if (handle >= 0) {
            if (cd > 0) cd--;
            if (scePadReadState(handle, &pad) == 0 && cd == 0) {
                uint32_t b = pad.buttons;
                // Hizli mod degistirme kisayolu: L1 + R1 + Kare
                if ((b & 0x0400) && (b & 0x0800) && (b & 0x8000)) {
                    ayar.mod = (ayar.mod + 1) % 7;
                    AyarKaydet(&ayar);
                    cd = 15;
                }
            }

            float hz = hizC[ayar.hizS % 5];
            uint8_t r = 0, g = 0, bl = 0;
            int lSayi = (ayar.lSayi >= 1 && ayar.lSayi <= 6) ? ayar.lSayi : 1;

            if (ayar.mod == 0) {
                HSVtoRGB(hue, r, g, bl);
                hue += hz;
                if (hue >= 360) hue -= 360;
            } else if (ayar.mod == 1) {
                if (lSayi == 1) { r = ayar.r[0]; g = ayar.g[0]; bl = ayar.b[0]; }
                else {
                    int nxt = (idx + 1) % lSayi;
                    r = (uint8_t)(ayar.r[idx] + (ayar.r[nxt] - ayar.r[idx]) * ilerleme);
                    g = (uint8_t)(ayar.g[idx] + (ayar.g[nxt] - ayar.g[idx]) * ilerleme);
                    bl = (uint8_t)(ayar.b[idx] + (ayar.b[nxt] - ayar.b[idx]) * ilerleme);
                    ilerleme += 0.015f * hz;
                    if (ilerleme >= 1.0f) { ilerleme = 0; idx = nxt; }
                }
            } else if (ayar.mod == 2) {
                flas++;
                int esik = (int)(30.0f / hz);
                if (esik < 3) esik = 3;
                if (flas >= esik) { flas = 0; idx = (idx + 1) % lSayi; }
                r = ayar.r[idx]; g = ayar.g[idx]; bl = ayar.b[idx];
            } else if (ayar.mod == 3) {
                float nf = (sinf(hue * 0.05f) + 1.0f) * 0.5f;
                r = (uint8_t)(ayar.r[0] * nf); g = (uint8_t)(ayar.g[0] * nf); bl = (uint8_t)(ayar.b[0] * nf);
                hue += hz;
            } else if (ayar.mod == 4) {
                flas++;
                int esik = (int)(12.0f / hz);
                if (esik < 2) esik = 2;
                if ((flas / esik) % 2 == 0) { r = 255; } else { bl = 255; }
            } else if (ayar.mod == 5) {
                r = ayar.r[0]; g = ayar.g[0]; bl = ayar.b[0];
            }

            float p = parO[ayar.parS % 4];
            color.r = (uint8_t)(r * p);
            color.g = (uint8_t)(g * p);
            color.b = (uint8_t)(bl * p);
            scePadSetLightBar(handle, &color);
        }
        sceKernelUsleep(30000);
    }
    return NULL;
}

ATTR_PUBLIC int plugin_load(size_t argc, const void *args) {
    pthread_t t; pthread_create(&t, NULL, rgb_thread, NULL); return 0;
}
ATTR_PUBLIC int plugin_unload(size_t argc, const void *args) { return 0; }
ATTR_PUBLIC int module_start(size_t argc, const void *args) { return plugin_load(argc, args); }
ATTR_PUBLIC int module_stop(size_t argc, const void *args) { return plugin_unload(argc, args); }
}
