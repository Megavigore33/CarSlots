#pragma once
#include "storage.hpp"
#include <bit>
#include <fstream>
#include <unordered_map>
#include <unordered_set>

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
    std::unordered_map<uint64_t, std::string> labels;
    std::unordered_map<uint64_t, std::string> pictures;
    std::unordered_set<uint64_t> cars;
    // Exceptions du catalogue 1.0.2.1 relevées par Kerosene (vpreview.cpp).
    static std::string pictureName(const std::string& model) {
        static const std::unordered_map<std::string, std::string> aliases{
            {"cometretro","comet_retro"}, {"italirsx","itali_rsx"}, {"wymankitcar","wyman_kitcar"},
            {"216cstreamer","216c_streamer"}, {"comet7","comet7_excon_motel_salton_preset1"},
            {"gauntlet5","gauntlet5_excon_shippingcontainer_preset1"},
            {"tulip2","tulip2_cmp_s4s_importgarage_preset01"},
            {"baller8","baller8_unique_washingtonbeach_black_preset1"},
            {"coastguard","coastguard_police"}, {"polmav","polmav_unique_policespecial_preset1"},
            {"digger","digger_bucket"}, {"taco","taco_truck"}, {"inflatableflamingo","flamingo"}
        };
        auto it = aliases.find(model);
        const auto key = modelKey("grid_sml_l_veh_" + (it == aliases.end() ? model : it->second));
        auto digits = hex(key);
        return "game-preview:v/" + std::string(16 - digits.size(), '0') + digits;
    }
public:
    void load(const fs::path& path) {
        // Facultatif, en lecture seule. La sélection des modèles ne dépend pas du catalogue.
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line.front() == '#' || line.size() > 4096) continue;
            const size_t first = line.find('|');
            if (first == line.npos) continue;
            const auto second = line.find('|', first + 1);
            auto model = line.substr(first + 1, second - first - 1);
            if (model.empty()) continue;
            uint64_t key = modelKey(model);
            if (second != line.npos) {
                size_t third = line.find('|', second + 1);
                auto id = std::string_view(line).substr(second + 1, third - second - 1);
                if (id.starts_with("0x") || id.starts_with("0X")) id.remove_prefix(2);
                if (!id.empty() && !parseHex(id, key)) continue;
            }
            pictures.try_emplace(key, pictureName(model));
            const auto group = std::string_view(line).substr(0, first);
            if (group == "Coupes & Sedans" || group == "Muscle" || group == "Super" || group == "Sports"
                || group == "Sports Classics" || group == "SUVs & Pickups") cars.insert(key);
            size_t title = line.find("|title=");
            if (title != line.npos) {
                title += 7;
                model = line.substr(title, line.find(';', title) - title);
            }
            if (!model.empty()) labels.try_emplace(key, model);
        }
    }
    bool car(uint64_t model) const { return cars.contains(model); }
    std::string get(uint64_t model) const {
        auto it = labels.find(model);
        return it == labels.end() ? "0x" + hex(model) : it->second;
    }
    std::string picture(uint64_t model) const {
        auto it = pictures.find(model);
        return it == pictures.end() ? "" : it->second;
    }
};
} // namespace gl
