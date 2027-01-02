#pragma once
#include <main.h>
#include <natives.h>
#include <mutex>
#include "names.hpp"

namespace gl::phone {
// Événements de l'accueil sur Xbox 1.0.2.1, documentés dans ViceHook
// (src/flow.cpp et docs/compat/larp-20261219-l2-phone-read.txt).
constexpr uint64_t poll = 0x0D8086C86FDC8EFCull;
constexpr uint32_t channel = 0xC44A10D7, focus = 0x984750E7, selectItem = 0xB841988C;
constexpr uint32_t launch = 0xE15DE0A1, exitScreen = 0xDE4D21CB, tile = 0x474C4201;
constexpr uint64_t defaultIcon = 0x7F76BAFA77B67264ull;
inline bool enabled = false;
// VH_BLOCK_PAD_NAV couvre seulement la croix, A et B. PHONE_HOME associe
// MenuOption à INPUT_GAME_MENU_OPTION, sur le même bouton que INPUT_FRONTEND_X.
// Le gestionnaire ViceHook reçoit toujours le bouton physique pour les options.
inline void blockMenuInput() {
    blockGameInput(VH_BLOCK_PAD_NAV);
    blockGameKey(VK_GAMEPAD_X);
    blockGameKey(VK_GAMEPAD_Y);
    for (int group : {0, 2}) {
        PAD::DISABLE_CONTROL_ACTION(group, 0xFBD7B3E6u, TRUE); // INPUT_GAME_MENU_OPTION
        PAD::DISABLE_CONTROL_ACTION(group, 0x6DB8C62Fu, TRUE); // INPUT_FRONTEND_X
        PAD::DISABLE_CONTROL_ACTION(group, 0x7C0162C0u, TRUE); // INPUT_FRONTEND_Y
        PAD::DISABLE_CONTROL_ACTION(group, 0xCEFD9220u, TRUE); // INPUT_ENTER (Y / F)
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
                       : "[GarageLibre] remplacement de texture indisponible, essai sur l’écran du téléphone");
    }
    int screenLogo() const { return !attempts && !key && !swapId ? logo : -1; }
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

// Le jeu peut envoyer plusieurs messages entre deux images. Conserver leur
// ordre, y compris une sortie suivie d'un retour sur la même icône.
struct Events {
    bool ours = false, fresh = false, left = false, chosen = false, other = false;
    uint32_t item = 0;
};
inline Events events;
inline std::mutex eventLock;
inline Events takeEvents() {
    std::lock_guard lock(eventLock);
    const Events copy = events;
    events = {copy.ours};
    return copy;
}

// Aucune attente de script, lecture du téléphone ou action de jeu sous le verrou.
inline void observe(uint64_t, const uint64_t* args, int count, const uint64_t* result) {
    if (!args || count < 2 || !result || !(result[0] & 255) ||
        uint32_t(args[0]) != channel || !args[1]) return;
    uint64_t event[2]{};
    if (!memRead(reinterpret_cast<const void*>(args[1]), event, sizeof event)) return;
    const auto kind = uint32_t(event[0]), value = uint32_t(event[1]);
    if (kind != focus && kind != selectItem) return;
    std::lock_guard lock(eventLock);
    if (kind == focus && value == tile) {
        events.ours = events.fresh = true;
        events.item = tile;
    } else if (kind == focus || value == exitScreen) { // TEMP_EXIT_SCREEN, fermeture ou retour
        events = {};
        events.left = true;
        if (kind == focus) events.item = value;
    } else if (events.ours) {
        if (value == launch) events.chosen = true;
        else events.other = true;
    } else {
        events.item = 0;
        events.left = true;
    }
}

// Sans DirectStorage, la texture du jeu reste intacte. Sur la grille standard,
// ViceHook ajoute notre tuile après les applications du jeu, dont Réglages
// est la dernière. Ne rien superposer sur une page interne ou inconnue.
struct Grid {
    using Read = int (*)(uint32_t*, int);
    Read read = nullptr;
    std::array<uint32_t, 16> apps{};
    uint32_t focused = 0;
    int count = 0;
    bool started = false;
    uint64_t retryAt = 0;

    void update(uint64_t now, int shown, bool rebuilt, const Events& e) {
        if (!started) {
            started = true;
            auto module = GetModuleHandleW(L"ViceHook.dll");
            if (module) read = std::bit_cast<Read>(GetProcAddress(module, "phoneHomeApps"));
            // Démarrer la lecture avant même la première ouverture.
            if (!read || read(nullptr, 0) < 0) {
                read = nullptr;
                logLine("[GarageLibre] grille du téléphone indisponible pour l’icône");
            }
        }
        if (!read) return;
        if (rebuilt) { count = 0; focused = 0; retryAt = 0; }
        if (e.fresh || e.left) focused = e.item;
        if (e.other || shown <= 0) focused = 0;
        if (!focused || count || now < retryAt) return;
        retryAt = now + 250;
        const int n = read(apps.data(), int(apps.size()));
        if (n > 0 && n < int(apps.size()) && apps[n - 1] == 0xA4FEB6F7u) {
            count = n;
            logLine(("[GarageLibre] grille du téléphone, icône Car Slots en position " + std::to_string(n + 1)).c_str());
        } else if (n < 0 || n >= int(apps.size())) {
            retryAt = UINT64_MAX;
            logLine("[GarageLibre] grille du téléphone non prise en charge, icône par défaut");
        }
    }
    bool home() const {
        return count && focused && (focused == tile ||
            std::find(apps.begin(), apps.begin() + count, focused) != apps.begin() + count);
    }
};

// ViceHook 0.24+ peut peindre le nom à l'emplacement des légendes du jeu.
// La couche est facultative et ne doit jamais conditionner l'ouverture.
struct Caption {
    BOOL (*open)() = nullptr;
    BOOL (*show)(int) = nullptr;
    int (*begin)(int) = nullptr;
    void (*end)() = nullptr;
    void (*release)(int) = nullptr;
    int layer = 0, drawnSlot = -1;
    bool visible = false, named = false, reported = false, appShown = false;

    void init() {
        auto module = GetModuleHandleW(L"ViceHook.dll");
        if (!module || getHookVersion() < 0x001800) return;
        open = std::bit_cast<decltype(open)>(GetProcAddress(module, "phoneScreenOpen"));
        show = std::bit_cast<decltype(show)>(GetProcAddress(module, "phoneScreenShow"));
        begin = std::bit_cast<decltype(begin)>(GetProcAddress(module, "layerBegin"));
        end = std::bit_cast<decltype(end)>(GetProcAddress(module, "layerEnd"));
        release = std::bit_cast<decltype(release)>(GetProcAddress(module, "layerFree"));
        if (open) open(); // Commence l'observation avant la première ouverture.
    }
    // Une seule couche par plugin. Quand l'application prend la main, invalider
    // le cache de la tuile pour que le prochain accueil retrouve son dessin.
    template<class Paint>
    bool displayApp(Paint paint) {
        if (!show || !begin || !end || !release) return false;
        const int recording = begin(layer);
        if (recording <= 0) return display(false);
        layer = recording;
        try {
            paint();
        } catch (...) {
            end();
            throw;
        }
        end();
        drawnSlot = -1;
        named = false;
        if (!visible) visible = show(layer) != FALSE;
        appShown = visible;
        return visible;
    }
    void hideApp() {
        if (appShown) display(false);
    }
    bool display(bool wanted, int logo = -1, int slot = -1) {
        if (!wanted && slot < 0) {
            if (visible) show(0);
            appShown = visible = false;
            return false;
        }
        if (!show || !begin || !end || !release) return false;
        // Une seule couche par écran. La réenregistrer uniquement si la tuile
        // ou la légende change, y compris en passant sur une autre application.
        if (!layer || drawnSlot != slot || named != wanted) {
            const int recording = begin(layer);
            if (recording <= 0) return display(false);
            layer = recording;
            if (slot >= 0) {
                // Centres relevés sur l'écran 512 × 1024 du jeu, quatre colonnes.
                const float x = 100.f + 104.f * float(slot % 4);
                const float y = 384.f + 117.f * float(slot / 4);
                drawImage(logo, (x - 39.f) / 512.f, (y - 39.f) / 1024.f, 78.f / 512.f, 78.f / 1024.f, 1.f);
            }
            if (wanted) {
                constexpr uint32_t background = 0x112124ED;
                drawRect(0.35f, 0.85f, 0.30f, 0.055f, background);
                for (float edge : {0.33f, 0.65f})
                    drawRect(edge, 0.861f, 0.02f, 0.033f, background);
                drawText("Car Slots", 0.5f, 0.864f, 0.025f, 0xFFFFFFFF, 1);
            }
            end();
            named = wanted;
            drawnSlot = slot;
        }
        if (!visible) {
            visible = show(layer) != FALSE;
            if (!visible) show = nullptr;
        }
        if (visible && slot >= 0 && !reported) {
            reported = true;
            logLine("[GarageLibre] icône sur écran du téléphone active");
        }
        return visible && named;
    }
    void shutdown() {
        display(false);
        if (layer) release(layer);
        layer = 0;
    }
};

enum class Launch { none, event, button };
struct Home {
    Caption caption;
    Grid grid;
    int lastShown = 0;
    uint64_t since = 0, pressedAt = 0;
    bool sawScreen = false, sawPhone = false, hint = false, screen = false;

    Launch tick(uint64_t now, bool ready, bool accept, bool cancel, int logo = -1) {
        if (!enabled) return Launch::none;
        const int shown = phoneAppShown(tile); // Compteur de grilles, pas un test de visibilité.
        const auto e = takeEvents();
        if (logo >= 0) grid.update(now, shown, shown != lastShown, e);
        if (shown != lastShown) {
            if (!lastShown && shown > 0) logLine("[GarageLibre] icône affichée pour la première fois");
            lastShown = shown;
            since = pressedAt = 0;
        }
        if (e.left || !e.ours || shown <= 0) since = pressedAt = 0;
        if (e.fresh && shown > 0 && !since) {
            since = now;
            sawScreen = sawPhone = false;
            logLine(("[GarageLibre] focus Car Slots, accueil=" + std::to_string(shown)).c_str());
        }
        const bool drawIcon = logo >= 0 && grid.home();
        screen = (since || drawIcon || caption.appShown || !ready) && caption.open && caption.open();
        if (screen) sawScreen = true;
        const bool active = since && (screen || (!sawScreen &&
            PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(PLAYER::PLAYER_PED_ID(), FALSE)));
        // Une transition ouvert -> fermé invalide le focus. Sans signal
        // de visibilité fiable, seul l'événement explicite peut ouvrir la liste.
        if (active) sawPhone = true;
        else if (sawPhone) since = pressedAt = 0;

        Launch result = Launch::none;
        if (!ready || !since || cancel) pressedAt = 0;
        else if (e.chosen) result = Launch::event;
        else if (e.other || !active) {
            if (accept) logLine(e.other ? "[GarageLibre] accès téléphone ignoré, autre action"
                                       : "[GarageLibre] accès téléphone ignoré, écran non détecté");
            pressedAt = 0;
        } else {
            // Laisser arriver ITEM_SELECTED ou une perte de focus avant de
            // traiter le bouton seul. Ne pas rejouer un appui après une pause.
            if (accept) pressedAt = now;
            if (pressedAt && now - pressedAt > 350) pressedAt = 0;
            if (pressedAt && now - pressedAt >= 65 && now - since >= 100)
                result = Launch::button;
        }
        if (result != Launch::none) pressedAt = 0;
        const bool stable = ready && !cancel && active && since && now - since >= 140 && result == Launch::none;
        const bool named = !caption.appShown && caption.display(stable && screen, logo, screen && drawIcon ? grid.count : -1);
        hint = stable && !named;
        return result;
    }
};

inline bool install() {
    {
        std::lock_guard lock(eventLock);
        events = {};
    }
    enabled = getHookFeature("phoneAppAdd") == 1 && nativeWatch(poll, observe)
              && phoneAppAdd(tile, defaultIcon);
    return enabled;
}
inline void remove() {
    if (enabled) phoneAppRemove(tile);
    enabled = false;
}
} // namespace gl::phone
