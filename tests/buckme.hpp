#pragma once
#include "../src/menu.hpp"
#include "mock.hpp"
#include <cassert>

// Les mêmes appels que l'ASI, avec un inventaire local et deux piles de billets.
namespace banktest {
using namespace gl;
using namespace gl::buckme;
constexpr uint64_t query = 0x12345678;
constexpr uint32_t noTx = 0xffffffff;
struct State {
    uint8_t inventory[0x1a0]{};
    uintptr_t methods[10]{};
    uintptr_t* vtable = methods;
    int64_t account = 28300, request = 0, total = 0, due = 0;
    int opens = 0, commits = 0, waits = 0, aborted = 0, destroyed = 0, refunds = 0;
    int mismatch = 0;
    bool refuseLine = false, refuseCommit = false, delayed = false, unavailable = false;
    uint64_t transaction() { return reinterpret_cast<uint64_t>(&vtable); }
};
inline State sim;
inline Wallet wallet() {
    sim.vtable = sim.methods;
    sim.methods[9] = reinterpret_cast<uintptr_t>(+[](uint64_t tx) {
        assert(tx == sim.transaction()); ++sim.aborted;
    });
    sim.methods[3] = reinterpret_cast<uintptr_t>(+[](uint64_t tx, uint32_t flag) {
        assert(tx == sim.transaction() && flag == 1); ++sim.destroyed;
    });
    std::memcpy(sim.inventory + 0x198, &query, sizeof query);
    mockState()->onWait = [] {
        assert(sim.due != 0);
        ++sim.waits;
        if (sim.delayed) { Sleep(6010); return; }
        if (sim.waits % 2 == 0) {
            sim.account += sim.due;
            sim.due = 0;
        }
    };
    Wallet w{};
    w.get = [](int which) -> int64_t {
        if (which == Wallet::cash) return mockState()->money;
        assert(which == 2);
        return sim.unavailable ? -1 : sim.account;
    };
    w.add = [](int which, int64_t amount) -> BOOL {
        assert(which == 2 && amount > 0 && !sim.due);
        sim.due = amount;
        ++sim.refunds;
        return TRUE;
    };
    w.api.invalid = &noTx;
    w.api.inventory = []() -> void* { return sim.inventory; };
    w.api.definition = [](uint32_t key) -> const void* { assert(key == 0x545AA73A); return &sim; };
    w.api.ready = [](uint32_t, uint64_t) { return 1u; };
    w.api.find = [](uint64_t q, uint32_t item, int64_t amount, Slots* list, const void* def, void*) -> uint8_t {
        assert(q == query && def == &sim && item == 0x7C407083 && list->data == list->own && list->capacity == 4);
        assert(amount <= sim.account);
        sim.request = amount;
        list->count = 2;
        list->data[0].amount = amount / 2;
        list->data[1].amount = amount - amount / 2 + sim.mismatch;
        list->data[0].instance[0] = 1;
        list->data[1].instance[0] = 2;
        return 1;
    };
    w.api.begin = [](uint64_t q, uint32_t why, uint8_t, uint32_t) {
        assert(q == query && why == 0x3B8F078A && !sim.due);
        ++sim.opens;
        sim.total = 0;
        return sim.transaction();
    };
    w.api.remove = [](uint64_t tx, Removal* part, uint8_t) -> uint8_t {
        assert(tx == sim.transaction() && part->item == currency && part->why == reason);
        assert(part->instance[0] == (sim.total ? 2 : 1));
        if (sim.refuseLine && sim.total) return 0;
        sim.total += part->amount;
        return 1;
    };
    w.api.commit = [](uint64_t q, uint32_t* id, uint64_t* tx) {
        assert(q == query && *tx == sim.transaction() && *id == noTx && sim.total == sim.request);
        if (sim.refuseCommit) return;
        *id = ++sim.commits;
        sim.due = -sim.total;
    };
    return w;
}
inline void runTests(const fs::path& root) {
    auto& m = *mockState();
    m = Mock{};
    m.inCar = true;
    m.money = 175;
    m.model = modelKey("carbonizzare");
    const auto folder = root / "GarageLibre";
    const auto pending = folder / "vehicules.gl.buckme.pending";
    fs::create_directories(folder);
    std::ofstream(folder / "options.ini") << "immersive=1\n";
    Menu menu;
    const auto w = wallet();
    menu.init(root, nullptr, w);
    auto press = [&](Key key) {
        m.screen[0] = 0;
        pressed = key;
        menu.tick();
    };
    auto pay = [&] { press(Key::down); press(Key::ok); };
    auto offer = [&] {
        press(Key::ok);
        assert(strstr(m.screen, "Espèces") && strstr(m.screen, "$175"));
        press(Key::right);
        assert(strstr(m.screen, "BuckMe"));
    };
    press(Key::toggle);
    m.money = -1;
    press(Key::ok);
    press(Key::left);
    assert(strstr(m.screen, "BuckMe") && strstr(m.screen, "$28 300"));
    press(Key::ok);
    m.money = 175;
    offer();
    assert(strstr(m.screen, "Payer $28 300"));
    press(Key::ok); // Annuler.
    assert(!sim.opens);
    offer();
    sim.account = 28299;
    pay();
    assert(!sim.opens && strstr(m.message, "BuckMe insuffisant"));
    sim.account = 28300;
    offer();
    sim.unavailable = true;
    pay();
    sim.unavailable = false;
    assert(!sim.opens && strstr(m.message, "indisponible"));
    for (int diff : {-1, 1}) {
        sim.mismatch = diff;
        offer(); pay();
        assert(!sim.opens && !fs::exists(pending));
    }
    sim.mismatch = 0;
    sim.refuseLine = true;
    offer(); pay();
    assert(sim.aborted == 1 && sim.destroyed == 1 && !sim.commits);
    sim.refuseLine = false;
    sim.refuseCommit = true;
    offer(); pay();
    assert(!sim.commits && !fs::exists(folder / "vehicules.gl"));
    sim.refuseCommit = false;
    offer(); pay();
    Store disk;
    disk.open(folder);
    assert(sim.commits == 1 && sim.waits == 2 && !sim.account && m.money == 175);
    assert(disk[0].model == m.model && !fs::exists(pending));
    press(Key::toggle);
    assert(strstr(m.screen, "Sorti\n"));
    menu.shutdown();

    // Le même flux valide le forfait et rend les fonds sur le même compte
    // si la publication a échoué après le débit.
    sim.account = 80000;
    Registration bill;
    bill.wallet = w;
    m.model = 42;
    bill.offer(1, {90,91}, m.model);
    bill.toggle();
    assert(bill.price == 6000 && bill.debit() && sim.account == 74000);
    bill.undo();
    assert(sim.account == 80000 && sim.refunds == 1 && !bill.unresolved);
    HANDLE hold = CreateFileW((folder / "vehicules.gl").c_str(), GENERIC_READ, FILE_SHARE_READ,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(hold != INVALID_HANDLE_VALUE);
    assert(!disk.update(1, disk[0], &bill) && sim.commits == 2);
    CloseHandle(hold);
    sim.delayed = true;
    assert(!disk.update(1, disk[0], &bill) && bill.unresolved && fs::exists(pending));
    assert(sim.commits == 3 && !disk[1].model && sim.refunds == 1);
    Registration second;
    second.wallet = w;
    second.offer(1, {90,91}, m.model);
    second.toggle();
    assert(!disk.update(1, disk[0], &second) && sim.commits == 3);
    Menu restart;
    restart.init(root, nullptr, w);
    assert(strstr(m.message, "BuckMe suspendu"));
    restart.shutdown();
    fs::remove(pending);
    for (auto file : {"options.ini", "vehicules.gl", "vehicules.gl.bak"}) fs::remove(folder / file);
    removeTestDirectory(folder);
    removeTestDirectory(root);
    m = Mock{};
    puts("OK  BuckMe, choix du compte, 28 300 $, fonds exacts, plusieurs piles, refus partiel,");
    puts("    débit différé, forfait 6 000 $, remboursement, verrou et protection contre le double débit.");
}
} // namespace banktest
