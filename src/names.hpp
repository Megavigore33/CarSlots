#pragma once
#include "catalog.hpp"
#include "storage.hpp"
#include <bit>
#include <unordered_map>

namespace gl {
// Clé du catalogue des véhicules. MurmurHash3 x64 128, seed 0, moitié basse.
// Algorithme public d'Austin Appleby. Les clés lues en jeu restent sur 64 bits.
inline uint64_t modelKey(std::string name) {
    for (char& c : name) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    constexpr uint64_t c1 = 0x87c37b91114253d5ULL, c2 = 0x4cf5ad432745937fULL;
    uint64_t a = 0, b = 0;
    for (size_t i = 0; i < name.size(); i += 16) {
        uint64_t left = 0, right = 0;
        const size_t count = std::min<size_t>(16, name.size() - i);
        memcpy(&left, name.data() + i, std::min<size_t>(8, count));
        if (count > 8) memcpy(&right, name.data() + i + 8, count - 8);
        a ^= std::rotl(left * c1, 31) * c2;
        if (count == 16) a = (std::rotl(a, 27) + b) * 5 + 0x52dce729;
        b ^= std::rotl(right * c2, 33) * c1;
        if (count == 16) b = (std::rotl(b, 31) + a) * 5 + 0x38495ab5;
    }
    const auto finish = [](uint64_t x) {
        x = (x ^ (x >> 33)) * 0xff51afd7ed558ccdULL;
        x = (x ^ (x >> 33)) * 0xc4ceb9fe1a85ec53ULL;
        return x ^ (x >> 33);
    };
    b ^= name.size();
    a = (a ^ name.size()) + b;
    return finish(a) + finish(a + b);
}

class Names {
    std::unordered_map<uint64_t, const VehicleModel*> models;

    const VehicleModel* find(uint64_t model) const {
        const auto it = models.find(model);
        return it == models.end() ? nullptr : it->second;
    }
public:
    // Construire l'index une fois à l'initialisation du script, hors DllMain.
    size_t load() {
        models.reserve(std::size(vehicleModels));
        for (const auto& row : vehicleModels) models.emplace(modelKey(row.code), &row);
        return models.size();
    }
    bool car(uint64_t model) const {
        const auto* row = find(model);
        return row && row->car;
    }
    std::string get(uint64_t model) const {
        if (const auto* row = find(model)) return row->title;
        return "0x" + hex(model);
    }
    std::string picture(uint64_t model) const {
        const auto* row = find(model);
        if (!row) return {};
        const auto suffix = row->picture ? row->picture : row->code;
        const auto digits = hex(modelKey(std::string("grid_sml_l_veh_") + suffix));
        return "game-preview:v/" + std::string(16 - digits.size(), '0') + digits;
    }
};
} // namespace gl
