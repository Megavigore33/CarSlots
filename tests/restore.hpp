#pragma once
namespace restoretest {
using namespace gl;
using namespace gl::trunk;
using Ptr = Writer::Ptr;
alignas(16) inline uint8_t raw[0x200]{}, entry[0x50]{}, def[0x20]{}, transaction[0x180]{};
inline Ptr manager = raw;
inline uint32_t invalid = UINT32_MAX, submissions = 0, change = 0, quantity = 0;
inline bool reject = false;
inline constexpr Vehicle car{92, 93};
inline constexpr uint64_t model = 0xfc18bb001eeeab2full;

inline Writer fakeEngine() {
    Writer writer;
    writer.manager = &manager;
    writer.invalid = &invalid;
    writer.lookup = [](Ptr base, uint32_t id) -> Ptr {
        assert(base == raw && id == uint32_t(mockState()->inventory));
        return raw;
    };
    writer.entity = trunktest::resolve;
    *reinterpret_cast<Ptr*>(raw + 0x130) = trunktest::entityData;
    *reinterpret_cast<Ptr*>(raw + 0x10) = raw;
    *reinterpret_cast<Ptr*>(entry + 0x38) = def;
    writer.item = [](Ptr inv, const uint64_t* parent) -> Ptr {
        assert(inv == raw && parent[0] == (0x80ull << 32));
        assert(parent[1] == ((mockState()->items ? 4ull : 3ull) << 32));
        *reinterpret_cast<uint32_t*>(def + 8) = mockState()->items ? 0x0f8b3aa4 : 0x53511513;
        return entry;
    };
    writer.begin = [](Ptr inv, uint32_t reason, uint8_t, uint32_t) -> Ptr {
        assert(inv == raw && reason == 0xbc9403c8);
        return reject ? nullptr : transaction;
    };
    writer.make = [](void*, uint32_t key, int64_t amount, const uint64_t* parent, uint32_t place,
                     uint8_t, uint32_t, const void*, uint64_t, uint8_t) {
        assert(parent[1] == ((place == insideBag ? 4ull : 3ull) << 32));
        assert(place == (isBag(key) ? places[0] : insideBag));
        change = key;
        quantity = uint32_t(amount);
    };
    writer.push = [](Ptr tx, void*, uint8_t) { tx[0x16C] = 1; };
    writer.destroy = [](void*) {};
    writer.commit = [](Ptr inv, uint32_t* id, Ptr* tx) {
        assert(inv == raw && *tx == transaction);
        *id = ++submissions;
    };
    return writer;
}

inline void storedVehicleTest(const fs::path& dir) {
    auto& m = *mockState();
    Store store;
    store.open(dir);
    const Car sedan{model, {0xffff4321, 0x103, 0x104}};
    enum Scenario { reload, manual, missing, corrupt, changed, session, unknown };
    for (auto scenario : {reload, manual, missing, corrupt, changed, session, unknown}) {
        int slot = int(scenario);
        const auto number = std::to_string(slot + 1);
        m = Mock{};
        m.model = m.spawned = model;
        m.airborne = false;
        m.schafter = scenario != unknown;
        m.visible = true;
        m.items = m.spawns = 1;
        m.inventory = int(0xa20002c7u);
        m.installed = 2;
        assert(store.update(slot, sedan));
        Copies copies;
        copies.persist = scenario != session;
        copies.reports = dir;
        copies.record(slot, car, sedan);
        const auto id = copies.id(slot);
        assert(copies.inspect(slot, id) == 1);
        copies.recall(slot, id, store);
        assert(id && copies.storedId(slot) == id && !m.visible);
        Archive disk;
        assert(disk.open(dir, slot, model));
        assert(disk.saved.empty() == (scenario == session || scenario == unknown));
        if (scenario == missing) assert(fs::remove(disk.path));
        if (scenario == corrupt) std::ofstream(disk.path, std::ios::trunc) << "incomplet";
        if (scenario == changed) {
            auto other = disk.saved;
            other.at(places[0]).items.at(0x961ede90) = 19;
            assert(disk.store(other));
        }
        m.deleted = true;
        m.message[0] = 0;
        const auto now = GetTickCount64() + 5000;
        if (scenario == manual || scenario == session) assert(!copies.bring(slot, id, true));
        else copies.tick(now, store);
        assert(!copies.storedId(slot) && !copies.id(slot) && store[slot] == sedan);
        if (scenario == reload || scenario == manual) assert(!m.message[0] && disk.unchanged());
        else assert(strstr(m.message, fmt(T::CargoRisk, number).c_str()));
        // Un menu ouvert avant le chargement ne doit pas provoquer une deuxième alerte.
        m.message[0] = 0;
        copies.tick(now + 2000, store);
        assert(!copies.bring(slot, id, true) && !m.message[0] && !m.deleteCalls && !m.moves);
        fs::remove(disk.path);
        fs::remove(disk.path.wstring() + L".bak");
        fs::remove(dir / ("coffre-" + number + ".txt"));
    }
    for (int inventory : {0, -1}) {
        constexpr int slot = 7;
        m = Mock{};
        m.model = m.spawned = model;
        m.airborne = false;
        m.schafter = m.visible = true;
        m.spawns = 1;
        m.inventory = inventory;
        m.installed = 2;
        assert(store.update(slot, sedan));
        const auto file = dir / "coffre-8.glc";
        std::ofstream(file, std::ios::binary) << pack(slot, model, {});
        Copies copies;
        copies.trunks = {trunktest::resolve, trunktest::lock};
        copies.persist = true;
        copies.reports = dir;
        copies.record(slot, car, sedan);
        const auto id = copies.id(slot);
        assert(id && copies.inspect(slot, id) == 0 && copies.emptyTrunk(slot));
        if (inventory == 0) {
            // Un sac ajouté pendant la confirmation doit interrompre le rangement.
            m.inventory = int(0xa20002c7u);
            m.items = 1;
            copies.recall(slot, id, store);
            assert(m.visible && copies.id(slot) == id && !copies.emptyTrunk(slot));
            assert(strstr(m.message, t(T::CargoChanged)) && !m.deleteCalls);
            m.inventory = -1;
            assert(!copies.inspect(slot, id) && !copies.emptyTrunk(slot));
        } else {
            copies.recall(slot, id, store);
            assert(copies.emptyHold(slot) && !m.visible && !m.deleteCalls);
            assert(!strstr(m.message, t(T::Session)));
            m.deleted = true;
            m.message[0] = 0;
            copies.tick(GetTickCount64() + 5000, store);
            assert(!m.message[0] && !copies.storedId(slot) && !copies.id(slot));
        }
        fs::remove(file);
        fs::remove(file.wstring() + L".bak");
        fs::remove(dir / "coffre-8.txt");
    }
    puts("OK  Inventaire non créé et fichier vide, rangement sans fausse alerte, contrôle du sac ajouté.");
    fs::remove(dir / "vehicules.gl");
    fs::remove(dir / "vehicules.gl.bak");
    removeTestDirectory(dir);
    puts("OK  Disparition après rangement, silence si sauvegarde exacte, alerte unique si contenu à risque.");
}

inline void run(const fs::path& dir) {
    auto& m = *mockState();
    m = Mock{};
    m.visible = m.schafter = true;
    m.model = m.spawned = model;
    m.spawns = 1;
    m.inventory = int(0xa20002c7u);
    m.items = 1;
    const auto filled = Manifest::read(car);
    assert(filled && filled->readable() && filled->bags.at(places[0]).items.at(0x961ede90) == 20);
    const auto original = filled->bags;
    assert(pack(0, model, original) == "CarSlotsCargo 1 1 fc18bb001eeeab2f\n"
        "4161789e f8b3aa4 8f07f1c7 1 961ede90 20\n#71603197\n");
    auto more = original;
    more[places[1]] = Bag{0x8c703474, {{0xe60d02f5, 4}}};
    const auto encoded = pack(0, model, more);
    Contents other;
    assert(unpack(encoded, 0, model, other) && other == more);
    assert(!unpack(encoded, 1, model, other) && !unpack(encoded, 0, model + 1, other));
    assert(!unpack(encoded.substr(0, encoded.size() - 4), 0, model, other));
    more[places[1]].items[0xe60d02f5] = 100;
    assert(!unpack(pack(0, model, more), 0, model, other));
    more[places[1]].items = {{0x7c407083, 1}};
    assert(!valid(more));
    Store store;
    store.open(dir);
    assert(store.update(0, Car{model, {1,2,3}}));
    auto init = [&](Copies& links) {
        links.writer = fakeEngine();
        links.persist = true;
        links.reports = dir;
        links.track(0, car, model, GetTickCount64(), m.pos);
        links.inspect(0, links.id(0));
    };
    {
        Copies first;
        init(first);
        assert(first.savedCargo(0));
    }
    Archive disk;
    assert(disk.open(dir, 0, model) && disk.saved == original);
    // Nouvelle partie, autre inventaire. Pas de lecture valide au premier appel.
    const auto now = GetTickCount64() + 3500;
    m.items = 0;
    m.lootRows = 0;
    m.inventory = -1;
    Copies next;
    init(next);
    next.tick(now - 1100, store);
    next.tick(now, store);
    assert(m.inventoryRequests == 1 && !submissions && disk.unchanged());
    m.inventory = int(0xA20000C4u);
    m.wrongOwner = true;
    raw[0x130] ^= 1;
    next.tick(now + 1100, store);
    assert(!submissions);
    raw[0x130] ^= 1;
    next.tick(now + 2200, store);
    next.tick(now + 2500, store);
    assert(submissions == 1 && change == 0x0f8b3aa4 && quantity == 1);
    next.tick(now + 3100, store);
    assert(submissions == 1 && disk.unchanged());
    m.items = 1;
    next.tick(now + 3500, store);
    assert(submissions == 2 && change == 0x8f07f1c7 && quantity == 1);
    m.lootRows = 1;
    next.tick(now + 3800, store);
    assert(submissions == 3 && change == 0x961ede90 && quantity == 20);
    m.lootRows = 2;
    next.tick(now + 4100, store);
    assert(!next.changingCargo(car) && disk.unchanged() && m.inventoryRequests == 1);
    next.tick(now + 4800, store);
    assert(submissions == 3);
    // Une vente partielle, puis le retrait du sac, ne doivent jamais déclencher un nouvel ajout.
    m.lootRows = 1;
    next.tick(now + 6100, store);
    next.tick(now + 7100, store);
    assert(disk.open(dir, 0, model) && disk.saved.at(places[0]).items.size() == 1);
    m.items = 0;
    next.tick(now + 8100, store);
    next.tick(now + 9100, store);
    assert(disk.open(dir, 0, model) && disk.saved.empty());
    assert(submissions == 3);
    {
        Copies sold;
        init(sold);
        sold.tick(now + 10000, store);
        assert(!sold.changingCargo(car) && submissions == 3);
    }
    assert(disk.store(original));
    m.wrongOwner = false;
    const auto empty = Manifest::read(car);
    // Deux sacs de même type sur une autre fiche du même modèle.
    // Même butin, quantités et GUID distincts, ajoutés sur leurs propres places.
    {
        auto twin = original;
        twin[places[3]] = Bag{0x0f8b3aa4, {{0x961ede90, 7}}};
        Archive second;
        assert(second.open(dir, 5, model) && second.saved.empty() && second.store(twin));
        Sync sync;
        assert(sync.open(dir, 5, model, true, 0));
        struct TwoBags : Writer {
            Manifest current;
            int calls = 0;
            Submitted add(Vehicle v, int inv, const Addition& row, uint32_t& receipt) {
                assert(v == car && inv == current.inventory);
                receipt = uint32_t(++calls);
                const auto pos = calls <= 3 ? places[0] : places[3];
                if (isBag(row.key)) {
                    assert(row.parent == current.trunkId && row.place == pos);
                    assert(current.bags.emplace(pos, Bag{row.key, {}}).second);
                    current.bagIds[pos] = Guid{{0x42, 0, ++current.count, 0}};
                } else {
                    assert(row.parent == current.bagIds.at(pos));
                    assert(current.bags.at(pos).items.emplace(row.key, row.amount).second);
                }
                return Submitted::accepted;
            }
        } engine;
        engine.current = *empty;
        sync.tick(1800, car, engine.current, "", engine);
        ++engine.current.inventory;
        sync.tick(2100, car, engine.current, "", engine);
        assert(!engine.calls);
        for (uint64_t t = 2400; t <= 4500; t += 300) sync.tick(t, car, engine.current, "", engine);
        assert(engine.calls == 5 && engine.current.bags == twin && !sync.restoring() && !sync.stopped());
        assert(second.unchanged() && disk.unchanged());
        fs::remove(dir / "coffre-6.glc");
    }
    Writer api = fakeEngine();
    for (int failure = 0; failure < 4; ++failure) {
        Sync sync;
        assert(sync.open(dir, 0, model, true, 0));
        reject = failure == 0;
        const auto before = submissions;
        sync.tick(2000, car, empty, "", api);
        sync.tick(2400, car, empty, "", api);
        auto changed = *empty;
        if (failure == 2) ++changed.inventory;
        if (failure == 3) {
            changed.bags[places[1]] = Bag{0x970d49ae, {}};
            changed.count = 1;
        }
        sync.tick(12500, car, std::optional<Manifest>{changed}, "", api);
        assert(sync.stopped() && disk.unchanged() && submissions == before + (reject ? 0u : 1u));
    }
    next.retire(0, model);
    assert(disk.open(dir, 0, model) && disk.saved.empty());
    assert(disk.open(dir, 0, model + 1) && disk.saved.empty());
    std::ofstream(dir / "coffre-1.glc", std::ios::trunc) << "corrompu";
    assert(!disk.open(dir, 0, model) && !disk.store(original));
    for (const auto* name : {"vehicules.gl","coffre-1.glc","coffre-1.glc.bak","coffre-1.txt"})
        fs::remove(dir / name);
    removeTestDirectory(dir);
    puts("OK  Coffres sur disque, autre inventaire, sac et 21 bijoux, vente, délais, refus, conflit et corruption.");
}
} // namespace restoretest
