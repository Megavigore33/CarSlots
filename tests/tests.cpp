#include "mock.hpp"
#include "../src/game.hpp"
#include "../src/names.hpp"
#include "../src/payment.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>

// La suppression différée de Windows peut laisser un répertoire de test
// momentanément occupé. Ne jamais ignorer une erreur persistante.
static void removeTestDirectory(const std::filesystem::path& dir) {
    for (int n = 0; ; ++n) {
        std::error_code ec;
        std::filesystem::remove(dir, ec);
        if (!ec) return;
        if (n == 25 || (ec.value() != ERROR_DIR_NOT_EMPTY && ec.value() != ERROR_SHARING_VIOLATION
                        && ec.value() != ERROR_ACCESS_DENIED))
            throw std::filesystem::filesystem_error("nettoyage du test", dir, ec);
        if (n == 0) std::fprintf(stderr, "Nettoyage en attente, erreur Windows %d, %ls\n", ec.value(), dir.c_str());
        Sleep(10);
    }
}

#include "buckme.hpp"
#include "trunk.hpp"
#include "restore.hpp"
#include "continuity.hpp"

using namespace gl;
namespace {
constexpr uint64_t buffalo = 0x4A107770FE63D53Aull;
const Car saved{buffalo, {0xFFFF4321, 0x103, 0x104}};
const Car upgraded{buffalo, {0xFFFF4321, 0x103, 0x105}};

void catalogTest() {
    Names names;
    assert(names.load() == 327 && std::size(vehicleModels) == 327);
    unsigned cars = 0, aliases = 0;
    for (const auto& row : vehicleModels) {
        const auto id = modelKey(row.code);
        assert(id && *row.title && names.get(id) == row.title && names.car(id) == row.car);
        const auto picture = names.picture(id);
        constexpr std::string_view prefix = "game-preview:v/";
        assert(picture.starts_with(prefix) && picture.size() == prefix.size() + 16);
        assert(picture.find_first_not_of("0123456789abcdef", prefix.size()) == picture.npos);
        if (row.car) ++cars;
        if (row.picture) ++aliases;
    }
    assert(cars == 134 && aliases == 13);
    assert(names.get(0x3ff96578a9e94cceull) == "Manana (1977)");
    assert(names.get(0x96f79e5e3405b7e9ull) == "Coquette D10");
    assert(names.get(0xe35f4c932b2e9c3full) == "Windsor Drop");
    assert(names.get(0xfc18bb001eeeab2full) == "Schafter S");
    assert(names.picture(buffalo) == "game-preview:v/ae8bd287a5d6183d");
    assert(names.picture(modelKey("cometretro")) == "game-preview:v/b2169b2a71f6d359");
    assert(names.picture(modelKey("sungrazer")) == "game-preview:v/023c1a15ea019a24");
    assert(names.get(42) == "0x2a" && names.picture(42).empty() && !names.car(42));
    puts("OK  Catalogue intégré, 327 noms distincts par clé, catégories, alias et clés sur 16 chiffres.");
}

void storageTest(const fs::path& dir) {
    assert(modelKey("BUFFALO") == buffalo);
    assert(modelKey("tempesta") == 0xC5DFEB180225A12Aull);
    assert(modelKey("player_story000_00") == 0x6B13B6B43F959856ull);
    Fleet test{}, parsed{};
    for (auto& car : test) {
        car.model = UINT64_MAX;
        car.parts.assign(maxParts, UINT32_MAX);
    }
    const auto full = encode(test);
    assert(full.size() < 2 * 1024 * 1024);
    assert(decode(full, parsed) && parsed == test);
    assert(!decode(full.substr(0, full.size() - 3), parsed));
    auto damaged = full;
    damaged[50] = 'z';
    assert(!decode(damaged, parsed));
    assert(!decode("", parsed) && !decode("#", parsed));
    auto invalid = header() + "0 f\n" + std::string(capacity - 1, '\n');
    assert(!decode(invalid + "#" + hex(checksum(invalid)) + "\n", parsed));
    Store a, b;
    a.open(dir);
    b.open(dir);
    assert(a.used() == 0 && a.canWrite());
    assert(!a.update(-1, saved) && !a.update(capacity, saved));
    assert(!a.update(0, {0, {1}}) && !a.update(1, {1, {0}}));
    assert(a.update(99, saved));
    assert(!b.update(0, saved) && !b.canWrite());
    assert(a.update(0, saved) && a.used() == 2);
    b.open(dir);
    assert(b[0] == saved && b[99] == saved);
    std::ofstream(dir / L"vehicules.gl", std::ios::trunc) << "endommagé";
    b.open(dir);
    assert(!b.canWrite() && b.recovered && b.used() == 1 && b[99] == saved);
    assert(!b.update(99, {}));
    std::ofstream(dir / L"vehicules.gl.bak", std::ios::trunc) << "endommagé";
    b.open(dir);
    assert(!b.canWrite() && !b.recovered && b.used() == 0);
    puts("OK  Format, 200 emplacements, limite de taille, sauvegarde de secours et conflit.");
}

Mock& m = *mockState();
void landingTest() {
    constexpr uint64_t created = 1000;
    Store store;
    auto delivery = [] {
        m = Mock{};
        m.visible = true;
        m.spawned = buffalo;
        m.spawns = 1;
        m.pos = {10.f, 28.f, 31.10f};
        Copies copies;
        copies.track(0, Vehicle{92, 93}, buffalo, created, m.pos);
        return copies;
    };
    auto copies = delivery();
    copies.tick(created + 999, store);
    assert(!m.wakes);
    copies.tick(created + 1000, store);
    assert(m.wakes == 1 && m.releasesOfPosition == 1 && !m.nudges);
    copies.tick(created + 1349, store);
    assert(m.wakes == 1);
    copies.tick(created + 1350, store);
    assert(m.wakes == 2 && m.nudges == 1 && std::abs(m.verticalSpeed + 0.35f) < 0.001f);
    copies.tick(created + 6000, store);
    assert(m.wakes == 2 && m.nudges == 1);

    copies = delivery();
    m.waiting = true;
    copies.tick(created + 1000, store);
    m.waiting = false;
    m.collisionLoaded = false;
    copies.tick(created + 1200, store);
    assert(!m.wakes && m.requestsForGround == 2);
    m.collisionLoaded = true;
    copies.tick(created + 1400, store);
    m.pos.z -= 0.2f;
    copies.tick(created + 1750, store);
    assert(m.wakes == 1 && !m.nudges);

    copies = delivery();
    m.airborne = false;
    m.aboveGround = 0.4f;
    copies.tick(created + 1000, store);
    copies.tick(created + 1350, store);
    assert(m.wakes == 2 && m.nudges == 1);
    copies = delivery();
    copies.tick(created + 1000, store);
    m.onWheels = true;
    copies.tick(created + 1350, store);
    assert(m.wakes == 1 && !m.nudges);
    for (int scenario = 0; scenario < 11; ++scenario) {
        copies = delivery();
        switch (scenario) {
        case 0: m.onWheels = true; break;
        case 1: m.speed = 4; break;
        case 2: m.driver = true; break;
        case 3: m.rider = true; break;
        case 4: m.attached = true; break;
        case 5: m.deleted = true; break;
        case 6: m.spawned = 77; break;
        case 7: ++m.spawns; break;
        case 8: copies.forget(0); break;
        case 9: m.inside = true; break;
        case 10: m.pos.x += 2.f; break;
        }
        copies.tick(created + 1000, store);
        copies.tick(created + 1500, store);
        assert(!m.wakes && !m.nudges);
    }
    m = Mock{};
    m.grade = 0.2f;
    Vector3 place{};
    float heading = 0;
    assert(game::findPlace({23, 24}, place, heading));
    assert(std::abs(place.z - 31.35f) < 0.001f && std::abs(m.firstProbe - 31.47f) < 0.001f);
    puts("OK  Hauteur, pente, réveil à 1 s, descente de secours, chargement du sol et protections.");
}

void recallTest(const fs::path& dir) {
    Store store;
    store.open(dir);
    assert(store.update(0, saved) && store.update(1, saved));
    constexpr Vehicle source{90, 91}, delivered{92, 93};
    const auto now = GetTickCount64();
    auto returned = [&] {
        m = Mock{};
        m.visible = true;
        m.spawned = buffalo;
        m.spawns = 1;
        m.installed = 2;
        Copies copies;
        copies.track(0, delivered, buffalo, now, {10, 28, 31.1f});
        copies.workshop.bind(0, delivered, buffalo, saved.parts);
        m.pos = {130, 540, 29};
        copies.recall(0, 1, store);
        assert(m.deleted && copies.pending());
        copies.tick(now, store);
        assert(!copies.pending() && !copies.id(0) && !copies.refresh(0));
        copies.tick(now + 6000, store);
        assert(!m.wakes && !m.trackerRemovals && m.deleteCalls == 1);
        m.deleted = false;
        m.pos = {10, 28, 31.1f};
        return copies;
    };
    auto copies = returned();
    copies.tick(now + 29000, store);
    assert(m.deleted && m.deleteCalls == 2 && copies.pending());
    copies.tick(now + 29001, store);
    m.deleted = false;
    copies.tick(now + 29500, store);
    assert(!copies.pending() && copies.id(0) == 1 && m.deleteCalls == 2);
    for (int test = 0; test < 14; ++test) {
        copies = returned();
        switch (test) {
        case 0: m.driver = true; break;
        case 1: m.rider = true; break;
        case 2: m.attached = true; break;
        case 3: m.speed = 2; break;
        case 4: m.inside = true; break;
        case 5: m.visible = false; break;
        case 6: m.modPart = 0x105; break;
        case 7: m.unreadable = true; break;
        case 8: m.switched = true; break;
        case 9: m.playerInCopy = m.inCar = true; break;
        case 10: m.spawned = 42; break;
        case 11: ++m.spawns; break; // Même modèle et première moitié de référence.
        case 12: copies.forget(0); break;
        case 13: break; // Fin de la surveillance.
        }
        copies.tick(now + (test == 13 ? 30000 : 29999), store);
        assert(!copies.pending() && !m.deleted && m.deleteCalls == 1);
        assert(copies.id(0) == (test < 10 ? 1u : 0u) && store[0] == saved);
    }
    copies = returned();
    copies.record(0, source, saved);
    const auto id = copies.id(0);
    assert(id && id != 1);
    copies.tick(now + 7000, store);
    copies.recall(0, 1, store);
    assert(m.deleteCalls == 1 && !m.originalGone);
    copies.record(1, source, saved);
    assert(!copies.id(0) && copies.id(1) == id);
    copies.recall(1, id, store);
    assert(m.originalGone && !m.deleted && m.deleteCalls == 2);
    copies.tick(now + 7100, store);
    copies = returned();
    copies.track(0, delivered, buffalo, now + 7000, m.pos);
    copies.tick(now + 7100, store);
    assert(copies.id(0) == 2 && m.deleteCalls == 1 && !m.deleted);
    puts("OK  Réapparition, délai de 30 s, tentative unique, identité, réaffectation et protections.");
}

void workshopTest(const fs::path& dir) {
    language = 1;
    m = Mock{};
    m.inCar = true;
    m.visible = true;
    m.speed = 4;
    m.originalTracker = 0x3A402C7E;
    m.stockExtra = 0x201;
    const Vehicle original{90, 91};
    Workshop workshop;
    Store store, disk;
    store.open(dir);
    m.emptyParts = true;
    assert(store.update(0, {buffalo, {}}));
    workshop.bind(0, original, buffalo, {});
    assert(workshop.beforeRecall(original, store));
    workshop.forget(0);
    m.emptyParts = false;
    assert(store.update(0, saved));
    std::vector<uint32_t> parts;
    assert(game::readParts(original, parts));
    workshop.bind(0, original, buffalo, parts);
    uint64_t now = 0;
    auto cruise = [&](int n = 6) {
        while (n-- > 0) workshop.tick(now += 650, store);
        disk.open(dir);
    };
    m.reorder = true;
    m.originalTracker = 0;
    cruise();
    assert(disk[0] == saved);
    m.modPart = 0x105;
    m.playerInCopy = true; // Même modèle, autre exemplaire.
    m.spawned = buffalo;
    m.installed = 2;
    cruise();
    m.playerInCopy = false;
    m.inside = true;
    cruise();
    m.inside = false;
    m.passenger = true;
    cruise();
    m.passenger = false;
    m.speed = 0;
    cruise();
    assert(disk[0] == saved);
    std::ifstream backup(dir / "vehicules.gl.bak", std::ios::binary);
    Fleet prior{};
    assert(decode(std::string(std::istreambuf_iterator<char>(backup), {}), prior) && prior[0].parts.empty());
    backup.close();
    m.speed = 3;
    m.modPart = 0x106;
    cruise(3);
    m.modPart = 0x105;
    cruise(3);
    assert(disk[0] == saved);
    m.unreadable = true;
    cruise(1);
    m.unreadable = false;
    cruise(3);
    assert(disk[0] == saved);
    cruise(3);
    assert(disk[0] == upgraded && strstr(m.message, "Modifications enregistrées"));
    // Un changement externe doit empêcher le rappel de détruire une modification non sauvée.
    assert(disk.update(1, saved));
    m.modPart = 0x106;
    assert(!workshop.beforeRecall(original, store));
    disk.open(dir);
    assert(disk[0] == upgraded && disk[1] == saved);
    puts("OK  Atelier, stabilité, pièces d’usine, identité, aperçu en magasin et conflit disque.");
}
LPVOID host = nullptr, fiber = nullptr;
HMODULE plugin = nullptr;
void WINAPI run(LPVOID) { m.run(); std::abort(); }
void frame(DWORD key = 0) {
    m.screen[0] = 0;
    m.drawn = -1;
    m.locked = false;
    m.blockX = m.blockY = false;
    m.disabledY = 0;
    m.disabledX = 0;
    if (key) m.keyboard(key, 1, 0, FALSE, FALSE, FALSE, FALSE);
    SwitchToFiber(fiber);
}
void start(const fs::path& asi, bool phone = true, uint32_t version = build, uint32_t hook = 0x000D00,
           bool noDirectStorage = false) {
    m = Mock{};
    m.host = host;
    m.version = version;
    m.hook = hook;
    m.noDirectStorage = noDirectStorage;
    m.allowPhone = phone;
    plugin = LoadLibraryW(asi.c_str());
    if (!plugin) printf("LoadLibrary erreur %lu\n", GetLastError());
    assert(plugin && m.run && m.unload && m.keyboard);
    fiber = CreateFiber(0, run, nullptr);
    assert(fiber);
    frame();
}
void stop() {
    m.unload();
    DeleteFiber(fiber);
    assert(FreeLibrary(plugin) && !m.keyboard && !m.run && !m.tile && !m.tileSwap && !m.layers && !m.caption);
}
void poll(uint32_t event, uint32_t value, uint32_t channel = 0xC44A10D7, uint64_t ok = 1) {
    uint64_t data[2]{event, value};
    uint64_t args[2]{channel, reinterpret_cast<uint64_t>(data)};
    m.watcher(0x0D8086C86FDC8EFCull, args, 2, &ok);
}
void phoneTest() {
    using phone::Launch;
    m = Mock{};
    m.hook = 0x002100;
    m.phoneTask = false;
    assert(phone::install());
    phone::Home home;
    home.caption.init();
    auto tick = [&](uint64_t now, bool a = false, bool cancel = false, bool ready = true) {
        return home.tick(now, ready, a, cancel);
    };
    auto focus = [] { poll(phone::focus, m.tile); };
    auto choose = [] { poll(phone::selectItem, phone::launch); };
    auto leave = [] { poll(phone::selectItem, 0xDE4D21CB); };
    auto settings = [] { poll(phone::focus, 0xA4FEB6F7); };
    // Premier écran, focus transitoire et autre application.
    m.phoneOpen = true;
    focus();
    assert(tick(100) == Launch::none && !home.hint && !m.caption);
    settings();
    choose();
    assert(tick(135, true) == Launch::none && tick(300) == Launch::none && !m.caption);
    // L'événement explicite est immédiat même avant l'affichage du nom.
    focus();
    choose();
    assert(tick(400, true) == Launch::event && tick(500) == Launch::none);
    assert(tick(560) == Launch::none && m.named && m.caption && !home.hint);
    assert(tick(580, true) == Launch::none);
    leave();
    assert(tick(700) == Launch::none && !m.caption && !home.hint);
    choose();
    assert(tick(710) == Launch::none);
    // Appui sans ITEM_SELECTED, puis événement en retard ou navigation.
    focus();
    assert(tick(800, true) == Launch::none && tick(912) == Launch::button && tick(920) == Launch::none);
    assert(tick(1000, true) == Launch::none);
    choose();
    assert(tick(1020) == Launch::event && tick(1100) == Launch::none);
    assert(tick(1120, true) == Launch::none);
    settings();
    focus();
    assert(tick(1300) == Launch::none && tick(1500) == Launch::none && m.caption);
    assert(tick(1510, true) == Launch::none && tick(1520, false, true) == Launch::none);
    assert(tick(1600) == Launch::none);
    assert(tick(1610, true) == Launch::none && tick(2100) == Launch::none);
    // Une nouvelle grille ne réutilise jamais l'ancienne sélection.
    ++m.shown;
    choose();
    assert(tick(2200, true) == Launch::none && !m.caption && !home.hint);
    assert(tick(2400) == Launch::none);
    ++m.shown;
    focus();
    assert(tick(2500) == Launch::none && tick(2700) == Launch::none && m.caption);
    m.phoneOpen = false;
    assert(tick(2710, true) == Launch::none && !m.caption);
    m.phoneOpen = true;
    assert(tick(2840) == Launch::none && !m.caption);
    focus();
    choose();
    leave();
    assert(tick(2850, true) == Launch::none);
    m.phoneOpen = false;
    focus();
    assert(tick(2860, true) == Launch::none);
    m.phoneOpen = true;
    assert(tick(2980) == Launch::none);
    leave();
    focus();
    choose();
    assert(tick(2985, true, false, false) == Launch::none);
    assert(tick(2990) == Launch::none);
    leave();
    // Un échec du dessin ne doit ni bloquer l'accès ni libérer une autre couche.
    m.refuseCaption = true;
    focus();
    assert(tick(3000) == Launch::none && tick(3200) == Launch::none && home.hint && !m.caption);
    choose();
    assert(tick(3300) == Launch::event);
    assert(tick(3320, true) == Launch::none);
    poll(phone::selectItem, 0x1234);
    assert(tick(3370) == Launch::none && tick(3500) == Launch::none);
    home.caption.shutdown();
    assert(!m.layers && !m.caption);
    phone::remove();
    puts("OK  Focus du téléphone, validation rapide, secours A, fermeture, nouvelle grille et légende.");
}
void call() {
    frame(VK_END);
    frame(VK_RETURN);
    frame(VK_RETURN);
}
void frames(int count = 7) {
    for (int i = 0; i < count; ++i) frame();
}
void confirmRecall() {
    assert(strstr(m.screen, "Ranger le véhicule"));
    frame(VK_RETURN);
    assert(strstr(m.screen, "Retirer le véhicule") && strstr(m.screen, "contenu du coffre"));
    frame(VK_DOWN);
    frame(VK_RETURN);
}
void organizationTest(const fs::path& dir) {
    fs::create_directory(dir);
    // Ancienne collection, y compris deux voitures identiques et une fiche 100.
    std::string old = header(1);
    for (int i = 0; i < 100; ++i)
        old += i == 5 || i == 13 || i == 99 ? hex(buffalo) + " ffff4321 103 104\n" : "0\n";
    old += "#" + hex(checksum(old)) + "\n";
    const auto path = dir / "vehicules.gl", backup = dir / "vehicules.gl.bak";
    assert(Store::atomicWrite(path, old));
    Store store;
    store.open(dir);
    std::string bytes;
    assert(store.canWrite() && store.used() == 3 && store[99] == saved && !store[199].model);
    assert(Store::read(path, bytes) == Store::Read::ok && bytes == old);
    assert(store.setFavorite(13, true) && store.setFavorite(5, true));
    assert(!store.setFavorite(13, true) && !store.setFavorite(0, true));
    assert(store.move(13, 5, false) && store.move(13, 199, false));
    assert(store.atPosition(5) == 13 && store.number(5) == 200 && store.atPosition(0, true) == 13);
    assert(store.move(0, 1, true) && store.move(1, 49, true));
    store.open(dir);
    assert(store.atPosition(49, true) == 13 && store.atPosition(0, true) == 5 && store.number(13) == 6);
    assert(store.update(13, upgraded) && store.favorite(13)); // atelier
    assert(store.update(13, saved, nullptr, true) && !store.favorite(13));
    assert(store.update(5, {}) && !store.favorite(5)); // vente ou suppression
    assert(store.favoriteCount() == 0 && !store.move(0, 1, false));
    for (int i = 0; i <= 50; ++i) {
        assert(store.update(i, saved));
        assert(store.setFavorite(i, true) == (i < 50));
    }
    assert(store.favoriteCount() == 50 && store.move(0, 49, true));
    Store concurrent;
    concurrent.open(dir);
    assert(store.setFavorite(29, false) && store.setFavorite(50, true));
    assert(!concurrent.move(0, 1, true) && !concurrent.canWrite());
    store.open(dir);
    assert(store.atPosition(29, true) == 50 && store.atPosition(49, true) == 0);
    Fleet fleet{};
    Positions invalid;
    invalid.general[0] = 1;
    assert(!decode(encode(fleet, invalid), fleet));
    invalid = {};
    invalid.favorites[0] = 15;
    assert(!decode(encode(fleet, invalid), fleet));
    fleet[15] = saved;
    invalid.favorites[1] = 15;
    assert(!decode(encode(fleet, invalid), fleet));
    assert(Store::atomicWrite(path, "incomplet"));
    store.open(dir);
    assert(store.recovered && !store.canWrite() && store.favoriteCount() == 49 && store.number(5) == 200);
    fs::remove(path);
    fs::remove(backup);
    removeTestDirectory(dir);
    puts("OK  Organisation, conversion 100 vers 200, ordre indépendant, limite de 50, secours et conflits.");
}

void immersiveAppTest(const fs::path& dir) {
    const auto asi = dir / "GarageLibre.asi", data = dir / "GarageLibre", folder = data / "photos";
    fs::create_directory(dir);
    fs::copy_file(".build/sim/GarageLibre.asi", asi);
    Store fleet;
    fleet.open(data);
    assert(fleet.update(0, saved) && fleet.setFavorite(0, true));
    assert(photos::save(folder, 0, saved, photos::Pixels(512*256, 0xFF002244)));
    auto keys = [](std::initializer_list<DWORD> list) { for (auto k : list) frame(k); };
    auto openApp = [] {
        m.phoneOpen = true;
        poll(phone::focus, m.tile);
        poll(phone::selectItem, phone::launch);
        frame(VK_GAMEPAD_A);
        assert(m.locked);
    };
    auto onPhone = [](const char* text) {
        assert(m.locked && m.caption && m.phoneApp && m.layers == 1 && !m.recording);
        assert(!*m.screen && m.drawn == -1 && strstr(m.appText, text));
    };
    start(asi, true, build, 0x002100, true);
    openApp();
    assert(strstr(m.screen, "Page 1 / 20") && !m.phoneApp);
    Sleep(270);
    keys({'O', VK_UP, VK_UP, VK_RETURN});
    onPhone("Application immersive");
    assert(m.blockX && m.blockY);
    frame(VK_BACK);
    onPhone("★ Buffalo (2007)");
    assert(m.appPicture == 0);
    frame(VK_GAMEPAD_Y);
    onPhone("Page 1 / 5");
    frame(VK_LEFT);
    onPhone("Page 5 / 5");
    assert(m.appPicture == -1);
    keys({VK_BACK, VK_GAMEPAD_X, VK_UP, VK_UP, VK_UP, VK_RIGHT, VK_BACK});
    onPhone("VÉHICULE ENREGISTRÉ");
    assert(m.appPicture == 236);
    frame(VK_DOWN);
    assert(m.appPicture == -1);
    frame(VK_UP);
    assert(m.appPicture != 236);
    frame();
    assert(m.appPicture == 236); // Pas d’attente de rafraîchissement après la mise à jour.
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_RIGHT});
    onPhone("Page 2 / 20");
    keys({VK_BACK, VK_RETURN, VK_UP, VK_RETURN});
    onPhone("Effacer");
    frame(VK_DOWN);
    m.phoneOpen = false;
    frame(VK_RETURN); // L'écran a disparu juste avant la confirmation.
    Sleep(270);
    frame();
    assert(!m.caption && !m.locked && !m.charges && !m.spawns);
    fleet.open(data);
    assert(fleet[0] == saved);
    Settings prefs;
    prefs.open(data);
    assert(prefs.immersiveApp && prefs.pictures && !prefs.immersive && !prefs.debug);
    frame(VK_END);
    assert(strstr(m.screen, "Page 1 / 20") && m.drawn != 236 && !m.caption);
    frame(); // La texture réutilisée devient lisible à l’image suivante.
    assert(m.drawn == 236 && !m.caption);
    stop();

    start(asi, true, build, 0x002100, true);
    m.phoneOpen = true;
    poll(phone::focus, m.tile);
    frame();
    Sleep(165);
    frame(VK_GAMEPAD_A); // Ouverture de secours sans événement de sélection.
    Sleep(85);
    frame();
    onPhone("VÉHICULE ENREGISTRÉ");
    Sleep(270);
    keys({'O', VK_UP, VK_UP, VK_LEFT});
    assert(!m.caption && strstr(m.screen, "Application immersive"));
    frame(VK_RIGHT);
    onPhone("Application immersive");
    keys({VK_BACK, VK_GAMEPAD_B});
    assert(!m.caption && !m.locked);
    frame();
    assert(m.caption && !m.phoneApp && m.tileX == 308);
    stop();

    assert(prefs.change(-1, true, false, false, false, true));
    start(asi, true, build, 0x002100);
    openApp();
    onPhone("Page 1 / 20");
    Sleep(270);
    m.inCar = true;
    keys({VK_DOWN, VK_RETURN});
    onPhone("Payer");
    keys({VK_RETURN, 'O'});
    for (int i = 0; i < languageCount; ++i) {
        frame(VK_RIGHT);
        onPhone(translations[unsigned(T::ImmersiveApp)][i]);
    }
    frame(VK_RIGHT); // Retour au choix automatique avant les essais de repli.
    onPhone("Application immersive");
    assert(!m.charges);
    stop(); // Déchargement pendant le rendu.
    for (int failure = 0; failure < 3; ++failure) {
        start(asi, true, build, failure == 0 ? 0x000D00 : 0x002100);
        m.refuseLayer = failure == 1;
        m.refuseCaption = failure == 2;
        openApp();
        assert(!m.caption && strstr(m.screen, "Page 1 / 20"));
        stop();
    }
    fs::remove(photos::file(folder, 0));
    removeTestDirectory(folder);
    for (auto file : {"options.ini", "vehicules.gl", "vehicules.gl.bak"}) fs::remove(data / file);
    removeTestDirectory(data);
    fs::remove(asi);
    removeTestDirectory(dir);
    puts("OK  Immersion 1.3.0 : bascule, photos, commandes, paiement, fermeture, restauration de la tuile et repli.");
}

void picturesTest(const fs::path& dir) {
    const auto asi = dir / "GarageLibre.asi", data = dir / "GarageLibre", folder = data / "photos";
    fs::create_directory(dir);
    fs::copy_file(".build/sim/GarageLibre.asi", asi);
    Store fleet;
    fleet.open(data);
    assert(fleet.update(0, saved) && fleet.update(1, upgraded));
    assert(fleet.setFavorite(1,true));
    photos::Queue queue;
    queue.store = &fleet;
    queue.request(0,1);
    assert(queue.next == -1);
    queue.enable(true);
    queue.request(0,10);
    queue.request(1,20);
    assert(queue.next == 1 && queue.valid(1,upgraded) && !queue.valid(1,saved));
    queue.enable(false);
    assert(queue.next == -1 && !queue.valid(1,upgraded));
    photos::Pixels red(512*256,0xffff0000), blue(512*256,0xff0000ff), out;
    assert(photos::save(folder,0,saved,red) && photos::save(folder,1,upgraded,blue));
    assert(photos::load(folder,0,saved,out) && out==red && !photos::load(folder,0,upgraded,out));
    start(asi);
    frame(VK_END);
    assert(m.drawn==0 && !m.photoPixel);
    frame('O'); frame(VK_UP); frame(VK_UP); frame(VK_UP); frame(VK_RIGHT); frame(VK_BACK);
    assert(m.drawn==236 && m.photoPixel==red[0] && strstr(m.screen,"VÉHICULE ENREGISTRÉ"));
    frame(VK_DOWN);
    assert(m.drawn!=236); // Never show an old texture while an update is pending.
    frame();
    assert(m.drawn==236 && m.photoPixel==blue[0] && m.photoUpdates==1);
    frame('F'); frame();
    assert(m.drawn==236 && m.photoPixel==blue[0] && !m.spawns && !m.charges);
    stop();
    assert(fleet.move(1,0,false));
    start(asi);
    frame(VK_END);
    assert(m.drawn==236 && m.photoPixel==blue[0]);
    frame('O'); frame(VK_UP); frame(VK_UP); frame(VK_UP); frame(VK_LEFT); frame(VK_BACK);
    assert(m.drawn==0);
    stop();
    assert(fleet.update(1,saved));
    std::string bytes;
    assert(Store::read(photos::file(folder,0),bytes)==Store::Read::ok);
    bytes[90] ^= 1;
    assert(Store::atomicWrite(photos::file(folder,0),bytes));
    assert(!photos::load(folder,0,saved,out));
    start(asi);
    frame(VK_END); frame('O'); frame(VK_UP); frame(VK_UP); frame(VK_UP); frame(VK_RIGHT); frame(VK_BACK);
    assert(m.drawn==0 && !m.photoPixel);
    frame(VK_DOWN);
    assert(m.drawn==0 && !m.photoPixel);
    stop();
    for (int id : {0,1}) fs::remove(photos::file(folder,id));
    removeTestDirectory(folder);
    for (auto name : {"options.ini","vehicules.gl","vehicules.gl.bak"}) fs::remove(data/name);
    removeTestDirectory(data);
    fs::remove(asi);
    removeTestDirectory(dir);
    puts("OK  Photos 1.2.0 : modèle identique, favoris, tri, persistance, pièces modifiées, fichier corrompu et repli.");
}

void favoritesMenuTest(const fs::path& dir) {
    const auto asi = dir / "GarageLibre.asi", data = dir / "GarageLibre";
    fs::create_directory(dir);
    fs::copy_file(".build/sim/GarageLibre.asi", asi);
    Store fleet;
    fleet.open(data);
    assert(fleet.update(5, saved) && fleet.update(13, continuity::record));
    trunk::Archive cargo;
    assert(cargo.open(data, 13, continuity::record.model));
    assert(cargo.store({{trunk::places[1], trunk::Bag{0x970d49ae, {{0x446b2ffd, 4}}}}}));
    const auto keys = [](std::initializer_list<DWORD> list) { for (auto key : list) frame(key); };
    start(asi);
    keys({VK_END, VK_RIGHT, VK_DOWN, VK_DOWN, VK_DOWN});
    assert(strstr(m.screen, "14\nSchafter S - 1 sac") && strstr(m.screen, "2 / 200"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_DOWN, VK_RETURN});
    assert(strstr(m.screen, "★ Schafter S - 1 sac"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_LEFT, VK_DOWN, VK_DOWN});
    assert(strstr(m.screen, "Intervertir"));
    frame(VK_GAMEPAD_A);
    assert(strstr(m.screen, "06\n★ Schafter S - 1 sac"));
    keys({VK_RIGHT, VK_UP, VK_UP, VK_RETURN, VK_DOWN, VK_DOWN, VK_DOWN, VK_RETURN});
    assert(strstr(m.screen, "14\n★ Buffalo"));
    frame(VK_GAMEPAD_Y);
    assert(m.blockY && m.disabledY == 15 && strstr(m.screen, "2 / 50") && strstr(m.screen, "Page 1 / 5"));
    assert(strstr(m.screen, "01\nSchafter S - 1 sac") && strstr(m.screen, "02\nBuffalo"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_DOWN, VK_RETURN});
    assert(strstr(m.screen, "01\nBuffalo") && strstr(m.screen, "02\nSchafter S - 1 sac"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_LEFT, VK_BACK});
    assert(strstr(m.screen, "Page 1 / 5") && strstr(m.screen, "02\nSchafter S"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_LEFT, VK_RETURN});
    assert(strstr(m.screen, "42\nSchafter S - 1 sac") && !m.charges && !m.spawns);
    frame('F');
    assert(strstr(m.screen, "14\n★ Buffalo") && strstr(m.screen, "Page 2 / 20"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_RIGHT, VK_RETURN});
    assert(strstr(m.screen, "24\n★ Buffalo") && cargo.unchanged());
    keys({'O', VK_UP, VK_RIGHT, VK_BACK, VK_END});
    stop();
    fleet.open(data);
    assert(fleet.atPosition(5) == 13 && fleet.atPosition(23) == 5 && fleet.atPosition(41, true) == 13);
    start(asi);
    keys({VK_END, 'F', VK_RETURN, VK_RETURN});
    frames();
    assert(m.spawns == 1 && m.spawned == buffalo && strstr(m.message, "3/3"));
    frame(VK_END);
    assert(strstr(m.screen, "01\nBuffalo (2007)\nSorti") && strstr(m.screen, "Page 1 / 5"));
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_DOWN, VK_RETURN});
    assert(strstr(m.screen, "01\nLibre") && !m.deleteCalls);
    keys({VK_RETURN, VK_LEFT, VK_RETURN, VK_BACK, 'F'});
    assert(strstr(m.screen, "Page 1 / 20") && !m.charges);
    frame('F');
    keys({VK_RETURN, VK_RIGHT, VK_RIGHT, VK_DOWN, VK_DOWN, VK_DOWN, VK_RETURN});
    assert(strstr(m.screen, "01\nBuffalo (2007)\nSorti") && !m.charges);
    keys({VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_RIGHT, VK_RETURN});
    assert(strstr(m.screen, "11\nBuffalo (2007)\nSorti") && m.spawns == 1);
    keys({'F', VK_RETURN, VK_DOWN, VK_DOWN, VK_RETURN, VK_RIGHT, VK_RETURN});
    assert(strstr(m.screen, "34\n★ Buffalo (2007)\nSorti"));
    keys({'F', VK_RETURN});
    confirmRecall();
    frame();
    assert(m.deleteCalls == 1 && cargo.unchanged());
    stop();
    // Les deux dernières places sont utilisables, même après redémarrage.
    start(asi);
    m.inCar = true;
    keys({VK_END, VK_UP, VK_RETURN});
    assert(!m.locked && strstr(m.message, "200"));
    keys({VK_END, VK_GAMEPAD_Y, VK_UP, VK_RETURN, VK_RETURN});
    assert(strstr(m.screen, "50\nBuffalo (2007)\nSorti") && strstr(m.screen, "Page 5 / 5"));
    keys({VK_GAMEPAD_Y, 'O', VK_UP, VK_LEFT, VK_BACK});
    assert(strstr(m.screen, "200\n★ Buffalo (2007)\nSorti") && !m.charges);
    stop();
    fleet.open(data);
    Settings prefs;
    prefs.open(data);
    assert(!prefs.debug && fleet[199] == saved && fleet.atPosition(49, true) == 199);
    for (auto file : {"options.ini", "vehicules.gl", "vehicules.gl.bak", "coffre-14.glc", "coffre-6.txt",
                      "coffre-6.glc", "coffre-200.txt", "parking.glp"}) fs::remove(data / file);
    removeTestDirectory(data);
    fs::remove(asi);
    removeTestDirectory(dir);
    puts("OK  Favoris Y/F, échange 14 et 6, deux listes, déplacement à vide, étoile, coffre, rappel et débogage.");
}

void suspectPreviewTest(const fs::path& dir) {
    // Ces variables sont locales au processus du simulateur.
    constexpr auto suspect = L"SUSPECT_NATIVE_GAME_DIR";
    constexpr auto vice = L"VICEHOOK_GAME_DIR";
    constexpr auto larp = L"LARP_GAME_DIR";
    const auto asi = dir / "GarageLibre.asi", data = dir / "GarageLibre";
    const auto game = dir / L"Jeu été", ui = game / "data/ttdb/ui";
    const auto store = ui / "ttdb_ui.ttpf";
    const auto ini = dir / "ViceHook.ini";
    fs::create_directories(ui);
    fs::copy_file(".build/sim/GarageLibre.asi", asi);
    Store fleet;
    fleet.open(data);
    assert(fleet.update(0, continuity::record));
    const auto hookPath = [&] {
        wchar_t path[1024]{};
        assert(GetEnvironmentVariableW(vice, path, 1024) < 1024);
        return std::wstring(path);
    };
    for (auto name : {suspect, vice, larp}) SetEnvironmentVariableW(name, nullptr);
    start(asi);
    assert(hookPath().empty());
    stop();
    assert(SetEnvironmentVariableW(suspect, game.c_str()));
    start(asi);
    assert(hookPath().empty());
    stop();
    std::ofstream(store, std::ios::binary) << "test";
    start(asi);
    assert(hookPath() == game.native());
    frame(VK_END);
    assert(m.drawn == 0 && std::string_view(m.imagePath) == "game-preview:v/d88be6b046b055e2");
    stop();
    assert(hookPath().empty());
    start(asi);
    assert(SetEnvironmentVariableW(vice, L"autre"));
    stop();
    assert(hookPath() == L"autre");
    start(asi);
    assert(hookPath() == L"autre");
    stop();
    assert(hookPath() == L"autre");
    assert(SetEnvironmentVariableW(vice, nullptr) && SetEnvironmentVariableW(larp, L"Vodka"));
    start(asi);
    assert(hookPath().empty());
    stop();
    assert(SetEnvironmentVariableW(larp, nullptr));
    std::ofstream(ini) << "[vicerpf]\ngame=C:\\autre\\Game\n";
    start(asi);
    assert(hookPath().empty());
    stop();
    assert(SetEnvironmentVariableW(suspect, nullptr));
    for (const auto& file : {ini, store, data / "vehicules.gl", data / "options.ini", asi}) fs::remove(file);
    for (const auto& folder : {ui, ui.parent_path(), game / "data", game, data, dir}) removeTestDirectory(folder);
    puts("OK  Suspect Native, chemin Unicode avant aperçu, dossier absent, priorité des réglages et déchargement.");
}
void parkedListTest(const fs::path& dir) {
    const auto asi = dir / "GarageLibre.asi", data = dir / "GarageLibre";
    fs::create_directory(dir);
    fs::copy_file(".build/sim/GarageLibre.asi", asi);
    Store fleet;
    fleet.open(data);
    auto car = continuity::record;
    for (uint32_t i = 0; i < 199; ++i) car.parts.push_back(0x1000u + i);
    assert(fleet.update(0, car));
    start(asi, true, build, 0x002100);
    m.parkedAtHome = m.visible = m.official = true;
    m.model = m.spawned = car.model;
    m.spawns = 1;
    m.installed = 2;
    m.extraParts = 200;
    m.stockExtra = 0xA55A;
    m.pos = {14,20,31};
    m.airborne = false;
    Sleep(1150);
    frame();
    Sleep(400);
    frame();
    assert(m.parkingScans >= 2 && !m.inCar && !m.playerInCopy);
    frame(VK_END);
    assert(strstr(m.screen, "01\nSchafter S\nSorti\n02\n"));
    frame(VK_RETURN);
    assert(strstr(m.screen, "Le jeu protège encore") && !strstr(m.screen, "Utilise son garage"));
    frame(VK_RETURN);
    assert(!m.requested && m.spawns == 1 && !m.moves && !m.deleteCalls && !m.inventoryReads);
    assert(!fs::exists(data / "parking.glp"));
    m.official = false;
    frame(VK_BACK);
    frame(VK_RETURN);
    assert(strstr(m.screen, "Ranger le véhicule") && fs::exists(data / "parking.glp"));
    stop();
    for (auto file : {"vehicules.gl", "parking.glp", "options.ini"}) fs::remove(data / file);
    removeTestDirectory(data);
    fs::remove(asi);
    removeTestDirectory(dir);
    puts("OK  ASI et téléphone, Schafter S déjà sortie à pied, protection, livraison bloquée puis rangement proposé.");
}
void bagListTest(const fs::path& dir) {
    using namespace gl::trunk;
    const int previous = language;
    for (language = 0; language < languageCount; ++language) {
        assert(bagsInTrunk(0).empty());
        for (unsigned n = 1; n <= 10; ++n) {
            const auto label = bagsInTrunk(n);
            assert(label.find(std::to_string(n)) != label.npos && label.find("{}") == label.npos);
        }
    }
    language = 6;
    assert(bagsInTrunk(2) == "2 torby w bagażniku" && bagsInTrunk(5) == "5 toreb w bagażniku");
    language = 7;
    assert(bagsInTrunk(4) == "4 сумки в багажнике" && bagsInTrunk(10) == "10 сумок в багажнике");
    language = previous;
    const auto asi = dir / "GarageLibre.asi", data = dir / "GarageLibre";
    fs::create_directory(dir);
    fs::copy_file(".build/sim/GarageLibre.asi", asi);
    assert(!fs::exists(dir / "Kerosene"));
    Store fleet;
    fleet.open(data);
    constexpr uint64_t manana = 0x3ff96578a9e94cceull;
    assert(fleet.update(0, saved));
    for (int i : {1, 2, 3, 4, 5, 6, 7, 99}) assert(fleet.update(i, Car{manana, {}}));
    const Contents one{{places[1], Bag{0x970d49ae, {{0x446b2ffd, 4}}}}};
    Contents two = one;
    two[places[0]] = Bag{0xf8b3aa4, {{0x4d394efd, 27}}};
    const auto write = [&](const char* name, const std::string& bytes) {
        std::ofstream(data / name, std::ios::binary) << bytes;
    };
    write("coffre-2.glc", pack(1, buffalo, one)); // mauvais modèle
    write("coffre-3.glc", pack(3, manana, one)); // mauvais numéro
    write("coffre-4.glc", pack(3, manana, one));
    write("coffre-5.glc", pack(4, manana, two));
    write("coffre-6.glc", pack(5, manana, {}));
    write("coffre-6.glc.bak", pack(5, manana, two));
    write("coffre-7.glc", pack(6, manana, one) + "!");
    write("coffre-8.txt", pack(7, manana, two));
    write("coffre-9.glc", pack(8, manana, two)); // emplacement libre
    write("coffre-100.glc", pack(99, manana, two));
    const auto initial = [&] {
        assert(strstr(m.screen, "02\nManana (1977)\n03\nManana (1977)\n04\nManana (1977) - 1 sac dans le coffre\n"
                                 "05\nManana (1977) - 2 sacs dans le coffre\n06\nManana (1977)\n07\nManana (1977)\n"
                                 "08\nManana (1977)\n09\nLibre\n"));
        assert(!strstr(m.screen, "Sorti") && !strstr(m.screen, "Coffre  #") && !strstr(m.screen, "Rangé  #"));
        assert(!m.spawns && !m.requested && !m.inventoryRequests && !m.inventoryReads);
    };
    start(asi);
    frame(VK_END);
    initial();
    assert(m.drawn == 0 && std::string_view(m.imagePath) == "game-preview:v/ae8bd287a5d6183d");
    for (int i = 0; i < 3; ++i) frame(VK_DOWN);
    assert(m.drawn == 0 && std::string_view(m.imagePath) == "game-preview:v/83d3cbf4ffa1291a");
    assert(strstr(m.screen, "Manana (1977) - 1 sac dans le coffre"));
    for (int i = 0; i < 3; ++i) frame(VK_UP);
    for (int page = 0; page < 9; ++page) frame(VK_RIGHT);
    assert(strstr(m.screen, "100\nManana (1977) - 2 sacs dans le coffre"));
    for (int page = 0; page < 9; ++page) frame(VK_LEFT);
    initial();
    frame('O');
    frame(VK_RIGHT);
    frame(VK_BACK);
    assert(strstr(m.screen, "Manana (1977) - 1 bag in trunk") && strstr(m.screen, "Manana (1977) - 2 bags in trunk"));
    frame('O');
    frame(VK_LEFT);
    frame(VK_BACK);
    initial();
    // Nouvelle lecture à la réouverture, même si le plugin reste chargé.
    frame(VK_END);
    write("coffre-4.glc", pack(3, manana, {}));
    frame(VK_END);
    assert(strstr(m.screen, "04\nManana (1977)\n05\nManana (1977) - 2 sacs"));
    assert(!m.spawns && !m.inventoryReads && !m.inventoryRequests);
    // Un sac rempli de 21 objets compte pour un seul sac, y compris après rangement.
    m.schafter = true;
    m.inventory = int(0xa20002c7u);
    m.items = 1;
    m.airborne = false;
    frame(VK_RETURN);
    frame(VK_RETURN);
    frames();
    assert(m.spawns == 1);
    call();
    assert(strstr(m.screen, "Sacs de butin sauvegardés"));
    frame(VK_DOWN);
    frame(VK_RETURN);
    frame(VK_END);
    assert(strstr(m.screen, "01\nBuffalo (2007) - 1 sac dans le coffre\n02\n") && !m.visible && !m.deleteCalls);
    assert(!strstr(m.screen, "Coffre  #") && !strstr(m.screen, "Sorti"));
    frame(VK_RETURN);
    assert(!strstr(m.screen, "Libérer") && strstr(m.screen, "Appeler le véhicule"));
    frame(VK_RETURN);
    frame(VK_END);
    assert(m.moves == 1 && m.spawns == 1 && strstr(m.screen, "Buffalo (2007) - 1 sac dans le coffre\nSorti\n"));
    // Pendant que la liste reste ouverte, la prochaine sauvegarde du coffre vide
    // doit retirer le compteur, même si la page et la sélection ne changent pas.
    m.items = 0;
    m.onWheels = true;
    Sleep(1600);
    frame();
    assert(strstr(m.screen, "01\nBuffalo (2007)\nSorti\n02\n") && !strstr(m.screen, "Buffalo (2007) - "));
    m.items = 1;
    frame(VK_RETURN);
    frame(VK_BACK);
    assert(strstr(m.screen, "Buffalo (2007) - 1 sac dans le coffre\nSorti\n"));
    stop();
    start(asi);
    frame(VK_END);
    assert(strstr(m.screen, "01\nBuffalo (2007) - 1 sac dans le coffre\n02\n") && !m.spawns && !m.inventoryReads);
    stop();
    for (auto file : {"options.ini", "vehicules.gl", "vehicules.gl.bak", "coffre-1.txt", "coffre-1.glc",
                      "coffre-1.glc.bak", "coffre-2.glc", "coffre-3.glc", "coffre-4.glc", "coffre-5.glc", "coffre-6.glc",
                      "coffre-6.glc.bak", "coffre-7.glc", "coffre-8.txt", "coffre-9.glc", "coffre-100.glc"})
        fs::remove(data / file);
    removeTestDirectory(data);
    assert(!fs::exists(dir / "Kerosene"));
    fs::remove(asi);
    removeTestDirectory(dir);
    puts("OK  Liste des sacs, fichiers vérifiés, 100e fiche, langues, rangement et redémarrage sans livraison.");
}

void features(const fs::path& dir) {
    const auto asi = dir / L"GarageLibre.asi", data = dir / L"GarageLibre";
    fs::create_directory(dir);
    fs::copy_file(L".build/sim/GarageLibre.asi", asi);
    assert(baseFee(modelKey("schafters")) == 12150 && baseFee(modelKey("carbonizzare")) == 28300);
    assert(baseFee(buffalo) == 8000 && baseFee(42) == 6000);
    for (const auto& row : translations) {
        const auto count = [](const char* value) {
            assert(value && *value);
            return std::count(value, value + strlen(value), '{');
        };
        for (auto value : row) assert(count(value) == count(row[0]));
    }
    start(asi);
    assert(!m.dictionaries && !m.reads);
    frame(VK_END);
    assert(strstr(m.screen, "VÉHICULES PARTAGÉS") && strstr(m.screen, "O   Options"));
    assert(m.tileSwap == 77 && m.logoDraws == 1);
    assert(m.blockX && m.disabledX == 15);
    frame(VK_GAMEPAD_X);
    assert(strstr(m.screen, "Enregistrement immersif") && strstr(m.screen, "Désactivé"));
    assert(strstr(m.screen, "Retirer les véhicules vendus"));
    frame(VK_UP);
    assert(strstr(m.screen, "Détails de débogage") && strstr(m.screen, "Afficher les identifiants"));
    frame(VK_UP);
    assert(strstr(m.screen, "Application immersive") && strstr(m.screen, "Affiche Car Slots"));
    frame(VK_UP);
    assert(strstr(m.screen, "Aperçus personnalisés") && strstr(m.screen, "Affiche les pièces"));
    frame(VK_UP);
    assert(strstr(m.screen, "Une vente efface la fiche et son butin."));
    frame(VK_RIGHT);
    assert(strstr(m.screen, "Activé"));
    frame(VK_LEFT);
    assert(!strstr(m.screen, "Activé"));
    assert(m.blockX && m.disabledX == 15);
    frame(VK_GAMEPAD_X);
    assert(strstr(m.screen, "VÉHICULES PARTAGÉS") && m.blockX && m.disabledX == 15);
    frame(VK_BACK);
    frame(VK_GAMEPAD_X);
    assert(!m.locked && !m.blockX && !m.disabledX);
    frame(VK_END);
    frame(VK_GAMEPAD_X);
    for (int i = 0; i < languageCount; ++i) {
        frame(VK_RIGHT);
        assert(strstr(m.screen, languageNames[i]));
        assert(strstr(m.screen, translations[unsigned(T::Immersive)][i]));
    }
    frame(VK_RIGHT);
    assert(strstr(m.screen, "Jeu · Français"));
    frame(VK_RIGHT);
    frame(VK_DOWN);
    frame(VK_RETURN);
    assert(strstr(m.screen, "Immersive registration") && strstr(m.screen, "‹  On"));
    stop();
    const auto folder = dir / "loose/CarSlots/stream";
    fs::create_directories(folder);
    std::ofstream(folder / "carslots.ztd") << "test";
    start(asi);
    Sleep(230);
    frame(VK_END);
    assert(m.dictionaries == 2 && m.icon == modelKey("app_icon_carslots") && m.swapped == m.icon && !m.tileSwap);
    assert(strstr(m.screen, "SHARED VEHICLES"));
    frame('O');
    frame(VK_LEFT);
    frame(VK_BACK);
    assert(strstr(m.screen, "VÉHICULES PARTAGÉS"));
    frame(VK_END);
    m.lang = 2;
    frame(VK_END);
    assert(strstr(m.screen, "GEMEINSAME FAHRZEUGE"));
    frame(VK_END);
    m.lang = 1;
    frame(VK_END);
    puts("OK  13 langues, mode automatique, préférences et icône facultative.");
    m.inCar = true;
    m.money = 8000;
    frame(VK_RETURN);
    assert(strstr(m.screen, "Payer $8 000") && !m.charges);
    frame(VK_RETURN); // Annulation par défaut.
    assert(!fs::exists(data / "vehicules.gl") && !m.charges);
    const auto pay = [] { frame(VK_DOWN); frame(VK_RETURN); };
    frame(VK_RETURN);
    m.money = 7999; // Nouvelle vérification au débit.
    pay();
    assert(strstr(m.message, "insuffisantes") && m.money == 7999 && !m.charges);
    m.money = -1;
    frame(VK_RETURN);
    assert(strstr(m.message, "indisponible"));
    m.money = 8000;
    frame(VK_RETURN);
    m.model = modelKey("carbonizzare");
    pay();
    assert(strstr(m.message, "annulé") && !m.charges);
    m.model = buffalo;
    m.failPayment = true;
    frame(VK_RETURN);
    pay();
    assert(strstr(m.message, "refusé") && !fs::exists(data / "vehicules.gl"));
    m.failPayment = false;
    frame(VK_RETURN);
    pay();
    Store stored;
    stored.open(data);
    assert(!m.locked && stored[0] == saved && m.charges == 1 && m.money == 0);
    frame(VK_END);
    assert(strstr(m.screen, "Sorti\n"));
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    m.model = modelKey("carbonizzare");
    pay();
    stored.open(data);
    assert(!m.locked && stored[0].model == m.model && !m.money && m.charges == 1);
    frame(VK_END);
    frame(VK_RETURN);
    frame(VK_UP);
    frame(VK_RETURN);
    assert(strstr(m.screen, "Effacer"));
    pay();
    stored.open(data);
    assert(stored.used() == 0 && !m.money && !m.refunds);
    m.money = 30000;
    // Le fichier reste lisible mais Windows refuse son remplacement après le débit.
    HANDLE handle = CreateFileW((data / "vehicules.gl").c_str(), GENERIC_READ, FILE_SHARE_READ,
                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(handle != INVALID_HANDLE_VALUE);
    frame(VK_RETURN);
    pay();
    CloseHandle(handle);
    stored.open(data);
    assert(stored.used() == 0 && m.charges == 2 && m.refunds == 1 && m.money == 30000);
    assert(!strstr(m.screen, "Sorti"));
    m.model = 42;
    frame(VK_RETURN);
    assert(strstr(m.screen, "Payer $6 000") && !strstr(m.screen, "WAiNK"));
    assert(m.blockX && m.disabledX == 15);
    frame(VK_UP);
    frame(VK_UP);
    frame(VK_RETURN);
    assert(strstr(m.screen, "VÉHICULES PARTAGÉS") && m.charges == 2);
    frame(VK_RETURN);
    pay();
    stored.open(data);
    assert(!m.locked && m.charges == 3 && m.money == 24000 && stored[0].model == 42);
    frame(VK_END);
    frame('O');
    frame(VK_DOWN);
    frame(VK_LEFT);
    frame(VK_BACK);
    const int reads = m.reads;
    frame(VK_DOWN);
    frame(VK_RETURN);
    stored.open(data);
    assert(!m.locked && m.reads == reads && m.charges == 3 && stored.used() == 2);
    frame(VK_END);
    const auto out = strstr(m.screen, "Sorti\n");
    assert(out && !strstr(out + 1, "Sorti"));
    frame(VK_RETURN);
    assert(strstr(m.screen, "Ranger le véhicule #3"));
    frame(VK_BACK);
    frame(VK_UP);
    frame(VK_RETURN);
    assert(strstr(m.screen, "Appeler le véhicule"));
    stop();
    assert(!m.swapped);
    for (auto file : {"options.ini", "vehicules.gl", "vehicules.gl.bak"}) fs::remove(data / file);
    removeTestDirectory(data);
    fs::remove(folder / "carslots.ztd");
    removeTestDirectory(folder);
    removeTestDirectory(folder.parent_path());
    removeTestDirectory(dir / "loose");
    fs::remove(asi);
    removeTestDirectory(dir);
    puts("OK  Solde exact, fonds insuffisants, changement de modèle, annulation, refus, débit unique,");
    puts("    remboursement sur erreur disque, remplacement, suppression, forfait 6 000 $, X et mode gratuit.");
}

void integration(const fs::path& dir) {
    const auto asi = dir / L"GarageLibre.asi", data = dir / L"GarageLibre";
    fs::copy_file(L".build/sim/GarageLibre.asi", asi);
    assert(!fs::exists(dir / "Kerosene"));
    host = ConvertThreadToFiber(nullptr);
    assert(host);
    immersiveAppTest(dir / "immersive");
    start(asi, true, 1234);
    assert(strstr(m.message, "1.0.2.1") && !m.watcher && !m.tile);
    stop();
    start(asi);
    assert(m.watcher && m.tile);
    constexpr uint32_t focus = 0x984750E7, select = 0xB841988C, launch = 0xE15DE0A1;
    poll(focus, m.tile, 12);
    poll(select, launch);
    frame();
    assert(!m.locked);
    poll(focus, m.tile);
    poll(focus, 0xA4FEB6F7);
    poll(select, launch);
    frame();
    assert(!m.locked);
    poll(focus, m.tile);
    poll(select, 0x1234);
    poll(select, launch, 0xC44A10D7, 0);
    frame();
    assert(!m.locked && !strstr(m.screen, "Car Slots"));
    Sleep(160);
    frame();
    assert(!m.locked && strstr(m.screen, "Car Slots"));
    poll(select, launch);
    frame(VK_GAMEPAD_A);
    assert(m.locked && strstr(m.screen, "Page 1 / 20") && strstr(m.screen, "Car Slots"));
    Sleep(270);
    frame(VK_GAMEPAD_DPAD_LEFT);
    assert(strstr(m.screen, "Page 20 / 20"));
    frame(VK_GAMEPAD_DPAD_RIGHT);
    frame(VK_GAMEPAD_A);
    assert(strstr(m.message, "volant"));
    m.inCar = true;
    m.passenger = true;
    frame(VK_RETURN);
    assert(strstr(m.message, "conducteur"));
    m.passenger = false;
    m.speed = 10;
    frame(VK_RETURN);
    assert(strstr(m.message, "Arrête"));
    m.speed = 0;
    m.unreadable = true;
    frame(VK_RETURN);
    assert(strstr(m.message, "illisibles") && !fs::exists(data / L"vehicules.gl"));
    m.unreadable = false;
    frame(VK_RETURN);
    assert(!m.locked && strstr(m.message, "Buffalo (2007)"));
    Store check;
    check.open(data);
    assert(check.used() == 1 && check[0] == saved);
    frame(VK_END);
    assert(strstr(m.screen, "Sorti\n"));
    frame(VK_RETURN);
    confirmRecall();
    assert(!m.deleteCalls && !m.spawns && strstr(m.message, "occupants"));
    m.inCar = false;
    confirmRecall();
    frame();
    assert(m.originalGone && m.deleteCalls == 1 && !m.spawns && strstr(m.message, "rangé"));
    check.open(data);
    assert(check[0] == saved && !m.trackerRemovals && !m.owned && !m.wakes);
    stop();
    puts("OK  Chargement ASI, événements téléphone, manette, capture et refus.");

    start(asi, true, build, 0x002100);
    assert(m.watcher && m.shopWatcher && m.watcher != m.shopWatcher);
    m.phoneOpen = true;
    m.phoneTask = false;
    poll(focus, m.tile);
    frame();
    Sleep(165);
    frame();
    assert(!m.locked && m.caption && !strstr(m.screen, "Car Slots"));
    frame(VK_GAMEPAD_A);
    Sleep(85);
    frame();
    assert(!m.caption && m.locked && strstr(m.screen, "Page 1 / 20"));
    assert(m.tileSwap && !m.tileDraws);
    stop();

    // Native : l'ajout de la texture échoue, mais l'écran accepte notre couche.
    start(asi, true, build, 0x002100, true);
    assert(!m.tileSwap && !m.tileDraws && !m.caption);
    m.phoneOpen = true;
    poll(focus, 0xA4FEB6F7);
    frame();
    assert(m.caption && !m.named && m.tileX == 308 && m.tileY == 735 && m.tileDraws == 1);
    frame();
    assert(m.tileDraws == 1); // pas de redessin par image
    poll(focus, m.tile);
    frame();
    Sleep(160);
    frame();
    assert(m.caption && m.named && m.tileX == 308 && m.tileDraws == 2 && m.layers == 1);
    poll(select, launch);
    frame();
    assert(m.locked && m.caption && !m.named && m.tileX == 308);
    frame(VK_GAMEPAD_B);
    poll(focus, 1);
    frame();
    assert(!m.locked && m.caption);
    poll(select, launch);
    frame();
    assert(!m.caption);
    poll(focus, 0x0000FEFE);
    frame();
    assert(!m.caption); // écran interne d'une autre application
    m.stockApps = 10;
    ++m.shown;
    poll(focus, 1);
    frame();
    assert(m.caption && m.tileX == 308 && m.tileY == 618);
    poll(select, phone::exitScreen);
    frame();
    assert(!m.caption);
    m.stockApps = 16;
    ++m.shown;
    poll(focus, m.tile);
    frame();
    assert(!m.caption); // pas de position inventée sur une grille non reconnue
    stop();
    puts("OK  Icône Native sans DirectStorage, grille 10/14, légende partagée, autres applications et Legacy.");

    start(asi);
    poll(focus, m.tile);
    frame(VK_RETURN);
    assert(!m.locked);
    Sleep(125);
    frame();
    assert(m.locked && strstr(m.screen, "Page 1 / 20"));
    frame(VK_GAMEPAD_A);
    assert(strstr(m.screen, "Page 1 / 20"));
    stop();

    start(asi, false);
    assert(!m.tile && strstr(m.message, "Fin"));
    m.picture = -2;
    frame(VK_END);
    assert(strstr(m.screen, "Chargement") && m.drawn == -1);
    assert(strstr(m.screen, "Buffalo (2007)") && !m.thumbKey[0]);
    assert("game-preview:v/" + hex(modelKey("grid_sml_l_veh_buffalo")) == m.imagePath);
    m.picture = 0;
    Sleep(130);
    frame();
    assert(m.drawn == 0 && m.requests == 2);
    frame(VK_DOWN);
    assert(m.drawn == -1 && !strstr(m.screen, "APERÇU"));
    m.picture = -1;
    m.thumb = -2;
    frame(VK_UP);
    assert(m.drawn == -1 && hex(buffalo) == m.thumbKey);
    m.thumb = 8;
    Sleep(130);
    frame();
    assert(m.drawn == 8);
    frame(VK_DOWN);
    m.thumb = -1;
    frame(VK_UP);
    assert(m.drawn == -1 && strstr(m.screen, "Aperçu indisponible"));
    frame(VK_END);
    puts("OK  Aperçu différé, texture zéro, ligne libre, vignette de secours et absence d’image.");
    m.inCar = true;
    call();
    assert(strstr(m.message, "pied") && m.spawns == 0);
    m.inCar = false;
    m.full = true;
    frame(VK_RETURN);
    frame();
    assert(m.spawns == 0 && m.releases == 1 && strstr(m.message, "place"));
    m.full = false;
    m.failSpawn = true;
    call();
    frame();
    frame();
    assert(m.spawns == 1 && m.releases == 2 && strstr(m.message, "refusée"));
    m.failSpawn = false;
    m.ground = 34.8f;
    m.loaded = false;
    call();
    frame();
    assert(m.requested == buffalo && m.spawns == 1);
    m.loaded = true;
    for (int i = 0; i < 7; ++i) frame();
    assert(m.spawns == 2 && m.releases == 3 && m.spawned == buffalo);
    assert(std::abs(m.pos.z - 35.90f) < 0.001f && m.pos.y == 28);
    assert(!m.wakes && m.requestsForGround == 2);
    assert(!m.tracker && m.owned && m.clean);
    assert(m.visible && m.installed == 2 && strstr(m.message, "Véhicule livré") && !strstr(m.message, "3/3"));
    m.official = true;
    call();
    assert(strstr(m.screen, "Enregistré par le jeu") && !strstr(m.screen, "Faire venir"));
    assert(!m.deleteCalls && !m.moves && strstr(m.message, "garage"));
    m.official = false;
    m.temporary = true;
    m.inventory = int(0xA2000001u);
    m.items = 2;
    frame(VK_RETURN); // Changement de statut sur la fiche déjà ouverte.
    assert(strstr(m.screen, "Coffre conservé pour cette session"));
    frame(VK_BACK);
    assert(!strstr(m.screen, "Faire venir") && !m.moves && !m.deleteCalls && m.spawns == 2);
    frame(VK_END);
    m.airborne = false;
    call();
    frame(VK_DOWN);
    frame(VK_RETURN);
    assert(!m.locked && !m.visible && m.frozen && m.collisionOff && !m.deleteCalls);
    frame(VK_END);
    assert(strstr(m.screen, "Buffalo (2007)\n") && !strstr(m.screen, "Coffre  #") && !strstr(m.screen, "Sorti"));
    frame(VK_RETURN);
    assert(strstr(m.screen, "Appeler le véhicule") && !strstr(m.screen, "Libérer"));
    frame(VK_RETURN);
    assert(!m.locked && m.visible && !m.frozen && !m.collisionOff && !m.deleteCalls);
    assert(m.moves == 1 && m.spawns == 2);
    m.items = 0;
    call();
    assert(strstr(m.screen, "Véhicule temporaire") && !strstr(m.screen, "garage"));
    frame(VK_DOWN);
    frame(VK_RETURN);
    assert(!m.locked && !m.visible && m.frozen && m.collisionOff && !m.deleteCalls);
    frame(VK_END);
    assert(strstr(m.screen, "Buffalo (2007)\n") && !strstr(m.screen, "Rangé  #") && !strstr(m.screen, "Sorti"));
    frame(VK_RETURN);
    assert(strstr(m.screen, "Appeler le véhicule") && strstr(m.screen, "Libérer"));
    frame(VK_RETURN);
    assert(!m.locked && m.visible && !m.frozen && !m.collisionOff && !m.deleteCalls);
    assert(m.moves == 2 && m.spawns == 2);
    m.temporary = false;
    assert(fs::exists(data / "coffre-1.txt"));
    puts("OK  Téléphone, protection, déplacement, rangement avec coffre et retour du même véhicule.");
    call();
    assert(m.spawns == 2 && strstr(m.screen, "Retirer le véhicule #1"));
    frame(VK_RETURN); // Annuler
    assert(m.deleteCalls == 0);
    m.driver = true;
    confirmRecall();
    assert(strstr(m.message, "occupants"));
    m.driver = false;
    m.rider = true;
    confirmRecall();
    m.rider = false;
    m.speed = 7;
    confirmRecall();
    m.speed = 0;
    m.inside = true;
    confirmRecall();
    m.inside = false;
    m.attached = true;
    confirmRecall();
    m.attached = false;
    m.playerInCopy = true;
    m.inCar = true;
    confirmRecall();
    assert(!m.deleteCalls);
    // Réenregistrer la même voiture ne doit pas faire perdre le lien.
    frame(VK_DOWN);
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    m.playerInCopy = false;
    m.inCar = false;
    frame(VK_END);
    assert(strstr(m.screen, "Sorti\n"));
    frame(VK_RETURN);
    m.unreadable = true;
    confirmRecall();
    assert(!m.deleteCalls && strstr(m.message, "Rangement annulé"));
    m.unreadable = false;
    m.emptyParts = true;
    confirmRecall();
    assert(!m.deleteCalls && strstr(m.message, "Rangement annulé"));
    m.emptyParts = false;
    m.refuseDelete = true;
    confirmRecall();
    assert(m.deleteCalls == 1 && !m.deleted);
    Sleep(1360);
    frame();
    assert(strstr(m.message, "non confirmé"));
    m.refuseDelete = false;
    m.modPart = 0x105;
    frame(VK_END);
    frame(VK_RETURN);
    confirmRecall();
    frame();
    assert(m.deleteCalls == 2 && m.deleted && strstr(m.message, "rangé"));
    check.open(data);
    assert(check[0] == upgraded);
    m.modPart = 0x104;
    m.noGround = true;
    m.tracker = 0xBCD8A25F;
    call();
    frames();
    assert(m.spawns == 3 && std::abs(m.pos.z - 31.10f) < 0.001f && !m.tracker);
    assert(strstr(m.message, "Véhicule livré") && !strstr(m.message, "Copie #2"));
    assert(m.modPart == 0x105);
    m.inCar = m.playerInCopy = true;
    m.speed = 8;
    m.modPart = 0x104;
    for (int i = 0; i < 5; ++i) { Sleep(650); frame(); }
    m.speed = 0;
    m.inCar = m.playerInCopy = false;
    check.open(data);
    assert(check[0] == saved && strstr(m.message, "Modifications enregistrées"));
    frame(VK_END);
    frame(VK_RETURN);
    assert(strstr(m.screen, "Ranger le véhicule #2"));
    // Si la référence ne correspond plus, revenir à la liste avant la confirmation.
    m.spawned = 17;
    frame(VK_RETURN);
    assert(m.deleteCalls == 2 && strstr(m.message, "plus disponible") && strstr(m.screen, "Page 1 / 20"));
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    frame(VK_RETURN); // Annuler par défaut
    frame(VK_UP);
    frame(VK_UP);
    frame(VK_RETURN);
    assert(strstr(m.screen, "Effacer"));
    frame(VK_GAMEPAD_B);
    check.open(data);
    assert(check[0] == saved);
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    check.open(data);
    assert(check.canWrite() && !check.used());
    assert(fs::exists(data / L"vehicules.gl.bak"));
    stop();
    puts("OK  Placement en pente, secours, pièces, identification, rappel protégé et suppression.");

    start(asi);
    m.originalTracker = 0x3A402C7E;
    m.inCar = true;
    frame(VK_END);
    frame(VK_RETURN);
    m.model = 0xC5DFEB180225A12Aull;
    frame(VK_END);
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    check.open(data);
    assert(check[0].model == m.model && check.used() == 1 && check[0].parts.back() == 0x3A402C7E);
    m.inCar = false;
    frame(VK_END);
    assert(strstr(m.screen, "Sorti\n"));
    frame(VK_RETURN);
    confirmRecall();
    frame();
    assert(m.originalGone && m.deleteCalls == 1 && !m.trackerRemovals && m.originalTracker == 0x3A402C7E);
    m.refusedPart = true;
    m.occupied = 1;
    m.highProbeOnly = true;
    call();
    frames();
    assert(strstr(m.message, "pièces manquent") && !strstr(m.message, "2/3") && m.pos.y == 32 && m.probes == 4);
    assert(m.trackerRemovals == 1 && !m.tracker);
    m.tracker = 0x6CFDDD3E;
    Sleep(1550);
    frame();
    assert(m.wakes == 1 && m.gravity == 1 && m.dynamic == 1 && m.releasesOfPosition == 1);
    m.onWheels = true;
    assert(m.trackerRemovals == 2 && !m.tracker);
    m.tracker = 0x8BC8BE8D;
    Sleep(3550);
    frame();
    assert(m.trackerRemovals == 3 && !m.tracker && !m.nudges);
    Sleep(420);
    frame();
    poll(focus, m.tile);
    poll(select, launch);
    frame();
    assert(strstr(m.screen, "Sorti\n"));
    Sleep(270);
    frame(VK_GAMEPAD_A);
    confirmRecall();
    frame();
    assert(m.deleted && m.deleteCalls == 2);
    check.open(data);
    assert(check[0].parts.back() == 0x3A402C7E);
    m.ground = 55.f;
    m.highProbeOnly = false;
    call();
    frames();
    assert(m.spawns == 1 && strstr(m.message, "place"));
    m.ground = 30;
    m.tracker = 0x2147F71C;
    m.refuseRemoval = true;
    call();
    frames();
    Sleep(1550);
    frame();
    Sleep(3550);
    frame();
    Sleep(450);
    frame();
    assert(strstr(m.message, "toujours détecté") && m.spawns == 2);
    puts("OK  Traceurs de la fiche, de série et tardifs, rappel par téléphone, refus entre étages.");
    stop();

    // Séquence observée en 0.5.1 : livrer, libérer la fiche, puis enregistrer
    // de nouveau la voiture au volant. La commande suivante doit la ranger.
    start(asi);
    m.model = check[0].model;
    call();
    frames();
    const auto origin = m.pos;
    assert(m.spawns == 1 && !m.deleteCalls);
    frame(VK_END);
    frame(VK_RETURN);
    assert(!strstr(m.screen, "Faire venir"));
    frame(VK_UP);
    frame(VK_RETURN);
    frame(VK_DOWN);
    frame(VK_RETURN);
    assert(!m.deleted && !m.deleteCalls && !strstr(m.screen, "Sorti"));
    m.playerInCopy = m.inCar = true;
    frame(VK_RETURN);
    assert(!m.locked && strstr(m.message, "enregistré"));
    m.pos.y += 80.f;
    m.playerInCopy = m.inCar = false;
    frame(VK_END);
    assert(strstr(m.screen, "Sorti\n"));
    frame(VK_RETURN);
    confirmRecall();
    frame();
    assert(m.spawns == 1 && m.deleted && m.deleteCalls == 1);
    m.pos = origin;
    m.deleted = false;
    frames();
    assert(m.deleted && m.deleteCalls == 2 && m.spawns == 1);
    frame(VK_END);
    assert(!strstr(m.screen, "Sorti"));
    frame(VK_RETURN);
    assert(strstr(m.screen, "Appeler le véhicule"));
    check.open(data);
    assert(check.used() == 1 && check[0].model == m.model);
    stop();
    puts("OK  Fiche libérée, même voiture réenregistrée et rangée, retour au départ sans double livraison.");

    start(asi);
    m.model = check[0].model;
    m.loaded = false;
    call();
    frame();
    assert(!m.spawns && !m.releases);
    stop();
    assert(m.releases == 1);
    features(dir / "features");
    bagListTest(dir / "bag-list");
    parkedListTest(dir / "parked-list");
    suspectPreviewTest(dir / "suspect-preview");
    favoritesMenuTest(dir / "favorites");
    picturesTest(dir / "pictures");
    assert(ConvertFiberToThread());
    puts("OK  Remplacement confirmé, pièces manquantes, déchargement pendant un appel.");
}
} // namespace

int main() try {
    SetConsoleOutputCP(CP_UTF8);
    auto dir = fs::absolute(L".build/sim") / ("trial-" + std::to_string(GetCurrentProcessId())
                                               + "-" + std::to_string(GetTickCount64()));
    assert(fs::create_directory(dir));
    catalogTest();
    storageTest(dir / L"test-disque");
    organizationTest(dir / L"test-organisation");
    trunktest::run(dir / L"test-coffre");
    restoretest::run(dir / L"test-restauration");
    restoretest::storedVehicleTest(dir / L"test-alerte-coffre");
    continuity::parkingTest(dir / L"test-parking");
    continuity::stowTest(dir / L"test-maintien");
    continuity::temporaryTest(dir / L"test-temporaire");
    continuity::menuWarningTest(dir / L"test-avertissement");
    continuity::shopTest(dir / L"test-vente");
    landingTest();
    recallTest(dir / L"test-rappel");
    workshopTest(dir / L"test-atelier");
    banktest::runTests(dir / L"test-buckme");
    phoneTest();
    integration(dir);
    fs::remove(dir / L"GarageLibre/coffre-1.txt");
    for (auto sub : {L"GarageLibre", L"test-disque", L"test-rappel", L"test-atelier"}) {
        fs::remove(dir / sub / L"vehicules.gl");
        fs::remove(dir / sub / L"vehicules.gl.bak");
        removeTestDirectory(dir / sub);
    }
    assert(!fs::exists(dir / L"Kerosene"));
    fs::remove(dir / L"GarageLibre.asi");
    removeTestDirectory(dir);
    puts("Tous les tests hors jeu ont réussi.");
} catch (const std::exception& error) {
    std::fprintf(stderr, "Erreur pendant les tests : %s\n", error.what());
    return 1;
}
