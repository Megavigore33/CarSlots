#pragma once
#include "fees.hpp"
#include "strings.hpp"
#include "buckme.hpp"
#include "phone.hpp"
#include <natives.h>

namespace gl {
struct Wallet {
    using Get = int64_t (*)(int);
    using Add = BOOL (*)(int, int64_t);
    Get get = nullptr;
    Add add = nullptr;
    // VH_MONEY_WALLET est le portefeuille du personnage actif.
    static constexpr int cash = 0, checking = 2;
    buckme::Api api{};
    static Wallet detect() {
        Wallet wallet;
        auto module = GetModuleHandleW(L"ViceHook.dll");
        if (!module) return wallet;
        wallet.get = std::bit_cast<Get>(GetProcAddress(module, "moneyGet"));
        wallet.add = std::bit_cast<Add>(GetProcAddress(module, "moneyAdd"));
        if (wallet.get && wallet.add && getHookVersion() >= 0x001300) wallet.api.init();
        return wallet;
    }
    int64_t balance(bool bank) const {
        return get && add && (!bank || api.invalid) ? get(bank ? checking : cash) : -1;
    }
};

inline std::string dollars(int64_t amount) {
    if (amount < 0) return "—";
    auto digits = std::to_string(amount);
    for (int i = int(digits.size()) - 3; i > 0; i -= 3) digits.insert(size_t(i), " ");
    return "$" + digits;
}

struct Registration final : Payment {
    Wallet wallet;
    Ped buyer{};
    Vehicle vehicle{};
    uint64_t model = 0;
    int slot = -1, price = 0;
    int64_t shown = -1;
    T error = T::WriteError;
    bool canBank() const { return wallet.api.invalid && !unresolved; }
    const char* method() const { return bank ? "BuckMe" : t(T::Cash); }
    T insufficient() const { return bank ? T::BankLow : T::LowFunds; }
    void refresh() { shown = wallet.balance(bank); }
    void toggle() {
        if (!canBank()) return;
        bank = !bank;
        refresh();
    }
    void offer(int index, Vehicle car, uint64_t key) {
        buyer = PLAYER::PLAYER_PED_ID();
        vehicle = car;
        model = key;
        slot = index;
        price = baseFee(key);
        bank = false;
        refresh();
    }
    bool matches(int index, Vehicle source, uint64_t key) const {
        return index == slot && source == vehicle && key == model && buyer.valid()
            && buyer == PLAYER::PLAYER_PED_ID();
    }
    bool ready() {
        error = T::Changed;
        if (!buyer.valid() || buyer != PLAYER::PLAYER_PED_ID()
            || PED::GET_VEHICLE_PED_IS_USING(buyer, FALSE) != vehicle
            || VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle, -1) != buyer) return false;
        if (!model || price != baseFee(model) || price < 1 || price > 999999) return false;
        error = T::NoWallet;
        if (bank && !canBank()) return false;
        refresh();
        if (shown < 0) return false;
        error = insufficient();
        if (shown < price) return false;
        error = T::WriteError;
        return true;
    }
    bool verify(int64_t expected) {
        // La validation enfile la transaction. Attendre sa comptabilisation
        // sur la fibre du mod, sans bloquer le jeu ni soumettre un autre débit.
        const auto limit = GetTickCount64() + 6000;
        for (;;) {
            const auto observed = wallet.balance(true);
            if (observed == expected) {
                logLine(("[GarageLibre] BuckMe confirmé solde=" + std::to_string(expected)).c_str());
                return true;
            }
            if (GetTickCount64() >= limit) {
                logLine(("[GarageLibre] BuckMe non confirmé attendu=" + std::to_string(expected)
                    + " lu=" + std::to_string(observed)).c_str());
                return false;
            }
            phone::blockMenuInput();
            blockGameKey(VK_RETURN);
            drawText("Car Slots   /   BuckMe ...", 0.05f, 0.14f, 0.025f, 0xFFFFFFFF, 0);
            WAIT(0);
        }
    }
    bool uncertain() {
        unresolved = true;
        error = T::BankCheck;
        logLine("[GarageLibre] BuckMe suspendu. Vérifier le solde et vehicules.gl.buckme.pending");
        return false;
    }
    bool debit() override {
        if (!ready()) return false;
        // ViceHook renvoie FALSE si la transaction du jeu est refusée.
        error = T::Refused;
        if (bank) {
            uint32_t receipt = 0;
            const auto result = wallet.api.debit(price, receipt);
            logLine(("[GarageLibre] BuckMe emplacement=" + std::to_string(slot + 1)
                + " solde=" + std::to_string(shown) + " prix=" + std::to_string(price)
                + " transaction=" + std::to_string(receipt)).c_str());
            if (result == buckme::Result::rejected) return false;
            if (result == buckme::Result::uncertain || !verify(shown - price)) return uncertain();
        } else if (!wallet.add(Wallet::cash, -int64_t(price))) return false;
        error = T::WriteError;
        return true;
    }
    void undo() override {
        // Uniquement si la publication du fichier échoue après paiement.
        if (bank) {
            if (wallet.balance(true) != shown - price || !wallet.add(Wallet::checking, price)
                || !verify(shown)) uncertain();
        } else if (buyer != PLAYER::PLAYER_PED_ID() || !wallet.add(Wallet::cash, price)) {
            error = T::ReversalError;
            logLine(("[GarageLibre] ERREUR remboursement $" + std::to_string(price)).c_str());
        }
    }
};
} // namespace gl
