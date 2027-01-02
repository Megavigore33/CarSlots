#pragma once
#include "names.hpp"
#include "photos.hpp"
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
    std::wstring suppliedGameDir;
    static constexpr auto hookDir = L"VICEHOOK_GAME_DIR";

    static std::wstring environment(const wchar_t* name) {
        const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);
        if (!size) return {};
        std::wstring value(size, L'\0');
        const DWORD length = GetEnvironmentVariableW(name, value.data(), size);
        if (!length || length >= size) return {};
        value.resize(length);
        return value;
    }

    // Suspect Native transmet le dossier du jeu sous son propre nom.
    // ViceHook ouvre le catalogue au premier game-preview, puis garde le résultat.
    void configureSuspect(const fs::path& mods) {
        auto dir = environment(L"SUSPECT_NATIVE_GAME_DIR");
        if (dir.empty()) return;
        wchar_t configured[2]{};
        if (GetEnvironmentVariableW(hookDir, nullptr, 0) || GetEnvironmentVariableW(L"LARP_GAME_DIR", nullptr, 0)
            || GetPrivateProfileStringW(L"vicerpf", L"game", L"", configured, 2, (mods / L"ViceHook.ini").c_str())) {
            logLine("[GarageLibre] aperçus Suspect Native : configuration existante conservée");
            return;
        }
        const fs::path game(dir);
        std::error_code error;
        const auto store = game / L"data/ttdb/ui/ttdb_ui.ttpf";
        if (!game.is_absolute() || !fs::is_regular_file(store, error) || !fs::file_size(store, error) || error) {
            logLine("[GarageLibre] aperçus Suspect Native : ttdb_ui.ttpf introuvable ou vide");
            return;
        }
        if (!SetEnvironmentVariableW(hookDir, dir.c_str())) {
            logLine("[GarageLibre] aperçus Suspect Native : échec de VICEHOOK_GAME_DIR");
            return;
        }
        suppliedGameDir = std::move(dir);
        logLine("[GarageLibre] aperçus Suspect Native : dossier du jeu transmis à ViceHook");
    }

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
    photos::Viewer personal;
    void init(const fs::path& mods) {
        configureSuspect(mods);
        if (auto module = GetModuleHandleW(L"ViceHook.dll"))
            thumb = std::bit_cast<Thumb>(GetProcAddress(module, "thumbGet"));
    }
    void shutdown() {
        if (!suppliedGameDir.empty() && environment(hookDir) == suppliedGameDir)
            SetEnvironmentVariableW(hookDir, nullptr);
        suppliedGameDir.clear();
    }
    void close() { model = 0; personal.close(); }
    struct Image {
        int handle = -1;
        bool square = false;
        T caption = T::Preview;
    };
    // Résoudre une seule fois par image, avant de commencer une couche téléphone.
    Image update(uint64_t selected, const Names& names, uint64_t now, int id) {
        if (!selected) { close(); return {}; }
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
        const int photo = personal.get(id, now);
        if (photo < 0) load(now);
        auto caption = T::Preview;
        if (photo >= 0) caption = T::Photo;
        else if (photos::jobs.enabled && id >= 0 && id < capacity) {
            if (photos::jobs.running == id || photos::jobs.next == id) caption = T::Developing;
            else if (photos::jobs.unavailable || photos::jobs.retry[id] > now) caption = T::PhotoFallback;
        }
        return {photo >= 0 ? photo : texture, photo < 0 && square, caption};
    }
    void draw(const Names& names, const Image& image) const {
        if (!model) return;
        const auto caption = image.caption;
        constexpr float x = 0.387f, w = 0.241f;
        drawRect(x, 0.120f, w, 0.319f, 0x102124FA);
        drawRect(x, 0.120f, w, 0.005f, 0x80F3CBFF);
        const auto name = names.get(model);
        const float width = getTextWidth(name.c_str(), 0.024f);
        const float size = width > w - 0.03f ? 0.024f * (w - 0.03f) / width : 0.024f;
        drawText(name.c_str(), x + 0.015f, 0.142f, size, 0xF5FAF8FF, 0);
        const float textWidth = getTextWidth(t(caption),0.015f);
        const float textSize = textWidth > w - 0.03f ? 0.015f * (w - 0.03f) / textWidth : 0.015f;
        drawText(t(caption), x + 0.015f, 0.18f, textSize, 0xACC1C3FF, 0);
        if (image.handle >= 0) {
            const float imageWidth = image.square ? 0.119f : 0.215f;
            drawImage(image.handle, x + (w - imageWidth) * 0.5f, 0.207f, imageWidth, 0.f, 1.f);
        } else {
            drawText(image.handle == -2 ? t(T::Loading) : t(T::NoPreview),
                     x + w * 0.5f, 0.292f, 0.020f, 0xACC1C3FF, 1);
        }
    }
};
} // namespace gl
