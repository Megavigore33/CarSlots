#pragma once
#include "loot.hpp"
#include "trunk.hpp"

// Construction d'un ajout ciblé dans l'inventaire du véhicule (1.0.2.1).
// D'après le chemin de transaction de ViceHook, src/spawn.cpp, 6ae555e
// (Ethan Aldrich, MIT, vendor/vicehook/LICENSE) et le transfert du jeu
// 0x2EDF3B0. Ce dernier ouvre directement la destination trouvée dans
// le gestionnaire d'inventaires. Aucun accès au portefeuille du personnage.
namespace gl::trunk {
struct Addition {
    Guid parent;
    uint32_t parentKey = 0, place = 0, key = 0;
    int64_t amount = 0;
    bool allowed() const {
        if (!parent.valid()) return false;
        if (place == insideBag) return isBag(parentKey) && isLoot(key) && amount > 0 && amount <= 99;
        const auto n = spaces(parentKey);
        return n && std::find(places, places + n, place) != places + n && isBag(key) && amount == 1;
    }
};
enum class Submitted { accepted, rejected, uncertain };
struct Writer {
    using Ptr = uint8_t*;
    Ptr const* manager = nullptr;
    Ptr (*lookup)(Ptr, uint32_t) = nullptr;
    void* (*entity)(const uint8_t*) = nullptr;
    Ptr (*item)(Ptr, const uint64_t*) = nullptr;
    Ptr (*begin)(Ptr, uint32_t, uint8_t, uint32_t) = nullptr;
    void (*make)(void*, uint32_t, int64_t, const uint64_t*, uint32_t, uint8_t, uint32_t,
                 const void*, uint64_t, uint8_t) = nullptr;
    void (*push)(Ptr, void*, uint8_t) = nullptr;
    void (*destroy)(void*) = nullptr;
    void (*commit)(Ptr, uint32_t*, Ptr*) = nullptr;
    const void* noItem = nullptr;
    const uint32_t* invalid = nullptr;
    const char* phase = "indisponible";

    bool init() {
        *this = {};
        if (getGameVersion() != build) return false;
        size_t size = 0;
        auto* base = static_cast<uint8_t*>(getGameImage(&size));
        if (!base || size < 0xABB6910 || !Api::match(base + Api::entityAt, Api::entityBytes)) return false;
        // Vérifier chaque fonction avant d'en autoriser la première utilisation.
        const auto check = [base](size_t at, const uint8_t (&signature)[12]) {
            return Api::match(base + at, signature);
        };
        if (!check(0xB44D50, {0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x48,0x8D,0xB1,0x00,0x78})
            || !check(0x5416470, {0x48,0x83,0x3A,0x00,0x74,0x18,0x48,0x83,0x7A,0x08,0x00,0x49})
            || !check(0x2EC2410, {0x48,0x83,0xEC,0x28,0x89,0xD0,0x48,0x8D,0x54,0x24,0x27,0x44})
            || !check(0x2EBA520, {0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x48})
            || !check(0x15A4F20, {0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xEC,0x18,0x02,0x00,0x00})
            || !check(0xBFE920, {0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x48})
            || !check(0xDAABA0, {0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x48,0x89,0xD6,0x49,0x8B})) return false;
        manager = reinterpret_cast<Ptr const*>(base + 0xA922BD8);
        lookup = reinterpret_cast<decltype(lookup)>(base + 0xB44D50);
        entity = reinterpret_cast<decltype(entity)>(base + Api::entityAt);
        item = reinterpret_cast<decltype(item)>(base + 0x5416470);
        begin = reinterpret_cast<decltype(begin)>(base + 0x2EC2410);
        make = reinterpret_cast<decltype(make)>(base + 0x2EBA520);
        push = reinterpret_cast<decltype(push)>(base + 0x15A4F20);
        destroy = reinterpret_cast<decltype(destroy)>(base + 0xBFE920);
        commit = reinterpret_cast<decltype(commit)>(base + 0xDAABA0);
        noItem = base + 0xABB6900;
        invalid = reinterpret_cast<const uint32_t*>(base + 0xAB3CD80);
        return true;
    }
    // Deux références de script peuvent désigner la même entité. Le contrôle
    // inverse de l'inventaire doit retrouver exactement le pointeur du véhicule.
    Ptr resolve(Vehicle v, int inventory) const {
        if (!manager || !v.valid() || inventory == -1 || !inventory) return nullptr;
        alignas(16) Vehicle handle = v;
        __try {
            auto* owner = static_cast<Ptr>(entity(reinterpret_cast<const uint8_t*>(&handle)));
            if (!owner || owner[0x30] != 2 || !*manager) return nullptr;
            Ptr inv = lookup(*manager, uint32_t(inventory));
            if (!inv || *reinterpret_cast<Ptr*>(inv + 0x130) != owner) return nullptr;
            return inv;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    Submitted add(Vehicle v, int inventory, const Addition& row, uint32_t& receipt) {
        phase = "destination";
        if (!invalid || !row.allowed() || official(v)
            || vh::invoke<int>(0xE4281958371DFEECull, v) != inventory) return Submitted::rejected;
        Ptr inv = resolve(v, inventory);
        if (!inv) return Submitted::rejected;
        return submit(inv, row, receipt);
    }
    Submitted submit(Ptr inv, const Addition& row, uint32_t& receipt) {
        // Le VM découpe chaque mot de 64 bits en poids fort puis faible.
        const auto* w = row.parent.words;
        alignas(16) uint64_t parent[2]{(uint64_t(w[0]) << 32) | w[1], (uint64_t(w[2]) << 32) | w[3]};
        alignas(16) uint8_t request[0x200]{};
        constexpr uint32_t pickup = 0xBC9403C8;
        __try {
            phase = "parent";
            auto* storage = *reinterpret_cast<Ptr*>(inv + 0x10);
            auto* entry = storage ? item(storage, parent) : nullptr;
            if (!entry) return Submitted::rejected;
            auto* info = *reinterpret_cast<Ptr*>(entry + 0x38);
            if (!info || *reinterpret_cast<uint32_t*>(info + 8) != row.parentKey) return Submitted::rejected;
            phase = "ouverture";
            auto* tx = begin(inv, pickup, 0, 0);
            if (!tx) return Submitted::rejected;
            phase = "ajout";
            make(request, row.key, row.amount, parent, row.place, 0, pickup, noItem, 0, 1);
            push(tx, request, 0);
            destroy(request);
            if (!*reinterpret_cast<uint32_t*>(tx + 0x16C)) {
                auto table = *reinterpret_cast<void***>(tx);
                reinterpret_cast<void (*)(Ptr, int)>(table[3])(tx, 1);
                return Submitted::rejected;
            }
            phase = "validation";
            const auto none = *invalid;
            receipt = none;
            commit(inv, &receipt, &tx);
            return receipt == none ? Submitted::rejected : Submitted::accepted;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            // Une exception peut survenir après envoi au moteur. Ne pas renvoyer.
            invalid = nullptr;
            return Submitted::uncertain;
        }
    }
};
} // namespace gl::trunk
