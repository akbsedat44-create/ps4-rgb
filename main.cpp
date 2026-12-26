#include <orbis/Pad.h>
#include <orbis/libkernel.h>
#include <pthread.h>
#include <math.h>
#include <stdint.h>

extern "C" {
    #define ATTR_PUBLIC __attribute__((visibility("default")))

    void HSVtoRGB(float h, uint8_t &r, uint8_t &g, uint8_t &b) {
        float s = 1.0f, v = 1.0f;
        float c = v * s;
        float x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));
        float m = v - c;
        float r1, g1, b1;

        if (h < 60)      { r1 = c; g1 = x; b1 = 0; }
        else if (h < 120){ r1 = x; g1 = c; b1 = 0; }
        else if (h < 180){ r1 = 0; g1 = c; b1 = x; }
        else if (h < 240){ r1 = 0; g1 = x; b1 = c; }
        else if (h < 300){ r1 = x; g1 = 0; b1 = c; }
        else             { r1 = c; g1 = 0; b1 = x; }

        r = (uint8_t)((r1 + m) * 255);
        g = (uint8_t)((g1 + m) * 255);
        b = (uint8_t)((b1 + m) * 255);
    }

    void* rgb_thread(void* arg) {
        scePadInit();
        int handle = scePadOpen(0xFF, 0, 0, NULL);
        float hue = 0.0f;
        OrbisPadColor color;

        while (true) {
            if (handle >= 0) {
                HSVtoRGB(hue, color.r, color.g, color.b);
                scePadSetLightBar(handle, &color);
                hue += 2.0f;
                if (hue >= 360.0f) hue = 0.0f;
            } else {
                handle = scePadOpen(0xFF, 0, 0, NULL);
            }
            sceKernelUsleep(30000);
        }
        return NULL;
    }

    ATTR_PUBLIC int plugin_load(size_t argc, const void *args) {
        pthread_t thread;
        pthread_create(&thread, NULL, rgb_thread, NULL);
        return 0;
    }

    ATTR_PUBLIC int plugin_unload(size_t argc, const void *args) {
        return 0;
    }

    ATTR_PUBLIC int module_start(size_t argc, const void *args) {
        return plugin_load(argc, args);
    }

    ATTR_PUBLIC int module_stop(size_t argc, const void *args) {
        return plugin_unload(argc, args);
    }
}
