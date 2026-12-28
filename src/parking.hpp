#pragma once
// Inclus dans game.hpp après les utilitaires de véhicule.
// Les références des entités sont propres à une session. On ne conserve que
// les indices permettant de reconnaître une voiture rendue par un parking.
struct Parking {
    using List = int (*)(int, Entity*, int);
    using Plate = BOOL (*)(Vehicle, char*, int);
    List list = nullptr;
    Plate plate = nullptr;
    struct Spot {
        uint64_t model = 0, number = 0;
        uint32_t parts = 0;
        int x = 0, y = 0, z = 0;
        Vector3 pos() const { return {x * .1f, y * .1f, z * .1f}; }
        bool nearSpot(Vector3 p, float radius, float height) const {
            const auto a = pos();
            return std::abs(p.z - a.z) <= height && std::hypot(p.x - a.x, p.y - a.y) <= radius;
        }
    };
    std::array<Spot, capacity> spots{};
    std::array<Vehicle, capacity> candidate{};
    fs::path path;
    std::string original;
    uint64_t due = 0;
    bool dirty = false;

    static uint32_t fingerprint(std::vector<uint32_t> parts) {
        std::erase_if(parts, game::tracker);
        if (parts.size() < 8) return 0;
        std::sort(parts.begin(), parts.end());
        return checksum({reinterpret_cast<const char*>(parts.data()), parts.size() * sizeof(uint32_t)});
    }
    uint64_t number(Vehicle v) const {
        char text[10]{};
        if (!plate || !plate(v, text, sizeof text)) return 0;
        uint64_t code = 0;
        int letters = 0;
        for (char c : text) {
            if (!c) break;
            if (c == ' ') continue;
            if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
            if (++letters > 8 || ((c < 'A' || c > 'Z') && (c < '0' || c > '9'))) return 0;
            code = (code << 8) | uint8_t(c);
        }
        return letters >= 4 && code != 0x424F425255ull ? code : 0; // plaque générique BOB RU
    }
    std::string bytes() const {
        std::string data = "CarSlotsParking 1\n";
        for (int i = 0; i < capacity; ++i) {
            const auto& s = spots[i];
            if (s.model) data += std::to_string(i + 1) + " " + hex(s.model) + " " + hex(s.number)
                + " " + hex(s.parts) + " " + std::to_string(s.x) + " " + std::to_string(s.y) + " "
                + std::to_string(s.z) + "\n";
        }
        return data + "#" + hex(checksum(data)) + "\n";
    }
    bool load(const fs::path& dir, const Store& store) {
        path = dir / L"parking.glp";
        const auto state = Store::read(path, original);
        if (state == Store::Read::missing) return true;
        if (state != Store::Read::ok || original.size() > 8192) return false;
        std::istringstream stream(original);
        std::string line;
        if (!std::getline(stream, line)) return false;
        while (std::getline(stream, line) && !line.starts_with('#')) {
            Spot s;
            std::istringstream row(line);
            int id;
            if (!(row >> id >> std::hex >> s.model >> s.number >> s.parts >> std::dec >> s.x >> s.y >> s.z)
                || id < 1 || id > capacity || !s.model || !game::sane(s.pos())) return false;
            spots[id - 1] = s;
        }
        if (bytes() != original) return false;
        for (int i = 0; i < capacity; ++i)
            if (store[i].model != spots[i].model) clear(i);
        return true;
    }
    void init(const fs::path& dir, const Store& store) {
        auto dll = GetModuleHandleW(L"ViceHook.dll");
        if (!dll || !store.canWrite()) return;
        list = std::bit_cast<List>(GetProcAddress(dll, "worldGetAll"));
        plate = std::bit_cast<Plate>(GetProcAddress(dll, "vehiclePlateGet"));
        if (!list || !plate || !load(dir, store)) {
            list = nullptr;
            log("parking indisponible, vérifier ViceHook et parking.glp");
        } else log("suivi du stationnement actif");
    }
    void clear(int slot) {
        if (spots[slot].model) dirty = true;
        spots[slot] = {};
        candidate[slot] = {};
    }
    void flush() {
        if (!list || !dirty) return;
        std::string previous;
        const auto state = Store::read(path, previous);
        auto next = bytes();
        if ((original.empty() ? state != Store::Read::missing : state != Store::Read::ok || original != previous)
            || !Store::atomicWrite(path, next)) {
            list = nullptr;
            candidate.fill({});
            return log("parking.glp modifié ou inaccessible, suivi suspendu");
        }
        original = std::move(next);
        dirty = false;
    }
    void remember(int slot, Vehicle v, uint64_t model) {
        if (!list || !game::matches(v, model) || trunk::official(v) || !ENTITY::IS_ENTITY_VISIBLE(v)
            || ENTITY::IS_ENTITY_ATTACHED(v) || ENTITY::IS_ENTITY_IN_AIR(v)
            || !(std::abs(ENTITY::GET_ENTITY_SPEED(v)) < .45f)) return;
        const auto p = ENTITY::GET_ENTITY_COORDS(v, FALSE);
        if (!game::sane(p)) return;
        const auto id = number(v);
        auto& s = spots[slot];
        if (s.model == model && s.nearSpot(p, .75f, .6f) && (!id || id == s.number)) return;
        std::vector<uint32_t> parts;
        if (!game::readParts(v, parts) || parts.empty()) return;
        const auto stamp = fingerprint(parts);
        if (!stamp && !id) return;
        s = {model, id, stamp, int(std::round(p.x * 10)), int(std::round(p.y * 10)), int(std::round(p.z * 10))};
        dirty = true;
        log("stationnement enregistré emplacement=" + std::to_string(slot + 1) + " modèle=" + hex(model)
            + (id ? " avec plaque" : " sans plaque"));
    }
    // Une plaque différente exclut le véhicule. Sans plaque exploitable, exiger
    // la même place et toutes les pièces, y compris leurs multiplicités.
    bool match(int slot, Vector3 p, uint64_t id, uint32_t parts) const {
        const auto& s = spots[slot];
        if (s.number) return s.number == id && s.nearSpot(p, 14.f, 3.f);
        return s.parts && s.parts == parts && s.nearSpot(p, 2.5f, 1.8f);
    }
};
