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

void Bildirim(const char* b, const char* i) {
    OrbisNotificationRequest r;
    memset(&r, 0, sizeof(r));
    r.type = (OrbisNotificationRequestType)0;
    r.useIconImageUri = 1;
    r.targetId = -1;
    strcpy(r.iconUri, "cxml://psnotification/tex_icon_system");
    snprintf(r.message, sizeof(r.message), "%s\n%s", b, i);
    sceKernelSendNotificationRequest(0, &r, sizeof(r), 0);
}

typedef struct { uint8_t r, g, b; const char* ad; } Renk;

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

    OrbisPadColor color; OrbisPadData pad;
    Renk palet[10] = {
        {255,0,0,"Kirmizi"}, {0,255,0,"Yesil"}, {0,0,255,"Mavi"}, {255,255,0,"Sari"},
        {255,100,0,"Turuncu"}, {180,0,255,"Mor"}, {255,20,147,"Pembe"},
        {0,255,255,"Turkuaz"}, {255,255,255,"Beyaz"}, {255,180,0,"Altin"}
    };
    Renk liste[6] = { palet[0], palet[2], palet[5], palet[1], palet[3], palet[7] };
    int lSayi = 3, sayfa = 0, mod = 0, hizS = 2, parS = 0, pImlec = 0, cd = 0;
    uint8_t oR = 255, oG = 0, oB = 128; int oK = 0;
    bool acik = false; char buf[256];
    float hizC[5] = {0.3f, 0.7f, 1.5f, 3.5f, 7.0f};
    const char* hizAd[5] = {"Cok Yavas", "Yavas", "Normal", "Hizli", "Turbo"};
    float parO[4] = {1.0f, 0.75f, 0.50f, 0.25f};
    const char* parAd[4] = {"%100", "%75", "%50", "%25"};
    const char* modAd[7] = {
        "1. Gokkusagi Akisi", "2. Coklu Renk Yumusak Gecis", "3. Coklu Renk Flas",
        "4. Nefes Alma Efekti", "5. Polis Cakari", "6. Sabit Tek Renk (1.Renk)", "7. Isik Kapali"
    };
    float hue = 0, ilerleme = 0; int idx = 0, flas = 0;

    Bildirim("DS4 RGB Kontrol Aktif", "Menu icin: L1 + R1 + Kare");

    while (true) {
        if (handle < 0) {
            sceUserServiceGetInitialUser(&userId);
            handle = scePadGetHandle(userId, 0, 0);
            if (handle < 0) handle = scePadOpen(userId, 0, 0, NULL);
        }

        if (handle >= 0) {
            if (cd > 0) cd--;
            if (scePadReadState(handle, &pad) == 0 && cd == 0) {
                uint32_t b = pad.buttons;
                if ((b & 0x0400) && (b & 0x0800) && (b & 0x8000)) {
                    acik = !acik;
                    Bildirim(acik ? "[MENU ACIK] Sayfa 1/4" : "[MENU KAPALI]",
                             acik ? "Yukari/Asagi: Sayfa | Sag/Sol: Sec" : modAd[mod]);
                    cd = 15;
                } else if (acik) {
                    if ((b & 0x0040) || (b & 0x0010)) {
                        sayfa = (b & 0x0040) ? (sayfa + 1) % 4 : (sayfa + 3) % 4;
                        cd = 10;
                        if (sayfa == 0) Bildirim("Sayfa 1/4: Mod Secimi", modAd[mod]);
                        else if (sayfa == 1) {
                            snprintf(buf, 256, "Hiz: %s | Parlaklik: %s (X: Parlaklik)", hizAd[hizS], parAd[parS]);
                            Bildirim("Sayfa 2/4: Hiz & Parlaklik", buf);
                        } else if (sayfa == 2) {
                            snprintf(buf, 256, "Renk: %s (%d/6) | X:Ekle Ucgen:Sifirla", (palet+pImlec)->ad, lSayi);
                            Bildirim("Sayfa 3/4: Coklu Renk Listesi", buf);
                        } else {
                            snprintf(buf, 256, "R:%d G:%d B:%d [Kanal:%c] X:Ekle Ucgen:Kanal", oR, oG, oB, oK==0?'R':(oK==1?'G':'B'));
                            Bildirim("Sayfa 4/4: Ozel Renk Yapici", buf);
                        }
                    } else if (sayfa == 0 && ((b & 0x0020) || (b & 0x0080))) {
                        mod = (b & 0x0020) ? (mod + 1) % 7 : (mod + 6) % 7;
                        Bildirim("Mod Secildi", modAd[mod]); cd = 10;
                    } else if (sayfa == 1) {
                        if ((b & 0x0020) || (b & 0x0080)) {
                            hizS = (b & 0x0020) ? (hizS + 1) % 5 : (hizS + 4) % 5;
                            snprintf(buf, 256, "Hiz: %s | Parlaklik: %s", hizAd[hizS], parAd[parS]);
                            Bildirim("Hiz Ayari", buf); cd = 10;
                        } else if (b & 0x4000) {
                            parS = (parS + 1) % 4;
                            snprintf(buf, 256, "Hiz: %s | Parlaklik: %s", hizAd[hizS], parAd[parS]);
                            Bildirim("Parlaklik Ayari", buf); cd = 10;
                        }
                    } else if (sayfa == 2) {
                        if ((b & 0x0020) || (b & 0x0080)) {
                            pImlec = (b & 0x0020) ? (pImlec + 1) % 10 : (pImlec + 9) % 10;
                            snprintf(buf, 256, "Renk: %s (Listede: %d/6)", (palet+pImlec)->ad, lSayi);
                            Bildirim("Palet", buf); cd = 8;
                        } else if ((b & 0x4000) && lSayi < 6) {
                            *(liste + lSayi) = *(palet + pImlec); lSayi++;
                            snprintf(buf, 256, "%s eklendi (%d/6 Renk)", (palet+pImlec)->ad, lSayi);
                            Bildirim("Listeye Eklendi", buf); cd = 12;
                        } else if (b & 0x1000) {
                            *liste = *(palet + pImlec); lSayi = 1; idx = 0;
                            snprintf(buf, 256, "Sifirlandi! Ilk renk: %s (1/6)", (palet+pImlec)->ad);
                            Bildirim("Liste Temizlendi", buf); cd = 12;
                        }
                    } else if (sayfa == 3) {
                        if (b & 0x1000) {
                            oK = (oK + 1) % 3;
                            snprintf(buf, 256, "R:%d G:%d B:%d [Aktif Kanal: %c]", oR, oG, oB, oK==0?'R':(oK==1?'G':'B'));
                            Bildirim("Kanal Degisti", buf); cd = 10;
                        } else if ((b & 0x0020) || (b & 0x0080)) {
                            int d = (b & 0x0020) ? 25 : -25;
                            if (oK == 0) oR = (uint8_t)((oR + d + 256) % 256);
                            else if (oK == 1) oG = (uint8_t)((oG + d + 256) % 256);
                            else oB = (uint8_t)((oB + d + 256) % 256);
                            snprintf(buf, 256, "R:%d G:%d B:%d (X ile Ekle)", oR, oG, oB);
                            Bildirim("Ozel Renk", buf); cd = 6;
                        } else if ((b & 0x4000) && lSayi < 6) {
                            Renk y = {oR, oG, oB, "Ozel"};
                            *(liste + lSayi) = y; lSayi++;
                            snprintf(buf, 256, "Ozel Renk eklendi (%d/6)", lSayi);
                            Bildirim("Listeye Eklendi", buf); cd = 12;
                        }
                    }
                }
            }
            float hz = hizC[hizS]; uint8_t r = 0, g = 0, bl = 0;
            if (mod == 0) { HSVtoRGB(hue, r, g, bl); hue += hz; if (hue >= 360) hue -= 360; }
            else if (mod == 1) {
                if (lSayi == 1) { r = liste->r; g = liste->g; bl = liste->b; }
                else {
                    int nxt = (idx + 1) % lSayi;
                    Renk c1 = *(liste + idx), c2 = *(liste + nxt);
                    r = (uint8_t)(c1.r + (c2.r - c1.r) * ilerleme);
                    g = (uint8_t)(c1.g + (c2.g - c1.g) * ilerleme);
                    bl = (uint8_t)(c1.b + (c2.b - c1.b) * ilerleme);
                    ilerleme += 0.015f * hz;
                    if (ilerleme >= 1.0f) { ilerleme = 0; idx = nxt; }
                }
            } else if (mod == 2) {
                flas++; int esik = (int)(30.0f / hz); if (esik < 3) esik = 3;
                if (flas >= esik) { flas = 0; idx = (idx + 1) % lSayi; }
                r = (liste + idx)->r; g = (liste + idx)->g; bl = (liste + idx)->b;
            } else if (mod == 3) {
                float nf = (sinf(hue * 0.05f) + 1.0f) * 0.5f;
                r = (uint8_t)(liste->r * nf); g = (uint8_t)(liste->g * nf); bl = (uint8_t)(liste->b * nf);
                hue += hz;
            } else if (mod == 4) {
                flas++; int esik = (int)(12.0f / hz); if (esik < 2) esik = 2;
                if ((flas / esik) % 2 == 0) { r = 255; } else { bl = 255; }
            } else if (mod == 5) { r = liste->r; g = liste->g; bl = liste->b; }
            float p = parO[parS];
            color.r = (uint8_t)(r * p); color.g = (uint8_t)(g * p); color.b = (uint8_t)(bl * p);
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
