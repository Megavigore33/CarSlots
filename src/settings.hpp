#pragma once
#include "strings.hpp"
#include "storage.hpp"
#include <fstream>
#include <natives.h>

namespace gl {
inline int gameLanguage() {
    const int id = LOCALIZATION::GET_CURRENT_LANGUAGE();
    if (id >= 0 && id < languageCount) return id;
    wchar_t tag[LOCALE_NAME_MAX_LENGTH]{};
    auto len = GetEnvironmentVariableW(L"LARP_GAME_LANGUAGE", tag, LOCALE_NAME_MAX_LENGTH);
    if (!len || len >= LOCALE_NAME_MAX_LENGTH) GetUserDefaultLocaleName(tag, LOCALE_NAME_MAX_LENGTH);
    std::wstring_view name(tag);
    if (name.starts_with(L"zh")) return name == L"zh-TW" || name == L"zh-HK" || name.starts_with(L"zh-Hant") ? 9 : 12;
    if (name.starts_with(L"es") && name != L"es-ES" && name.size() > 2) return 11;
    for (int i = 0; i < languageCount; ++i)
        if (name.size() >= 2 && name[0] == locales[i][0] && name[1] == locales[i][1]) return i;
    return 0;
}

struct Settings {
    fs::path file;
    int selection = -1;
    bool immersive = false, removeSold = false, debug = false, pictures = false, immersiveApp = false;
    void apply() const { language = selection < 0 ? gameLanguage() : selection; }
    void open(const fs::path& dir) {
        file = dir / L"options.ini";
        std::ifstream in(file);
        std::string line;
        while (std::getline(in, line)) {
            if (line == "immersive=1") immersive = true;
            if (line == "removeSold=1") removeSold = true;
            if (line == "debugNotifications=1") debug = true;
            if (line == "vehiclePictures=1") pictures = true;
            if (line == "immersiveApp=1") immersiveApp = true;
            if (line.starts_with("language=")) {
                for (int i = 0; i < languageCount; ++i)
                    if (line.substr(9) == locales[i]) selection = i;
            }
        }
        apply();
    }
    bool change(int lang, bool paid, bool sales, bool details = false, bool personal = false, bool app = false) {
        if (lang < -1 || lang >= languageCount) return false;
        const std::string bytes = std::string("language=") + (lang < 0 ? "auto" : locales[lang])
                                + "\nimmersive=" + (paid ? "1" : "0")
                                + "\nremoveSold=" + (sales ? "1" : "0")
                                + "\ndebugNotifications=" + (details ? "1" : "0")
                                + "\nvehiclePictures=" + (personal ? "1" : "0")
                                + "\nimmersiveApp=" + (app ? "1" : "0") + "\n";
        if (!Store::atomicWrite(file, bytes)) return false;
        selection = lang;
        immersive = paid;
        removeSold = sales;
        debug = details;
        pictures = personal;
        immersiveApp = app;
        apply();
        return true;
    }
};
} // namespace gl
