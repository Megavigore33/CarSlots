#pragma once
#include "storage.hpp"
#include <main.h>
#include <cstring>
#include <initializer_list>

// GTA VI 1.0.2.1, mode histoire. Adaptation de VISE::_BANK_DEBIT (PR 403),
// core/src/cash.cpp et core/include/vise/cash.hpp, MIT, voir LICENSE-VISE.txt.
// Utiliser la transaction du jeu, jamais une écriture du solde ou du HUD.
namespace gl::buckme {
constexpr uint32_t checking = 0x545AA73A, currency = 0x7C407083, reason = 0x3B8F078A;
struct Slot {
    uint8_t header[16], instance[16];
    int64_t amount;
    uint8_t tail[16];
};
struct alignas(16) Slots {
    uint32_t capacity = 4, count = 0;
    Slot* data = nullptr;
    Slot own[4]{};
};
struct Removal {
    uint64_t reserved[2]{};
    uint32_t why = reason, flags = 0;
    uint8_t instance[16]{};
    int64_t amount = 0;
    uint32_t item = currency, pad = 0;
};
static_assert(sizeof(Slot) == 0x38 && offsetof(Slot, amount) == 0x20 && offsetof(Slots, own) == 0x10);
static_assert(sizeof(Removal) == 0x38 && offsetof(Removal, instance) == 0x18
    && offsetof(Removal, amount) == 0x28 && offsetof(Removal, item) == 0x30);

enum class Result { rejected, accepted, uncertain };
struct Api {
    void* (*inventory)() = nullptr;
    const void* (*definition)(uint32_t) = nullptr;
    uint32_t (*ready)(uint32_t, uint64_t) = nullptr;
    uint64_t (*begin)(uint64_t, uint32_t, uint8_t, uint32_t) = nullptr;
    uint8_t (*find)(uint64_t, uint32_t, int64_t, Slots*, const void*, void*) = nullptr;
    uint8_t (*remove)(uint64_t, Removal*, uint8_t) = nullptr;
    void (*commit)(uint64_t, uint32_t*, uint64_t*) = nullptr;
    void (*release)(void*) = nullptr;
    const uint32_t* invalid = nullptr;

    static bool match(const uint8_t* base, size_t offset, std::initializer_list<uint8_t> bytes) {
        uint8_t got[12]{};
        if (bytes.size() <= sizeof got && memRead(base + offset, got, bytes.size())
            && std::memcmp(bytes.begin(), got, bytes.size()) == 0) return true;
        logLine(("[GarageLibre] BuckMe incompatible à l'adresse relative " + hex(offset)).c_str());
        return false;
    }
    bool init() {
        *this = {};
        if (getGameVersion() != build) return false;
        size_t size = 0;
        auto* base = static_cast<uint8_t*>(getGameImage(&size));
        if (!base || size < 0x0AB3CD84) return false;
        if (!match(base, 0x2ede700, {0x48,0x8b,0x05,0x31,0x87,0xc7,0x07,0x48})) return false; // inventory
        if (!match(base, 0x3338d40, {0x56,0x48,0x8b,0x05,0x58,0xe8,0x87,0x07})) return false; // definition
        if (!match(base, 0x129270, {0x48,0x89,0xd0,0x48,0x85,0xd2,0x74,0x0a})) return false; // ready
        if (!match(base, 0x2ec2410, {0x48,0x83,0xec,0x28,0x89,0xd0,0x48,0x8d,0x54,0x24,0x27,0x44})) return false; // begin
        if (!match(base, 0x2ec22c0, {0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec})) return false; // find
        if (!match(base, 0x5b66d00, {0xe9,0x8b,0xbc,0x21,0xfc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc})) return false; // remove
        if (!match(base, 0xdaaba0, {0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x89,0xd6,0x49,0x8b})) return false; // commit
        if (!match(base, 0x4d9c130, {0xe9,0x1b,0x00,0x00,0x00,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc})) return false; // release
        uint32_t probe;
        if (!memRead(base + 0x0AB3CD80, &probe, sizeof probe)) return false;
        inventory = reinterpret_cast<decltype(inventory)>(base + 0x2ede700);
        definition = reinterpret_cast<decltype(definition)>(base + 0x3338d40);
        ready = reinterpret_cast<decltype(ready)>(base + 0x129270);
        begin = reinterpret_cast<decltype(begin)>(base + 0x2ec2410);
        find = reinterpret_cast<decltype(find)>(base + 0x2ec22c0);
        remove = reinterpret_cast<decltype(remove)>(base + 0x5b66d00);
        commit = reinterpret_cast<decltype(commit)>(base + 0xdaaba0);
        release = reinterpret_cast<decltype(release)>(base + 0x4d9c130);
        invalid = reinterpret_cast<const uint32_t*>(base + 0x0AB3CD80);
        return true;
    }

    // Si l'une des lignes est refusée, abandonner toute la transaction.
    static void cancel(uint64_t tx) {
        const auto table = *reinterpret_cast<const uintptr_t* const*>(tx);
        if (!table) return;
        if (table[9]) reinterpret_cast<void (*)(uint64_t)>(table[9])(tx);
        if (table[3]) reinterpret_cast<void (*)(uint64_t, uint32_t)>(table[3])(tx, 1);
    }
    Result submit(uint64_t query, int price, const Slots& slots, uint32_t& receipt) const {
        if (!slots.data || !slots.count || slots.count > 64 || slots.count > slots.capacity
            || (slots.data == slots.own && slots.count > 4)) return Result::rejected;
        int64_t remaining = price;
        for (uint32_t i = 0; i < slots.count; ++i) {
            const auto part = slots.data[i].amount;
            if (part < 0 || part > remaining) return Result::rejected;
            remaining -= part;
        }
        if (remaining) return Result::rejected;

        const auto none = *invalid;
        auto tx = begin(query, reason, 0, 0);
        if (tx < 0x10000) return Result::rejected;
        for (uint32_t i = 0; i < slots.count; ++i) {
            const auto& slot = slots.data[i];
            if (!slot.amount) continue;
            Removal row{};
            std::memcpy(row.instance, slot.instance, sizeof row.instance);
            row.amount = slot.amount;
            if (!remove(tx, &row, 0)) {
                cancel(tx);
                return Result::rejected;
            }
        }
        receipt = none;
        commit(query, &receipt, &tx);
        return receipt == none ? Result::rejected : Result::accepted;
    }

    Result debit(int price, uint32_t& receipt) const {
        if (!invalid || price <= 0 || price > 999999) return Result::rejected;
        __try {
            auto* inv = static_cast<uint8_t*>(inventory());
            if (!inv) return Result::rejected;
            uint32_t id;
            uint64_t storage, query;
            std::memcpy(&id, inv + 0x0C, sizeof id);
            std::memcpy(&storage, inv + 0x10, sizeof storage);
            std::memcpy(&query, inv + 0x198, sizeof query);
            if (query < 0x10000 || !ready(id, storage)) return Result::rejected;
            auto* account = definition(checking);
            if (!account) return Result::rejected;
            Slots slots{};
            slots.data = slots.own;
            Result result = Result::rejected;
            if (find(query, currency, price, &slots, account, nullptr))
                result = submit(query, price, slots, receipt);
            if (slots.data && slots.data != slots.own) release(slots.data);
            return result;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return Result::uncertain;
        }
    }
};
} // namespace gl::buckme
