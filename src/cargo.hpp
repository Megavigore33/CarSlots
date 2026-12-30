#pragma once
#include "inventory.hpp"

// Lecture seule, via les natives d'inventaire de xboxsx-930. Un GUID est
// local à l'inventaire vivant. Ne jamais le réinjecter dans une autre partie.
namespace gl::trunk {
// Résultats de INVENTORY_GET_INVENTORY_ITEM et _INVENTORY_GET_INVENTORY_ITEM_CHILD.
// Sur 1.0.2.1 (3EA7E90 et 3EA7FC0), +24h reçoit la clé d'emplacement
// de l'objet et +30h reçoit sa quantité sur 64 bits (objet interne +18h).
struct alignas(16) Item {
    Guid id;
    uint32_t key = 0;
    Guid parent;
    uint32_t slotKey = 0;
    uint8_t opaque[8]{};
    int64_t quantity = 0;
    uint32_t children = 0;
    uint8_t tail[4]{};
};
static_assert(sizeof(Item) == 0x40 && offsetof(Item, key) == 0x10
    && offsetof(Item, slotKey) == 0x24 && offsetof(Item, quantity) == 0x30 && offsetof(Item, children) == 0x38);

struct Manifest {
    int inventory = -1;
    unsigned count = 0;
    bool storage = false;
    bool complete = true;
    uint32_t container = 0;
    Guid trunkId;
    Contents bags;
    std::map<uint32_t, Guid> bagIds;
    bool readable() const {
        return storage && complete && trunkId.valid() && bags.size() == count
            && valid(bags, spaces(container));
    }
    std::string rows;
    std::vector<Guid> identities; // Comparaison en mémoire, y compris deux sacs identiques.
    bool operator==(const Manifest&) const = default;

    static int ownedInventory(Vehicle car, const Writer* engine, const char** diagnostic, bool* unallocated = nullptr) {
        const int inv = vh::invoke<int>(0xE4281958371DFEECull, car);
        if (!inv || inv == -1) {
            if (unallocated) *unallocated = true;
            if (diagnostic) *diagnostic = "inventaire non créé";
            return -1;
        }
        if (!vh::invoke<bool>(0x966C9177B27F5C85ull, inv)) {
            if (diagnostic) *diagnostic = "inventaire inactif";
            return -1;
        }
        if (vh::invoke<Entity>(0xB5AD4707FB5E74A2ull, inv) != car && (!engine || !engine->resolve(car, inv))) {
            if (diagnostic) *diagnostic = "propriétaire différent";
            return -1;
        }
        return inv;
    }

    static std::optional<Manifest> read(Vehicle car, const char** diagnostic = nullptr, const Writer* engine = nullptr,
                                        bool* unallocated = nullptr) {
        if (unallocated) *unallocated = false;
        const auto failed = [diagnostic](const char* reason) -> std::optional<Manifest> {
            if (diagnostic) *diagnostic = reason;
            return {};
        };
        if (!car.valid() || official(car)) return {};
        Manifest result;
        result.inventory = ownedInventory(car, engine, diagnostic, unallocated);
        if (result.inventory == -1) return {};
        auto& seen = result.identities;
        // 13 racines possibles. Un sac peut lui-même contenir d'autres objets.
        // Un échec de lecture ou une boucle invalide tout le relevé.
        for (int slot = 0; slot < 13; ++slot) {
            alignas(16) Guid root{};
            if (!vh::invoke<bool>(0x1CBF7518D855D957ull, result.inventory, slot, &root)) continue;
            if (!root.valid()) return failed("référence racine");
            if (std::find(seen.begin(), seen.end(), root) != seen.end()) continue;
            Item data{};
            if (!vh::invoke<bool>(0x3B546F7668FF1710ull, result.inventory, &root, &data, false)
                || data.id != root) return failed("lecture racine");
            if (!result.visit(data, slot, 0, seen)) return failed("hiérarchie des objets");
        }
        if (seen.empty()) return failed("aucune racine");
        if (ownedInventory(car, engine, diagnostic) != result.inventory) return failed("changement d’inventaire");
        return result;
    }
    bool write(const fs::path& directory, int slot, uint64_t model, const std::optional<Manifest>& last) const {
        if (directory.empty() || rows.empty()) return false;
        const auto number = std::to_string(slot + 1);
        auto report = "Car Slots / inventory observation only / no restore\nslot " + number
            + " model " + hex(model) + "\nroot depth item quantity children slotKey\n" + rows;
        if (last) report += "\nprevious observation for this vehicle\n" + last->rows;
        return Store::atomicWrite(directory / ("coffre-" + number + ".txt"), report);
    }
private:
    bool visit(Item& item, int slot, unsigned depth, std::vector<Guid>& seen, Bag* parentBag = nullptr) {
        if (depth > 6 || seen.size() >= 96 || !item.id.valid() || item.children > 64
            || std::find(seen.begin(), seen.end(), item.id) != seen.end()) return false;
        seen.push_back(item.id);
        // La racine et ses deux enfants permanents ne sont pas du butin.
        // On compte les objets directement dans le coffre, pas le contenu de
        // chaque sac. Types issus de Real Garages VI (trunk-stash, lab 26).
        Bag* bag = nullptr;
        if (depth == 1 && spaces(item.key)) {
            if (storage || item.slotKey != 0x23C538BE || item.quantity != 1) complete = false;
            container = item.key;
            trunkId = item.id;
            if (!storage) count = 0;
            storage = true;
            count += item.children;
        } else if (depth == 2 && storage && item.parent == trunkId) {
            if (item.quantity != 1 || !isBag(item.key) || !bagIds.emplace(item.slotKey, item.id).second) {
                complete = false;
            } else {
                bag = &bags[item.slotKey];
                bag->kind = item.key;
            }
        } else if (parentBag) {
            if (item.slotKey != insideBag || item.children || item.quantity < 1 || item.quantity > 99
                || !isLoot(item.key) || !parentBag->items.emplace(item.key, item.quantity).second) complete = false;
        } else if (depth && !storage) ++count;
        rows += std::to_string(slot) + " " + std::to_string(depth) + " " + hex(item.key) + " "
            + std::to_string(item.quantity) + " " + std::to_string(item.children) + " " + hex(item.slotKey) + "\n";
        for (uint32_t i = 0; i < item.children; ++i) {
            Item child{};
            if (!vh::invoke<bool>(0xD4C7C4BB3265B7A0ull, inventory, &item.id, i, &child)
                || child.parent != item.id || !visit(child, slot, depth + 1, seen, bag)) return false;
        }
        return true;
    }
};
} // namespace gl::trunk
