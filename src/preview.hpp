#pragma once
#include "names.hpp"
#include "strings.hpp"
#include <main.h>

namespace gl {
class Preview {
    // Le chemin game-preview existe dans les deux versions de ViceHook.
    // Le rendu 3D de secours (à partir de 0.22) dépend de vicerpf.
    using Thumb = int (*)(const char*, const char*, int);
    Thumb thumb = nullptr;
    uint64_t model = 0, retryAt = 0, deadline = 0;
    int texture = -1;
    bool square = false;
    std::string path, key;

    void load(uint64_t now) {
        if (texture != -2 || now < retryAt) return;
        retryAt = now + 100;
        if (!square) {
            texture = path.empty() ? -1 : createTexture(path.c_str());
            if (texture >= 0 || (texture == -2 && now < deadline)) return;
            square = true;
            deadline = now + 15000;
        }
        texture = thumb && now < deadline ? thumb("vehicle", key.c_str(), 384) : -1;
        if (texture == -1) logLine(("[GarageLibre] aperçu indisponible modèle=" + key + " " + path).c_str());
    }
public:
    void init() {
        if (auto module = GetModuleHandleW(L"ViceHook.dll"))
            thumb = std::bit_cast<Thumb>(GetProcAddress(module, "thumbGet"));
    }
    void close() { model = 0; }
    void draw(uint64_t selected, const Names& names, uint64_t now) {
        if (!selected) { model = 0; return; }
        if (selected != model) {
            model = selected;
            square = false;
            path = names.picture(model);
            key = hex(model);
            key.insert(0, 16 - key.size(), '0');
            texture = -2;
            retryAt = now;
            deadline = now + 4500;
        }
        load(now);
        constexpr float x = 0.387f, w = 0.241f;
        drawRect(x, 0.120f, w, 0.319f, 0x102124FA);
        drawRect(x, 0.120f, w, 0.005f, 0x80F3CBFF);
        const auto name = names.get(model);
        const float width = getTextWidth(name.c_str(), 0.024f);
        const float size = width > w - 0.03f ? 0.024f * (w - 0.03f) / width : 0.024f;
        drawText(name.c_str(), x + 0.015f, 0.142f, size, 0xF5FAF8FF, 0);
        drawText(t(T::Preview), x + 0.015f, 0.18f, 0.015f, 0xACC1C3FF, 0);
        if (texture >= 0) {
            const float imageWidth = square ? 0.119f : 0.215f;
            drawImage(texture, x + (w - imageWidth) * 0.5f, 0.207f, imageWidth, 0.f, 1.f);
        } else {
            drawText(texture == -2 ? t(T::Loading) : t(T::NoPreview),
                     x + w * 0.5f, 0.292f, 0.020f, 0xACC1C3FF, 1);
        }
    }
};
} // namespace gl
