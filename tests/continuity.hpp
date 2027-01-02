#pragma once
#include "../src/shops.hpp"
#include "../src/settings.hpp"

namespace continuity {
using namespace gl;
inline constexpr Vehicle car{92, 93};
inline const Car record{0xfc18bb001eeeab2full, {0xffff4321, 0x103, 0x104}};
inline const char* plate = "XB2  13L";
inline int presses = 0;
inline Mock& setup() {
    auto& m = *mockState();
    m = Mock{};
    m.hook = 0x002100;
    m.schafter = m.visible = true;
    m.airborne = false;
    m.model = m.spawned = record.model;
    m.installed = 2;
    m.spawns = 1;
    m.pos = {20, 17, 29};
    return m;
}
inline void parkingTest(const fs::path& dir) {
    auto& m = setup();
    Store store;
    store.open(dir);
    assert(store.update(0, record));
    const auto start = [&](Copies& c) {
        c.parking.list = [](int kind, Entity* out, int cap) {
            assert(kind == 1 && cap > 0);
            out[0] = {92, 92 + uint64_t(mockState()->spawns)};
            return 1;
        };
        c.parking.plate = [](Vehicle, char* out, int n) -> BOOL { strcpy_s(out, n, plate); return TRUE; };
        assert(c.parking.load(dir, store));
    };
    {
        Copies first;
        start(first);
        first.record(0, car, record);
        assert(fs::exists(dir / "parking.glp"));
        m.pos = {104,42,14};
        first.scanParking(2000, store);
        assert(first.parking.spots[0].x == 1040);
    }
    Copies after;
    start(after);
    m.spawns = 2;
    const Vehicle parked{92,94};
    auto scan = [&](uint64_t now) {
        after.scanParking(now, store, true);
        after.scanParking(now + 500, store, true);
    };
    plate = "XB2  13N";
    scan(5000);
    assert(!after.id(0));
    plate = "XB2  13L";
    m.pos.z += 6;
    scan(7000);
    assert(!after.id(0));
    m.pos.z -= 6;
    m.official = true;
    scan(9000);
    assert(!after.id(0));
    m.official = false;
    m.temporary = true;
    after.parking.spots[1] = after.parking.spots[0];
    assert(store.update(1, record));
    scan(11000);
    assert(!after.id(0) && !after.id(1));
    after.parking.clear(1);
    after.scanParking(11800, store, true);
    assert(after.parking.candidate[0].valid() && !after.id(0));
    after.parking.spots[0].x += 6000; // hors du secteur de chargement
    after.scanParking(12000, store, true);
    assert(!after.parking.candidate[0].valid());
    after.parking.spots[0].x -= 6000;
    after.scanParking(13000, store, true);
    assert(!after.id(0));
    after.scanParking(13500, store, true);
    assert(after.id(0) && after.activeSlot(parked) == 0 && !after.id(1) && !m.moves && !m.deleteCalls);
    assert(!m.trackerRemovals && !m.frozen);
    assert(!after.registered(0));
    m.temporary = false;
    after.recall(0, after.id(0), store);
    assert(m.deleted);
    after.tick(GetTickCount64(),store);
    Parking old;
    assert(old.load(dir,store) && !old.spots[0].model);
    // Schafter S de la fiche 1 : 202 pièces dans la fiche, une de série en
    // plus sur l'exemplaire livré. Nouveau handle au chargement de la partie.
    setup();
    m.extraParts = 199;
    m.stockExtra = 0xA55A;
    Car saved = record;
    for (uint32_t i = 0; i < 199; ++i) saved.parts.push_back(0x1000u + i);
    assert(saved.parts.size() == 202 && store.update(0, saved) && store.update(1, {}));
    m.pos = {10,20,31};
    {
        Copies original;
        start(original);
        original.record(0, car, saved);
        assert(original.parking.spots[0].parts && original.parking.spots[0].number);
    }
    m.spawns = 2;
    auto restored = [&](bool expected) {
        Copies loaded;
        start(loaded);
        loaded.persist = true;
        loaded.reports = dir;
        loaded.scanParking(5000, store, true);
        assert(!loaded.id(0));
        loaded.scanParking(5050, store, true);
        assert(!loaded.id(0));
        loaded.scanParking(5500, store);
        assert(bool(loaded.id(0)) == expected);
        if (expected) assert(loaded.activeSlot(parked) == 0);
        assert(!m.deleteCalls && !m.moves && !m.trackerRemovals && !m.frozen);
    };
    m.reorder = true;
    plate = "BOB  RU";
    restored(true);
    m.stockExtra = 0;
    restored(true); // la pièce d'usine n'a pas été recréée
    m.modPart = 0x106;
    restored(false);
    m.modPart = saved.parts[2];
    m.stockExtra = 0xA55A;
    plate = "ZZ9  87P";
    restored(true);
    m.pos.x += 3;
    restored(false);
    m.pos.x -= 3;
    m.official = true;
    restored(false);
    m.official = false;
    m.driver = true;
    restored(false);
    m.driver = false;
    assert(store.update(1, saved));
    restored(false);
    assert(store.update(1, {}));
    plate = "XB2  13L";
    m.pos.x += 25;
    restored(true);
    m.modPart = 0x106;
    restored(false);
    m.modPart = saved.parts[2];
    m.pos.x -= 25;
    {
        Copies two;
        start(two);
        two.parking.list = [](int, Entity* out, int) {
            out[0] = {92,94};
            out[1] = {90,91};
            return 2;
        };
        two.scanParking(6000, store, true);
        two.scanParking(6600, store, true);
        assert(!two.id(0) && !two.parking.candidate[0].valid());
    }
    puts("OK  Schafter S, 202/203 pièces, plaque manquante ou régénérée, dernière position et doublons.");
    // Nouvelle livraison rangée, puis chargement d'une partie plus ancienne.
    // Aucune plaque ou position exploitable sur disque pour cette fiche.
    {
        Copies reset;
        start(reset);
        reset.parking.clear(0);
        reset.parking.flush();
    }
    plate = "FR3  8ZI";
    m.extraParts = 200;
    m.pos.x += 4;
    {
        Copies background;
        start(background);
        m.visible = false;
        background.scanParking(1000, store);
        background.scanParking(2500, store);
        assert(!background.id(0) && !background.parking.candidate[0].valid());
        m.visible = true;
        background.scanParking(4000, store);
        assert(background.parking.candidate[0].valid());
        m.stockExtra = 0xA55B;
        background.scanParking(4500, store);
        assert(!background.id(0)); // l'empreinte change entre les observations
        m.stockExtra = 0xA55A;
    }
    // Chargement à pied, téléphone fermé, sans repère. Le jeu protège
    // d'abord la Schafter. N'autoriser ni livraison ni intervention sur le coffre.
    {
        Delivery delivery;
        auto& seen = delivery.copies;
        start(seen);
        seen.persist = true;
        seen.reports = dir;
        m.official = true;
        seen.scanParking(1000, store);
        assert(!seen.out(0));
        seen.scanParking(1400, store);
        assert(seen.out(0) && !seen.id(0) && !seen.assignment[0] && seen.activeSlot(parked) < 0);
        assert(!delivery.request(0, saved) && !delivery.busy());
        assert(!seen.parking.spots[0].model && !m.inventoryReads && !m.inventoryRequests);
        m.faded = true;
        seen.scanParking(3000, store);
        assert(!seen.out(0));
        m.faded = false;
        ++m.spawns;
        seen.scanParking(10000, store);
        assert(!seen.out(0));
        seen.scanParking(10500, store);
        assert(seen.out(0) && !seen.id(0));
        m.visible = false;
        seen.scanParking(12000, store);
        assert(!seen.out(0));
        m.visible = true;
        --m.spawns;
        m.official = false;
        assert(!m.moves && !m.deleteCalls && !m.trackerRemovals && !m.frozen);
    }
    m.modPart = 0x106;
    restored(false);
    m.modPart = saved.parts[2];
    m.pos.z += 4;
    restored(false);
    m.pos.z -= 4;
    m.pos.x += 16;
    restored(false);
    m.pos.x -= 16;
    m.official = true;
    restored(false);
    m.official = false;
    m.rider = true;
    restored(false);
    m.rider = false;
    assert(store.update(1, saved));
    restored(false);
    assert(store.update(1, {}));
    {
        Copies pair;
        start(pair);
        pair.parking.list = [](int, Entity* out, int) {
            out[0] = {92,94};
            out[1] = {90,91};
            return 2;
        };
        pair.scanParking(6000, store, true);
        pair.scanParking(6600, store, true);
        assert(!pair.id(0) && !pair.parking.candidate[0].valid());
    }
    {
        trunk::Archive file;
        assert(file.open(dir, 0, saved.model));
        assert(file.store({{trunk::places[1], trunk::Bag{0x8c703474, {{0xe60d02f5, 4}}}}}));
        restored(false);
        assert(file.unchanged());
        assert(file.store({}));
        restored(true);
        assert(file.unchanged());
        fs::remove(file.path);
        fs::remove(file.path.wstring() + L".bak");
    }
    {
        Copies stale;
        start(stale);
        assert(stale.parking.spots[0].model == saved.model && stale.parking.spots[0].nearSpot(m.pos, .5f, .5f));
        stale.parking.spots[0].x += 6000;
        stale.parking.dirty = true;
        stale.parking.flush();
        plate = "BOB  RU";
        restored(true);
        Parking rebuilt;
        assert(rebuilt.load(dir, store) && !rebuilt.spots[0].number && rebuilt.spots[0].parts);
    }
    {
        Copies home;
        start(home);
        m.personalIcon = true;
        home.scanParking(1000, store);
        home.scanParking(1500, store);
        assert(home.out(0) && !home.id(0) && home.parking.observed[0]);
        m.personalIcon = false;
        home.scanParking(3000, store);
        assert(home.out(0) && home.id(0) && home.activeSlot(parked) == 0);
        assert(!home.parking.observed[0] && !m.playerInCopy && !m.moves && !m.deleteCalls);
    }
    {
        Copies home;
        start(home);
        m.official = true;
        home.scanParking(1000, store);
        home.scanParking(1500, store);
        assert(home.out(0) && !home.id(0));
        m.official = false;
        m.playerInCopy = true;
        m.speed = 9.f;
        m.pos.x += 22.f;
        home.scanParking(3000, store);
        assert(home.id(0) && home.activeSlot(parked) == 0);
        m.playerInCopy = false;
        m.speed = 0.f;
        m.pos.x -= 22.f;
    }
    puts("OK  Stationnement protégé détecté à pied au chargement, sans doublon, reprise à pied ou au volant.");
    puts("OK  Schafter S, 202/204 pièces, repère effacé ou obsolète, distance, siège, coffre et réassociation.");
    std::ofstream(dir / "parking.glp") << "truncated";
    assert(!old.load(dir, store));
    fs::remove(dir / "parking.glp");
    fs::remove(dir / "vehicules.gl");
    fs::remove(dir / "vehicules.gl.bak");
    removeTestDirectory(dir);
    puts("OK  Parking, nouvelle référence, plaque, étage, ambiguïté, protection et rangement.");
}

inline void stowTest(const fs::path& dir) {
    auto& m = setup();
    m.inventory = int(0xa20000c6u);
    m.items = 1;
    Store store;
    store.open(dir);
    assert(store.update(2, record) && store.update(4, record));
    Copies copies;
    const Vehicle twin{90,91};
    copies.record(2, twin, record);
    copies.record(4, car, record);
    const auto first = copies.id(2), second = copies.id(4);
    assert(first && second && first != second && copies.inspect(4, second) == 1);
    const auto loot = trunk::Manifest::read(car);
    const auto stow = [&] {
        copies.recall(4, second, store);
        assert(copies.storedId(4) == second && m.frozen && !m.visible && m.collisionOff);
        m.message[0] = 0;
    };
    stow();
    const auto now = GetTickCount64();
    m.inCar = true; // joueur au volant de l'autre exemplaire
    m.visible = true;
    // Même plaque et même position sur une ancienne fiche. Le stationnement
    // ne doit pas récupérer le véhicule déjà réservé par le coffre #2.
    assert(store.update(7, record));
    copies.parking.list = [](int, Entity* out, int) { out[0] = car; return 1; };
    copies.parking.plate = [](Vehicle, char* out, int n) -> BOOL { strcpy_s(out, n, plate); return TRUE; };
    assert(copies.parking.load(dir, store));
    copies.parking.spots[7] = {record.model, copies.parking.number(car), 0, 200, 170, 290};
    copies.scanParking(now + 10800, store, true);
    copies.scanParking(now + 11000, store, true);
    assert(!copies.id(7) && copies.id(2) == first && copies.activeSlot(twin) == 2);
    copies.parking.list = nullptr;
    copies.tick(now + 11085, store);
    assert(!m.message[0] && !m.visible && copies.storedId(4) == second && m.collisionOff);
    m.collisionOff = false;
    copies.tick(now + 11300, store);
    assert(!m.message[0] && m.collisionOff && !m.visible && copies.storedId(4) == second);
    m.inCar = false;
    assert(copies.bring(4, second, true) && m.moves == 1 && copies.id(2) == first);
    assert(loot == trunk::Manifest::read(car) && !m.deleteCalls && m.spawns == 1);
    // Laisser une voiture accessible si elle est occupée, a bougé ou que
    // son chargement n'est plus le même. Éviter de lutter avec le moteur.
    for (int i = 0; i < 5; ++i) {
        stow();
        m.visible = true;
        if (i == 0) m.driver = true;
        if (i == 1) m.pos.x += 4;
        if (i == 2) m.wrongOwner = true;
        if (i == 3) m.refuseHide = true;
        if (i == 4) for (int j = 0; j < 3; ++j) {
            copies.tick(now + 30000 + j * 300, store);
            assert(copies.storedId(4) == second && !m.visible);
            m.visible = true;
        }
        copies.tick(now + 32000, store);
        assert(!copies.storedId(4) && copies.id(4) == second && m.visible && !m.frozen && !m.collisionOff);
        assert(strstr(m.message, t(T::CargoChanged)) && !m.deleteCalls && m.moves == 1);
        m.driver = m.wrongOwner = m.refuseHide = false;
    }
    // Même réveil physique avec une seule voiture dans toute la collection.
    copies.forget(2);
    assert(store.update(2, {}) && store.update(7, {}) && store.used() == 1);
    stow();
    m.frozen = m.collisionOff = false;
    m.visible = true;
    copies.tick(now + 11085, store);
    assert(copies.storedId(4) == second && !m.visible && m.collisionOff && m.frozen && !m.message[0]);
    assert(copies.bring(4, second, true) && copies.id(4) == second && m.spawns == 1 && !m.deleteCalls);
    assert(loot == trunk::Manifest::read(car));
    fs::remove(dir / "parking.glp");
    fs::remove(dir / "vehicules.gl.bak");
    fs::remove(dir / "vehicules.gl");
    removeTestDirectory(dir);
    puts("OK  Deux exemplaires, rangement avec coffre rétabli, référence réservée, limites et protections.");
}

inline void temporaryTest(const fs::path& dir) {
    auto& m = setup();
    m.inventory = int(0xa20000c6u);
    m.items = 0;
    Store store;
    store.open(dir);
    assert(store.update(0, record));
    Delivery delivery;
    auto& copies = delivery.copies;
    copies.record(0, car, record);
    const auto id = copies.id(0);
    m.temporary = true;
    assert(id && !copies.registered(0, true) && trunk::registration(car).transient());
    m.unknownLink = true;
    assert(copies.registered(0));
    m.tempIcon = true;
    assert(!copies.registered(0) && trunk::registration(car).transient());
    m.unknownLink = m.temporary = false;
    assert(!copies.registered(0) && trunk::registration(car).transient());
    m.personalIcon = true;
    assert(copies.registered(0));
    m.personalIcon = false;
    m.temporary = true;
    assert(copies.inspect(0, id) == 0);
    m.official = true; // Le garage a pris le relais pendant la confirmation.
    copies.recall(0, id, store);
    assert(copies.id(0) == id && m.visible && !m.deleteCalls && !m.frozen);
    m.official = false;
    auto stow = [&] {
        copies.recall(0, id, store);
        assert(copies.storedId(0) == id && !copies.id(0) && copies.emptyHold(0));
        assert(!m.visible && m.collisionOff && m.frozen && !m.deleteCalls);
    };
    stow();
    const auto now = GetTickCount64();
    m.visible = true;
    copies.tick(now + 300, store);
    assert(!m.visible && copies.storedId(0) == id);
    assert(delivery.request(0, store[0]) && copies.id(0) == id);
    assert(m.moves == 1 && m.spawns == 1 && m.visible && !m.frozen && !m.collisionOff);
    stow();
    m.official = true;
    copies.tick(now + 700, store);
    assert(copies.id(0) == id && !copies.storedId(0) && m.visible && !m.frozen && !m.collisionOff);
    m.official = false;
    m.items = 1;
    assert(copies.inspect(0, id) == 1);
    const auto loot = trunk::Manifest::read(car);
    copies.recall(0, id, store);
    assert(copies.storedId(0) == id && !copies.emptyHold(0));
    assert(delivery.request(0, store[0]) && copies.id(0) == id && m.moves == 2);
    assert(loot == trunk::Manifest::read(car) && m.spawns == 1 && !m.deleteCalls);
    m.items = 0;
    assert(copies.inspect(0, id) == 0);
    stow();
    m.deleted = true;
    m.message[0] = 0;
    copies.tick(now + 1000, store);
    assert(!copies.id(0) && !copies.storedId(0) && !m.message[0] && store[0] == record);
    // Disparition entre deux contrôles, juste avant l'appel.
    m.deleted = false;
    m.visible = true;
    m.collisionOff = m.frozen = false;
    copies.record(0, car, record);
    const auto next = copies.id(0);
    assert(next != id && !copies.inspect(0, next));
    copies.recall(0, next, store);
    assert(copies.emptyHold(0));
    m.deleted = true;
    assert(delivery.request(0, store[0]) && delivery.busy() && !copies.storedId(0));
    delivery.cancel();
    m.deleted = false;
    m.visible = true;
    m.collisionOff = m.frozen = false;
    copies.record(0, car, record);
    const auto last = copies.id(0);
    assert(last && !copies.inspect(0, last));
    m.spawned = 17; // Le modèle change après l'ouverture de la confirmation.
    copies.recall(0, last, store);
    assert(!copies.id(0) && !copies.storedId(0) && !m.deleteCalls && m.visible && !m.frozen);
    assert(store[0] == record && strstr(m.message, t(T::Gone)));
    fs::remove(dir / "vehicules.gl");
    fs::remove(dir / "vehicules.gl.bak");
    removeTestDirectory(dir);
    puts("OK  Statut temporaire, garage prioritaire, rappel immédiat, coffre et disparition.");
}

inline void menuWarningTest(const fs::path& dir) {
    using namespace gl::shops;
    auto& m = setup();
    Store store;
    store.open(dir);
    assert(store.update(4, record));
    Copies copies;
    copies.record(4, car, record);
    m.inCar = m.playerInCopy = true;
    alignas(16) uint8_t manager[0x24]{};
    auto owner = manager;
    auto* count = reinterpret_cast<uint32_t*>(manager + 0x14);
    Monitor monitor;
    assert(!WorkshopPad::detect().press);
    WorkshopPad mockPad{[](WORD buttons, DWORD ms, const int16_t* axes) {
        assert(buttons == 0x1000 && ms == 120 && !axes);
        ++mockState()->padTaps;
    }, [](char*, int) -> int { return mockState()->anotherMenu ? 1 : 0; }};
    monitor.init({&owner, nullptr}, mockPad);
    const auto event = [&](uint64_t id, uint64_t a = 0, uint64_t b = 0) {
        uint64_t args[]{a,b};
        m.shopWatcher(id, args, 2, nullptr);
    };
    uint64_t now = 1000;
    bool sales = true;
    const auto step = [&](int ms, bool free = true) {
        now += ms;
        assert(!monitor.tick(now, copies, store, sales, free));
        assert(store[4] == record);
    };
    const auto begin = [&] {
        event(leave);
        step(17);
        event(enter, 0x7ccf6b5b);
        step(17);
    };
    const auto message = [&] {
        event(label, 0, unowned);
        step(17);
    };
    // Rejouer le journal 0.9.1 : 7327 ms après l'entrée, texte hors
    // dialogue. L'ancienne demande à +204 ms restait sans effet.
    for (bool enabled : {true, false}) {
        sales = enabled;
        m.temporary = !enabled;
        step(17);
        begin();
        step(3000);
        step(3000);
        step(1310);
        const unsigned before = m.padTaps;
        message();
        step(79);
        assert(m.padTaps == before && !m.menuWrites);
        step(1);
        assert(m.padTaps == before + 1 && !m.menuWrites);
        message();
        step(560);
        assert(m.padTaps == before + 1 && !m.menuWrites);
    }
    // Une manette absente laisse la commande du jeu disponible, sans cumul.
    m.connected = false;
    begin(); message(); step(540);
    assert(m.menuGroups == 7 && m.menuWrites == 3 && m.padTaps == 2);
    m.connected = true;
    monitor.init({&owner, nullptr}, {});
    begin(); message(); step(540);
    assert(m.menuWrites == 6 && m.padTaps == 2);
    monitor.init({&owner, nullptr}, mockPad);
    const unsigned expected = m.menuWrites;
    event(leave);
    step(30);
    message();
    step(550); // texte hors magasin
    for (uint32_t other : {0x0C49419Cu, 0xB6C99696u, 0x84A18F55u, 0xABBB9452u, sellFor}) {
        begin();
        event(withArgs, 0, other);
        step(10);
        step(550);
        message();
        event(withArg, 0, other);
        step(50);
        step(420);
    }
    begin(); message(); m.padButtons = 0x1000; step(30); m.padButtons = 0; step(520);
    begin(); message(); m.manualBack = true; step(30); m.manualBack = false; step(520);
    begin(); message(); step(25, false); step(520);
    begin(); message(); step(900); // image trop tardive
    begin(); message(); m.inView = false; step(540); m.inView = true;
    begin(); message(); m.anotherMenu = true; step(540); m.anotherMenu = false;
    begin(); message(); *count = 2; step(540); *count = 0;
    begin(); message(); event(leave); step(540);
    begin(); message(); m.faded = true; step(55); m.faded = false; step(500);
    begin(); message(); m.playerInCopy = false; step(50); step(500);
    begin(); message(); step(540); // autre véhicule, même modèle
    m.playerInCopy = true;
    step(20);
    m.official = true;
    begin(); message(); step(540);
    assert(m.menuWrites == expected && m.padTaps == 2 && !presses && m.charges == 0);
    fs::remove(dir / "vehicules.gl");
    removeTestDirectory(dir);
    puts("OK  Avertissement intégré de l'atelier, commande unique, refus et interruptions.");
}

inline void shopTest(const fs::path& dir) {
    using namespace gl::shops;
    auto& m = setup();
    Store store;
    store.open(dir);
    assert(store.update(0, record) && store.update(1, record));
    Settings prefs;
    prefs.open(dir);
    assert(!prefs.removeSold && prefs.change(1, true, true));
    Settings saved;
    saved.open(dir);
    assert(saved.selection == 1 && saved.immersive && saved.removeSold);
    Copies copies;
    copies.record(0, car, record);
    m.inCar = m.playerInCopy = true;
    Page page{};
    page.title = unownedTitle;
    page.body = unowned;
    page.key = (uint64_t(page.title) << 32) | page.body;
    page.scripted = 1;
    page.buttons[0] = 12;
    alignas(16) uint8_t manager[0x24]{};
    auto addr = manager;
    auto* count = reinterpret_cast<uint32_t*>(manager + 0x14);
    *count = 1;
    auto* row = &page;
    memcpy(manager + 0x18, &row, sizeof row);
    Monitor monitor;
    monitor.init({&addr, [](uint8_t*, void* payload){
        auto& press = *static_cast<Alerts::Press*>(payload);
        assert(press.handle == 0xBFDCE87C71C84C58ull && press.button == 0xBECD815A);
        ++presses;
    }});
    assert(m.shopWatcher);
    auto tick = [&](uint64_t t, bool option = true) { return monitor.tick(t, copies, store, option, true); };
    auto event = [&](uint64_t id, uint64_t a = 0, uint64_t b = 0) {
        uint64_t args[]{a,b};
        m.shopWatcher(id, args, 2, nullptr);
    };
    m.official = true;
    tick(1000);
    tick(1200);
    assert(!presses);
    m.official = false;
    m.playerInCopy = false; // véhicule sans fiche
    tick(1500);
    tick(1700);
    assert(!presses);
    m.playerInCopy = true;
    tick(2000);
    tick(2050);
    assert(!presses);
    tick(2210);
    tick(2500);
    assert(presses == 1);
    page.body = 0xb6c99696; // demande de réparation payante
    page.key = (uint64_t(page.title) << 32) | page.body;
    tick(2800);
    tick(3030);
    assert(presses == 1);
    *count = 0;
    tick(3400, false);
    event(enter, 0xc71dbe0e);
    ++m.carsSold;
    m.earnings += 3000;
    assert(!tick(3700, false) && store.used() == 2);
    tick(4000);
    event(activity,1);
    assert(!tick(4300));
    m.message[0] = 0;
    event(dialog, sellFor);
    assert(!tick(4400) && strstr(m.message, fmt(T::SaleWarn,"1").c_str()));
    event(leave);
    m.money += 5000;
    assert(!tick(4800) && !tick(8100) && store.used() == 2); // annulation
    uint64_t item[]{0xB841988C, 0xC34A709E}; // Sell Vehicle & Cargo
    uint64_t select[]{0x4444, reinterpret_cast<uint64_t>(item)}, ok = 1;
    m.shopWatcher(uiPoll, select, 2, &ok);
    assert(!tick(8500));
    m.playerInCopy = m.inCar = false;
    m.deleted = true;
    assert(!copies.refresh(0));
    assert(!tick(9000) && store.used() == 2); // disparition seule
    ++m.carsSold;
    m.earnings += 5300;
    m.faded = true;
    assert(!tick(9250) && store.used() == 2);
    m.faded = false;
    assert(tick(9400) && !store[0].model && store[1] == record && !m.deleteCalls);
    m.deleted = false;
    copies.record(1, car, record);
    m.playerInCopy = m.inCar = true;
    assert(!tick(10000));
    event(enter, 0x9c8cb2dc);
    assert(!tick(10050));
    m.playerInCopy = false; // changement de véhicule avant le paiement
    ++m.carsSold;
    m.earnings += 4200;
    assert(!tick(10100) && store[1] == record);
    m.playerInCopy = true;
    event(enter, 0x9c8cb2dc);
    assert(!tick(10300) && strstr(m.message, fmt(T::SaleWarn,"2").c_str()));
    ++m.carsSold;
    m.earnings += 2600;
    assert(tick(10700) && !copies.id(1) && !m.deleted && !m.deleteCalls && !store.used());
    Visit uncertain{};
    uncertain.slot = 0;
    uncertain.warned = 100;
    uncertain.selling = true;
    uncertain.until = 15000;
    uncertain.before = {-1, 4000};
    assert(!uncertain.confirmed({-1, 7000}, 2000));
    uncertain.paidAt = 1500;
    assert(!uncertain.confirmed({-1, -1}, 2000));
    assert(uncertain.confirmed({-1, 7000}, 2000));
    assert(!uncertain.confirmed({-1, 7000}, 5000));
    uncertain.before = {3, 4000};
    assert(!uncertain.confirmed({5, 8000}, 2000));
    assert(!uncertain.confirmed({4, 4000}, 2000));
    Store fromDisk;
    fromDisk.open(dir);
    assert(fromDisk.canWrite() && !fromDisk.used());
    for (auto f : {"vehicules.gl","vehicules.gl.bak","options.ini"}) fs::remove(dir / f);
    removeTestDirectory(dir);
    puts("OK  Atelier ciblé, vente désactivée, annulation, disparition, vente Pay 'n' Spray et PNJ.");
}
} // namespace continuity
