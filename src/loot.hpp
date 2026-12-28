#pragma once
#include "storage.hpp"
#include <map>
#include <sstream>

namespace gl::trunk {
// Seules les définitions de catalogue survivent au chargement d'une partie.
// Les références d'entité et les GUID restent dans la mémoire du mod.
struct Guid {
    uint32_t words[4]{};
    bool operator==(const Guid&) const = default;
    bool valid() const { return (words[0] || words[1]) && (words[2] || words[3]); }
};
struct Bag {
    uint32_t kind = 0;
    std::map<uint32_t, int64_t> items;
    bool operator==(const Bag&) const = default;
};
using Contents = std::map<uint32_t, Bag>;

// SLOTID_TRUNK_SLOT_0 à _9, puis emplacement du contenu d'un sac.
// Types observés sur 1.0.2.1, recoupés avec Save Garage (engine/garage.py).
constexpr uint32_t places[] = {
    0x4161789E,0x334BDC73,0x56FC23D3,0x487186BE,0x7A26EA28,
    0x69D54985,0x0082F6E2,0xF2B8DB4E,0xA4F5BFC9,0xB566E0AB
};
constexpr uint32_t insideBag = 0xE2F17C38;
inline bool isBag(uint32_t key) {
    return key == 0x8C703474 || key == 0x970D49AE || key == 0x0F8B3AA4;
}
inline bool isLoot(uint32_t key) {
    constexpr uint32_t items[] = {
        0xFAEF2A6A,0x4D394EFD,0x0E75D177,0x20B875FC,0x38AA25DF,0xE60D02F5,
        0xC4068DE5,0x446B2FFD,0xBEFB879F,0x2344AD8C,0x1447376B,0x849EFA14,
        0xF0C21B48,0x961EDE90,0xC7E59BAC,0x8F07F1C7
    };
    return std::find(std::begin(items), std::end(items), key) != std::end(items);
}
inline unsigned spaces(uint32_t key) {
    switch (key) {
        case 0x37055C7C: return 2;
        case 0x53511513: return 4;
        case 0xD9F82267: return 6;
        case 0x151E18AE: return 8;
        case 0xC6986959: return 10;
        default: return 0;
    }
}
inline bool valid(const Contents& bags, unsigned limit = 10) {
    if (!limit || limit > std::size(places) || bags.size() > limit) return false;
    for (const auto& [place, bag] : bags) {
        if (!isBag(bag.kind) || std::find(places, places + limit, place) == places + limit) return false;
        for (const auto& [item, qty] : bag.items)
            if (!isLoot(item) || qty < 1 || qty > 99) return false;
    }
    return true;
}

inline std::string pack(int slot, uint64_t model, const Contents& bags) {
    auto data = "CarSlotsCargo 1 " + std::to_string(slot + 1) + " " + hex(bags.empty() ? 0 : model) + "\n";
    for (const auto& [place, bag] : bags) {
        data += hex(place) + " " + hex(bag.kind);
        for (const auto& [item, qty] : bag.items)
            data += " " + hex(item) + " " + std::to_string(qty);
        data += "\n";
    }
    return data + "#" + hex(checksum(data)) + "\n";
}
inline bool unpack(const std::string& bytes, int slot, uint64_t model, Contents& out) {
    if (bytes.empty() || bytes.size() > 8192 || !model) return false;
    std::istringstream file(bytes);
    std::string line;
    if (!std::getline(file, line)) return false;
    Contents parsed;
    while (std::getline(file, line) && !line.starts_with('#')) {
        std::istringstream row(line);
        std::string token;
        uint32_t place, kind;
        if (!(row >> token) || !parseHex(token, place) || !(row >> token) || !parseHex(token, kind)
            || parsed.contains(place) || parsed.size() >= 10) return false;
        auto& bag = parsed[place];
        bag.kind = kind;
        while (row >> token) {
            uint32_t item;
            int64_t qty;
            if (!parseHex(token, item) || !(row >> qty) || !bag.items.emplace(item, qty).second) return false;
        }
    }
    // Une comparaison canonique vérifie ensemble version, modèle, emplacement,
    // somme de contrôle, doublons, bornes et fin de fichier.
    if (!valid(parsed) || pack(slot, model, parsed) != bytes) return false;
    out = std::move(parsed);
    return true;
}

// Un seul fichier par emplacement, indépendant de vehicules.gl. Un relevé vide
// remplace aussi celui d'un sac vendu. Ne jamais relire l'ancien .txt en jeu.
struct Archive {
    // Invalide les compteurs du menu seulement après une écriture réussie.
    inline static uint64_t revision = 0;
    fs::path path;
    int slot = -1;
    uint64_t model = 0;
    Contents saved;
    std::string original;
    bool ok = false;

    bool open(const fs::path& folder, int index, uint64_t key) {
        *this = {};
        if (folder.empty() || !key || index < 0 || index >= capacity) return false;
        slot = index;
        model = key;
        path = folder / ("coffre-" + std::to_string(index + 1) + ".glc");
        const auto state = Store::read(path, original);
        ok = state == Store::Read::missing || (state == Store::Read::ok && unpack(original, slot, key, saved));
        return ok;
    }
    bool store(const Contents& bags) {
        if (!ok || !valid(bags)) return false;
        if (bags == saved) return true;
        struct Lock {
            HANDLE h;
            ~Lock() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
        } lock{CreateFileW((path.wstring() + L".lock").c_str(), GENERIC_WRITE | DELETE, 0,
                           nullptr, OPEN_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr)};
        if (lock.h == INVALID_HANDLE_VALUE) return false;
        if (!unchanged()) { ok = false; return false; }
        auto next = pack(slot, model, bags);
        if (!original.empty() && !Store::atomicWrite(path.wstring() + L".bak", original)) return false;
        if (!Store::atomicWrite(path, next)) return false;
        saved = bags;
        original = std::move(next);
        ++revision;
        return true;
    }
    bool unchanged() const {
        std::string bytes;
        const auto state = Store::read(path, bytes);
        return ok && (original.empty() ? state == Store::Read::missing :
            state == Store::Read::ok && original == bytes);
    }
};
} // namespace gl::trunk
