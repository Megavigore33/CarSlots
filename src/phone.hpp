#pragma once
#include <main.h>
#include <natives.h>
#include <atomic>
#include "names.hpp"

namespace gl::phone {
// Événements de l'accueil sur Xbox 1.0.2.1, documentés dans ViceHook
// (src/flow.cpp et docs/compat/larp-20261219-l2-phone-read.txt).
constexpr uint64_t poll = 0x0D8086C86FDC8EFCull;
constexpr uint32_t channel = 0xC44A10D7, focus = 0x984750E7, selectItem = 0xB841988C;
constexpr uint32_t launch = 0xE15DE0A1, tile = 0x474C4201;
constexpr uint64_t defaultIcon = 0x7F76BAFA77B67264ull;
inline std::atomic<uint64_t> focusedAt{0};
inline std::atomic<bool> selected{false};
inline bool enabled = false;
// VH_BLOCK_PAD_NAV couvre seulement la croix, A et B. PHONE_HOME associe
// MenuOption à INPUT_GAME_MENU_OPTION, sur le même bouton que INPUT_FRONTEND_X.
// Le gestionnaire ViceHook reçoit toujours le bouton physique pour les options.
inline void blockMenuInput() {
    blockGameInput(VH_BLOCK_PAD_NAV);
    blockGameKey(VK_GAMEPAD_X);
    for (int group : {0, 2}) {
        PAD::DISABLE_CONTROL_ACTION(group, 0xFBD7B3E6u, TRUE); // INPUT_GAME_MENU_OPTION
        PAD::DISABLE_CONTROL_ACTION(group, 0x6DB8C62Fu, TRUE); // INPUT_FRONTEND_X
    }
}
// Un dictionnaire dédié est prioritaire. Sinon, l'icône grise générique est
// remplacée en mémoire pour le build 1.0.2.1, sans modifier le magasin du jeu.
struct Icon {
    using Load = int (*)(const char*);
    using Swap = BOOL (*)(uint64_t, const char*, const char*);
    using Restore = void (*)(uint64_t);
    Load load = nullptr;
    Swap swap = nullptr;
    Restore restore = nullptr;
    uint64_t key = 0, next = 0;
    using Install = int (*)(const char*, uint64_t, uint32_t, uint32_t, const void*);
    using Remove = BOOL (*)(int);
    using Reads = int (*)(int);
    using Pixels = int (*)(const uint32_t*, int, int);
    Install install = nullptr;
    Remove remove = nullptr;
    Reads reads = nullptr;
    int attempts = 0, swapId = 0, logo = -1;
    HMODULE plugin = nullptr;
    static const void* bytes(HMODULE module, int id, DWORD size) {
        auto resource = FindResourceW(module, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
        if (!resource || SizeofResource(module, resource) != size) return nullptr;
        return LockResource(LoadResource(module, resource));
    }
    void packed() {
        auto data = bytes(plugin, 101, 16384);
        if (!install || !remove || !data || swapId) return;
        swapId = install("ttdb_ui.ttpf", 0x19018000ull, 11708, 16384, data);
        logLine(swapId ? "[GarageLibre] icône Car Slots intégrée active"
                       : "[GarageLibre] remplacement de l’icône indisponible");
    }
    void init(const fs::path& mods, HMODULE instance) {
        plugin = instance;
        std::error_code ec;
        auto module = GetModuleHandleW(L"ViceHook.dll");
        if (!module) return;
        auto create = std::bit_cast<Pixels>(GetProcAddress(module, "createTextureFromPixels"));
        auto pixels = static_cast<const uint32_t*>(bytes(plugin, 102, 65536));
        if (create && pixels) logo = create(pixels, 128, 128);
        if (!enabled) return;
        install = std::bit_cast<Install>(GetProcAddress(module, "textureSwapAdd"));
        remove = std::bit_cast<Remove>(GetProcAddress(module, "textureSwapRemove"));
        reads = std::bit_cast<Reads>(GetProcAddress(module, "textureSwapReads"));
        load = std::bit_cast<Load>(GetProcAddress(module, "pictureDictionaryLoad"));
        swap = std::bit_cast<Swap>(GetProcAddress(module, "uiPictureSwap"));
        restore = std::bit_cast<Restore>(GetProcAddress(module, "uiPictureRestore"));
        if (load && swap && restore && fs::is_regular_file(mods / L"loose/CarSlots/stream/carslots.ztd", ec))
            attempts = 100;
        else packed();
    }
    void report() const {
        if (swapId && reads)
            logLine(("[GarageLibre] lectures de la tuile=" + std::to_string(reads(swapId))).c_str());
    }
    void tick(uint64_t now) {
        if (!attempts || now < next) return;
        next = now + 200;
        --attempts;
        const int state = load("carslots");
        if (state == 0 && attempts) return;
        attempts = 0;
        const auto id = modelKey("app_icon_carslots");
        if (state == 1 && swap(id, "carslots", "app_icon_carslots")) {
            if (phoneAppAdd(tile, id)) {
                key = id;
                return logLine("[GarageLibre] icône Car Slots chargée");
            }
            restore(id);
        }
        packed();
    }
    void shutdown() {
        if (key) restore(key);
        if (swapId) remove(swapId);
        swapId = 0;
        key = 0;
    }
};

// Cette fonction peut être appelée par plusieurs threads de ViceHook. Lecture
// du résultat seulement. Toutes les actions ont lieu sur la fibre du script.
inline void observe(uint64_t, const uint64_t* args, int count, const uint64_t* result) {
    if (!args || count < 2 || !result || !(result[0] & 255) ||
        uint32_t(args[0]) != channel || !args[1]) return;
    uint64_t event[2]{};
    if (!memRead(reinterpret_cast<const void*>(args[1]), event, sizeof event)) return;
    const auto kind = uint32_t(event[0]), value = uint32_t(event[1]);
    if (kind == focus) focusedAt = value == tile ? GetTickCount64() : 0;
    if (kind == selectItem && value == launch && focusedAt.load() != 0) selected = true;
}

inline bool install() {
    enabled = getHookFeature("phoneAppAdd") == 1 && nativeWatch(poll, observe)
              && phoneAppAdd(tile, defaultIcon);
    return enabled;
}
inline void remove() {
    if (enabled) phoneAppRemove(tile);
    enabled = false;
}
} // namespace gl::phone
