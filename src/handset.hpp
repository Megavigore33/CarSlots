#pragma once
#include <main.h>
#include <string>

namespace gl::phone {
// Le téléphone a sa propre surface de 512 × 1024, même en écran ultralarge.
// Les coordonnées ci-dessous sont en pixels de cette surface.
class Handset {
    // getTextWidth renvoie une fraction de la largeur de la fenêtre du jeu.
    // Mesurer à taille constante, relativement à dix chiffres en Segoe UI.
    float scale;
    float width(const std::string& value, float size) const {
        return size * scale * getTextWidth(value.c_str(), 0.04f);
    }
public:
    Handset() {
        const float digits = getTextWidth("0123456789", 0.04f);
        scale = digits > 0 ? 5.8f / digits : 0;
    }
    static void box(float x, float y, float w, float h, uint32_t color) {
        drawRect(x / 512, y / 1024, w / 512, h / 1024, color);
    }
    static void image(int id, float x, float y, float w, float h) {
        drawImage(id, x / 512, y / 1024, w / 512, h / 1024, 1);
    }
    void text(const std::string& value, float x, float y, float size, uint32_t color,
              float space = 444, int align = 0) const {
        const float length = width(value, size);
        if (length > space) {
            const float fit = size * space / length;
            y += (size - fit) * 0.5f;
            size = fit;
        }
        drawText(value.c_str(), x / 512, y / 1024, size / 1024, color, align);
    }
    // Jusqu'à trois lignes pour les avertissements et les explications. Une
    // langue sans espaces se coupe uniquement entre deux caractères UTF-8.
    void note(std::string value, float y, uint32_t color) const {
        for (int i = 0; i < 2 && width(value, 24) > 444; ++i) {
            size_t cut = value.size();
            do {
                --cut;
                while (cut && (value[cut] & 0xC0) == 0x80) --cut;
            } while (cut && width(value.substr(0, cut), 24) > 444);
            if (!cut) break;
            const auto space = value.rfind(' ', cut);
            if (space != std::string::npos && space > cut / 2) cut = space;
            text(value.substr(0, cut), 34, y, 24, color);
            value.erase(0, cut + (value[cut] == ' '));
            y += 31;
        }
        text(value, 34, y, 24, color);
    }
};
} // namespace gl::phone
