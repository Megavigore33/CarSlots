#pragma once
#include "loot.hpp"
#include <natives.h>
#include <cstring>

// Real Garages VI, korpsicle (MIT, vendor/LICENSE-Real-Garages-VI.txt).
// plugin/rgvi_loadout.cpp et docs/research/trunk-stash.md, ef48274.
// Les bits concernent le menu Équipement. Ne pas toucher à la fiche personnelle,
// à la définition globale du modèle ni à l'inventaire de Jason ou Lucia.
namespace gl::trunk {
// 1.0.2.1. Le décorateur est aussi posé sur la dernière voiture utilisée.
// Le véhicule personnel a un lien vers un objet de l'inventaire du personnage
// (Real Garages VI, trunk-stash, labs 12 et 17). Cet inventaire est indépendant
// de l'inventaire du coffre. Les deux contrôles ci-dessous sont en lecture seule.
struct Registration {
    static constexpr uint32_t unread = 0x7FFFFFFFu;
    bool marked = false;
    uint32_t inventory = unread;
    bool item = false;
    int personal = 0, temporary = 0;

    bool temporaryIcon() const { return temporary && temporary != personal; }
    bool protectedCar() const {
        // Si les deux recherches rendent la même icône, elle ne distingue
        // pas les deux états. Un lien personnel réel est toujours prioritaire.
        if (personal && personal != temporary) return true;
        if (inventory == unread) return marked && !temporaryIcon();
        if (!inventory || inventory == UINT32_MAX) return false;
        if (item && (inventory == 0xC0000002u || inventory == 0xC0000003u)) return true;
        return marked && !temporaryIcon() && item;
    }
    bool transient() const {
        return !protectedCar() && (marked || temporaryIcon());
    }
};
inline Registration registration(Vehicle v) {
    constexpr int marker = 0x05C88851;
    Registration state;
    state.marked = DECORATOR::DECOR_EXIST_ON(v, marker) && DECORATOR::DECOR_GET_BOOL(v, marker);
    // _GET_INFO_FOR_ITEM_ON_ENTITY : identifiant d'inventaire sur 32 bits,
    // puis GUID de 16 octets. Le jeu renvoie 0 ou -1 en l'absence de lien.
    alignas(16) Guid guid{};
    vh::invoke<void>(0x55B7A478431ADA8Full, v, &state.inventory, &guid);
    state.item = guid.valid();
    state.personal = HUD::GET_BLIP_FROM_ENTITY(v, 0xD5287ECCu); // BLIP_STYLE_PERSONAL_VEHICLE
    state.temporary = HUD::GET_BLIP_FROM_ENTITY(v, 0x41B6ED57u); // BLIP_STYLE_TEMPORARY_VEHICLE
    return state;
}
inline bool official(Vehicle v) { return registration(v).protectedCar(); }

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
