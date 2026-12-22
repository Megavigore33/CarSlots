#pragma once
#include "storage.hpp"
#include <natives.h>
#include <cstring>

// Real Garages VI, korpsicle (MIT, vendor/LICENSE-Real-Garages-VI.txt).
// plugin/rgvi_loadout.cpp et docs/research/trunk-stash.md, ef48274.
// Les bits concernent le menu Équipement. Ne pas toucher à la fiche personnelle,
// à la définition globale du modèle ni à l'inventaire de Jason ou Lucia.
namespace gl::trunk {
inline bool official(Vehicle v) {
    constexpr int registered = 0x05C88851;
    return DECORATOR::DECOR_EXIST_ON(v, registered) && DECORATOR::DECOR_GET_BOOL(v, registered);
}

enum class Kind { other, car, bike };
inline Kind kind(uint64_t key) {
    // ragetools/vi-natives, xboxsx-930. Le modèle occupe une cellule entière.
    if (vh::invoke<bool>(0xDEDA33888CCE42E0ull, key) || vh::invoke<bool>(0xD7CA5AE9D45F5198ull, key)
        || vh::invoke<bool>(0xEAFCEB0E8164EABFull, key)) return Kind::bike;
    // Sur 1.0.2.1 la native étiquetée « car » (0x6241...) ne teste que
    // le type 5. Le test voisin (0x213BDB0) couvre le type 0 des berlines.
    return vh::invoke<bool>(0x53852E42645E00E9ull, key) ? Kind::car : Kind::other;
}

struct Api {
    void* (*entity)(const uint8_t*) = nullptr;
    uint8_t* (*component)(uint32_t) = nullptr;
    const char* issue = nullptr;
    static constexpr size_t entityAt = 0x007BA630, componentAt = 0x04EB3780;
    static constexpr uint8_t entityBytes[] = {
        0x56,0x48,0x83,0xEC,0x20,0xE8,0x96,0xCC,0xC7,0xFF,0x48,0x85,0xC0,
        0x74,0x1E,0x48,0x89,0xC6,0x48,0x8B,0x00,0xBA,0xF1,0xD2,0x1D,0x29};
    static constexpr uint8_t componentBytes[] = {
        0xB8,0x11,0x05,0x00,0x00,0x48,0x8D,0x15,0x24,0xBC,0xD0,0x05,
        0xC4,0xE2,0x78,0xF7,0xC1,0x4C,0x69,0xC0,0x38,0x02,0x00,0x00};

    template<size_t N>
    static bool match(const uint8_t* addr, const uint8_t (&expected)[N]) {
        uint8_t actual[N]{};
        return memRead(addr, actual, N) && std::memcmp(actual, expected, N) == 0;
    }
    bool init() {
        *this = {};
        if (getGameVersion() != build) return false;
        size_t size = 0;
        auto* image = static_cast<uint8_t*>(getGameImage(&size));
        if (!image || size < componentAt + sizeof(componentBytes)
            || !match(image + entityAt, entityBytes) || !match(image + componentAt, componentBytes)) return false;
        entity = reinterpret_cast<decltype(entity)>(image + entityAt);
        component = reinterpret_cast<decltype(component)>(image + componentAt);
        return true;
    }
    // Repli sur la présence d'un vrai agencement de coffre du modèle vivant
    // quand les catégories du catalogue de natives sont incomplètes.
    Kind classify(Vehicle v, uint64_t model) {
        const auto type = kind(model);
        if (type != Kind::other || !entity || !v.valid()) return type;
        alignas(16) const Vehicle handle = v;
        __try {
            auto* e = static_cast<uint8_t*>(entity(reinterpret_cast<const uint8_t*>(&handle)));
            if (!e || e[0x30] != 2) return Kind::other;
            auto* info = *reinterpret_cast<const uint8_t* const*>(e + 0x20);
            if (info && *reinterpret_cast<const uint64_t*>(info + 0x60) == model
                && *reinterpret_cast<const uint32_t*>(info + 0x36C)) return Kind::car;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            logLine("[GarageLibre] coffre modèle inaccessible");
        }
        return Kind::other;
    }
    // Toujours résoudre la référence complète dans la fibre du jeu. Aucun pointeur
    // de composant ne survit à cet appel. Laisser les autres bits au moteur.
    bool apply(Vehicle v, uint64_t model, Kind type) {
        if (!entity || !component || !v.valid() || !model || type == Kind::other) return false;
        issue = "entité";
        alignas(16) const Vehicle handle = v;
        __try {
            auto* e = static_cast<uint8_t*>(entity(reinterpret_cast<const uint8_t*>(&handle)));
            if (!e || e[0x30] != 2) return false;
            issue = "modèle";
            auto* info = *reinterpret_cast<const uint8_t* const*>(e + 0x20);
            if (!info || *reinterpret_cast<const uint64_t*>(info + 0x60) != model) return false;
            issue = "composant";
            auto* lock = component(*reinterpret_cast<const uint32_t*>(e + 0x9C));
            if (!lock || (reinterpret_cast<uintptr_t>(lock) & 3)) return false;
            auto* menu = reinterpret_cast<volatile LONG*>(lock + 0x14);
            auto* gear = reinterpret_cast<volatile LONG*>(lock + 0x18);
            constexpr LONG loadout = 0x20000, swap = 0x2000, crate = 0x8;
            const LONG mask = type == Kind::bike ? swap : swap | crate;
            if ((*gear & mask) != mask) InterlockedOr(gear, mask);
            if (!(*menu & loadout)) InterlockedOr(menu, loadout);
            issue = "activation";
            if (!(*menu & loadout) || (*gear & mask) != mask) return false;
            issue = nullptr;
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            *this = {};
            logLine("[GarageLibre] coffre désactivé pour cette session, composant inaccessible");
            return false;
        }
    }
};
} // namespace gl::trunk
