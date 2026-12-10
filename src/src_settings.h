// settings.h — appends rtPreset as one trailing line so older cfg files load cleanly.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Settings {
    int rtPreset = 0; // 0 = Off, 1 = Low, 2 = Med, 3 = High

    static int clampPreset(int v) {
        if (v < 0) return 0;
        if (v > 3) return 3;
        return v;
    }

    inline void load(const char* path) {
        FILE* f = std::fopen(path, "r");
        if (!f) return;
        char line[256];
        while (std::fgets(line, sizeof(line), f)) {
            int val = 0;
            if (std::sscanf(line, "rtPreset=%d", &val) == 1 ||
                std::sscanf(line, "rtPreset %d", &val) == 1) {
                rtPreset = clampPreset(val);
            }
        }
        std::fclose(f);
    }

    inline void appendSave(const char* path) const {
        FILE* f = std::fopen(path, "a");
        if (!f) return;
        std::fprintf(f, "rtPreset=%d\n", clampPreset(rtPreset));
        std::fclose(f);
    }
};
