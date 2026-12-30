#pragma once
#include "game.hpp"
#include "preview.hpp"
#include "phone.hpp"
#include "payment.hpp"
#include "settings.hpp"
#include "shops.hpp"
#include <utility>

namespace gl {
enum class Key { none, toggle, options, back, ok, up, down, left, right };
inline Key pressed = Key::none;
inline bool pad = false;
inline void onKey(DWORD vk, WORD, BYTE, BOOL, BOOL alt, BOOL held, BOOL released) {
    if (alt || held || released) return;
    switch (vk) {
    case 'O': case VK_GAMEPAD_X: pressed = Key::options; break;
    case VK_END: pressed = Key::toggle; break;
    case VK_BACK: case VK_GAMEPAD_B: pressed = Key::back; break;
    case VK_RETURN: case VK_GAMEPAD_A: pressed = Key::ok; break;
    case VK_UP: case VK_GAMEPAD_DPAD_UP: pressed = Key::up; break;
    case VK_DOWN: case VK_GAMEPAD_DPAD_DOWN: pressed = Key::down; break;
    case VK_LEFT: case VK_GAMEPAD_DPAD_LEFT: pressed = Key::left; break;
    case VK_RIGHT: case VK_GAMEPAD_DPAD_RIGHT: pressed = Key::right; break;
    default: return;
    }
    pad = vk >= VK_GAMEPAD_A && vk <= VK_GAMEPAD_RIGHT_THUMBSTICK_LEFT;
}

class Menu {
    enum class Page { hidden, list, actions, confirm, options, price };
    Page page = Page::hidden;
    int slot = 0, choice = 0, confirm = 0;
    uint32_t selectedId = 0;
    uint32_t selectedStored = 0;
    bool selectedOfficial = false, selectedTemporary = false, selectedParked = false;
    int actionCount() const {
        return selectedStored && delivery.copies.storedId(slot) && !delivery.copies.emptyHold(slot) ? 1 : 3;
    }
    uint64_t refreshAt = 0;
    phone::Home home;
    uint64_t ignoreUntil = 0;
    Settings settings;
    Registration registration;
    phone::Icon icon;
    Store store;
    Names names;
    Preview preview;
    Delivery delivery;
    shops::Monitor shops;
    static constexpr int rows = 10;
    static_assert(capacity % rows == 0);
    std::array<unsigned, rows> bagCounts{};
    int bagStart = -1;
    uint64_t bagRevision = 0;

    // Lecture seule des fiches visibles, sans entité ni inventaire en jeu.
    // Réutiliser le même contrôle de modèle, emplacement et intégrité que la restauration.
    void refreshBagCounts() {
        const int start = slot / rows * rows;
        if (bagStart == start && bagRevision == trunk::Archive::revision) return;
        for (int i = 0; i < rows; ++i) {
            const auto model = store[start + i].model;
            trunk::Archive file;
            bagCounts[i] = model && file.open(delivery.copies.reports, start + i, model)
                ? static_cast<unsigned>(file.saved.size()) : 0;
        }
        bagStart = start;
        bagRevision = trunk::Archive::revision;
    }

    void refreshProtection(bool opening = false) {
        const bool wasProtected = selectedOfficial;
        selectedOfficial = delivery.copies.registered(slot, opening, &selectedTemporary);
        if (selectedId && !selectedOfficial && (opening || wasProtected))
            delivery.copies.inspect(slot, selectedId);
        refreshAt = GetTickCount64() + 350;
    }
    void close() {
        page = Page::hidden;
        preview.close();
        ignoreUntil = GetTickCount64() + 300;
    }
    void save(bool confirmed = false) {
        if (!store.canWrite()) return tell(t(T::ReadError));
        Car car;
        Vehicle source{};
        if (!game::capture(car, source)) return;
        if (delivery.copies.changingCargo(source)) return tell(t(T::CargoWait));
        const bool pay = settings.immersive && !store[slot].model;
        if (confirmed && (!pay || !registration.matches(slot, source, car.model))) {
            page = Page::list;
            return tell(t(T::Changed));
        }
        if (pay && !confirmed) {
            registration.offer(slot, source, car.model);
            if (registration.shown < 0 && !registration.canBank()) return tell(t(T::NoWallet));
            choice = 0;
            page = Page::price;
            return;
        }
        if (car.parts.empty() && !store[slot].parts.empty()) return tell(t(T::NoReplace));
        if (pay && !registration.ready()) {
            page = Page::list;
            return tell(t(registration.error));
        }
        registration.error = T::WriteError;
        const auto oldModel = store[slot].model;
        const bool saved = store.update(slot, car, pay ? &registration : nullptr);
        if (pay && registration.bank) pressed = Key::none;
        if (!saved) {
            if (pay) {
                page = Page::list;
                log("paiement non finalisé #" + std::to_string(slot + 1));
            }
            return tell(t(registration.error));
        }
        delivery.copies.record(slot, source, car, oldModel);
        log("capture #" + std::to_string(slot + 1) + " modèle=" + hex(car.model)
            + " pièces=" + std::to_string(car.parts.size())
            + (pay ? " débit=" + std::to_string(registration.price) + " " + registration.method() : ""));
        tell(fmt(T::Saved, names.get(car.model), std::to_string(slot + 1))
            + (pay ? "  −" + dollars(registration.price) + (registration.bank ? " BuckMe" : "") : ""));
        close();
    }
    void clear() {
        const auto oldModel = store[slot].model;
        if (!store.update(slot, Car{})) return tell(t(T::ClearError));
        delivery.copies.retire(slot, oldModel);
        delivery.copies.forget(slot);
        tell(fmt(T::Cleared, std::to_string(slot + 1)));
        page = Page::list;
    }
    void optionsKey(Key key, int step) {
        if (step) { choice = (choice + step + 3) % 3; return; }
        if (key != Key::ok && key != Key::left && key != Key::right) return;
        int lang = settings.selection;
        bool paid = settings.immersive;
        bool sales = settings.removeSold;
        if (!choice) {
            const int direction = key == Key::left ? -1 : 1;
            lang = (lang + 1 + direction + languageCount + 1) % (languageCount + 1) - 1;
        } else if (choice == 1) {
            if (!paid && (!registration.wallet.add || !registration.wallet.get)) return tell(t(T::NoWallet));
            paid = !paid;
        } else sales = !sales;
        if (!settings.change(lang, paid, sales)) tell(t(T::OptionError));
    }
    void paymentKey(Key key, int step) {
        auto& bill = registration;
        if ((key == Key::left || key == Key::right) && bill.canBank()) {
            bill.toggle();
            choice = 0;
            return;
        }
        if (step) choice = 1 - choice;
        if (key != Key::ok) return;
        if (!choice) { page = Page::list; return; }
        choice = 0;
        save(true);
    }
    void handle(Key key) {
        if (key == Key::none) return;
        if (key == Key::toggle) return close();
        if (key == Key::options && page == Page::list) {
            page = Page::options;
            choice = 0;
            return;
        }
        if (key == Key::options && page == Page::options) { page = Page::list; return; }
        if (key == Key::back) {
            if (page == Page::list) close();
            else page = page == Page::confirm ? Page::actions : Page::list;
            return;
        }
        const int step = key == Key::up ? -1 : key == Key::down ? 1 : 0;
        if (page == Page::options) return optionsKey(key, step);
        if (page == Page::price) return paymentKey(key, step);
        if (page == Page::list) {
            int move = key == Key::left ? -rows : key == Key::right ? rows : step;
            slot = (slot + capacity + move) % capacity;
            if (key == Key::ok) {
                if (!store[slot].model) return save();
                delivery.copies.scanParking(GetTickCount64(), store, true);
                selectedId = delivery.copies.refresh(slot);
                selectedStored = delivery.copies.storedId(slot);
                selectedParked = delivery.copies.parking.observed[slot];
                refreshProtection(true);
                page = Page::actions;
                choice = 0;
            }
        } else if (page == Page::actions) {
            choice = (choice + step + actionCount()) % actionCount();
            if (key != Key::ok) return;
            if (choice == 0 && selectedId) {
                if (delivery.copies.refresh(slot) != selectedId) {
                    page = Page::list;
                    return tell(t(T::Gone));
                }
                refreshProtection();
                if (selectedOfficial) return tell(t(T::Official));
            }
            if (choice == 0 && !selectedId) {
                delivery.copies.scanParking(GetTickCount64(), store, true);
                if (delivery.copies.parking.observed[slot]) return tell(t(T::Parked));
                if (selectedParked) { page = Page::list; return; }
                if (delivery.copies.id(slot) || delivery.copies.parking.candidate[slot].valid()) {
                    page = Page::list;
                    return tell(t(T::Already));
                }
                if (delivery.request(slot, store[slot])) close();
                else if (selectedStored && !delivery.copies.storedId(slot)) page = Page::list;
            } else if (choice != 0 && !store.canWrite()) {
                tell(t(T::ReadError));
            } else {
                page = Page::confirm;
                confirm = 0;
            }
        } else if (page == Page::confirm) {
            if (step) confirm = 1 - confirm;
            if (key == Key::ok) {
                page = Page::actions;
                if (confirm && choice == 0) {
                    delivery.copies.recall(slot, selectedId, store);
                    if (delivery.copies.pending() || delivery.copies.storedId(slot)) close();
                    else if (!delivery.copies.id(slot)) page = Page::list;
                }
                if (confirm && choice == 1) save();
                else if (confirm && choice == 2) clear();
            }
        }
    }

    static constexpr uint32_t ink = 0x112427FF, white = 0xF5FAF8FF;
    static constexpr uint32_t muted = 0xACC1C3FF, mint = 0x80F3CBFF, dark = 0x102124FA;
    static constexpr float x = 0.051f, w = 0.323f, left = x + 0.016f, right = x + w - 0.016f;
    static void label(const std::string& value, float at, float y, float size,
                      uint32_t color, int align = 0, float space = w - 0.032f) {
        float width = getTextWidth(value.c_str(), size);
        if (width > space) size *= space / width;
        drawText(value.c_str(), at, y, size, color, align);
    }
    static std::string number(int n) { return n < 10 ? "0" + std::to_string(n) : std::to_string(n); }

    void drawOptions() const {
        drawRect(x, 0.12f, w, 0.351f, dark);
        drawRect(x, 0.12f, w, 0.005f, mint);
        title();
        label(t(T::Options), right, 0.149f, 0.021f, mint, 2, 0.13f);
        const auto lang = settings.selection < 0 ? std::string(t(T::Auto)) + " · " + languageNames[language]
                                                  : std::string(languageNames[language]);
        for (int i = 0; i < 3; ++i) {
            float y = 0.207f + 0.046f * i;
            const bool active = choice == i;
            if (active) drawRect(x + 0.007f, y, w - 0.014f, 0.043f, mint);
            auto text = active ? ink : white;
            label(t(i == 2 ? T::RemoveSold : i ? T::Immersive : T::Language), left, y + 0.008f, 0.020f, text, 0, i ? 0.204f : 0.094f);
            const bool on = i == 2 ? settings.removeSold : settings.immersive;
            label("‹  " + (i ? std::string(t(on ? T::On : T::Off)) : lang) + "  ›",
                  right, y + 0.008f, 0.020f, text, 2, i ? 0.079f : 0.185f);
        }
        if (choice == 2) label(t(T::SaleHint), left, 0.36f, 0.018f, muted);
        else {
            label(t(T::FeesHint), left, 0.360f, 0.018f, muted);
            label(registration.canBank() ? std::string(t(T::Cash)) + "  /  BuckMe" : t(T::CashOnly),
                  left, 0.388f, 0.018f, muted);
        }
        label("← →   " + std::string(t(T::Select)) + "       " + backKey() + "   " + t(T::Back),
              left, 0.430f, 0.018f, mint);
    }
    static std::string backKey() { return pad ? "B" : t(T::Backspace); }
    static std::string okKey() { return pad ? "A" : t(T::Enter); }
    void drawPrice() const {
        const auto& bill = registration;
        const bool low = bill.shown < bill.price;
        drawRect(x, 0.12f, w, 0.385f, dark);
        drawRect(x, 0.12f, w, 0.005f, mint);
        label(t(T::Register), left, 0.141f, 0.029f, white);
        label(number(slot + 1) + "    " + names.get(bill.model), left, 0.189f, 0.021f, muted);
        const bool switchable = bill.canBank();
        label(switchable ? std::string("‹  ") + bill.method() + "  ›" : bill.method(),
              left, 0.232f, 0.020f, switchable ? mint : white, 0, 0.15f);
        label(dollars(bill.shown), right, 0.232f, 0.020f, mint, 2, 0.13f);
        label(t(T::Price), left, 0.266f, 0.020f, white, 0, 0.19f);
        drawRect(left, 0.305f, w - 0.032f, 0.0015f, 0x476166FF);
        label(dollars(bill.price), right, 0.266f, 0.020f, low ? 0xFFD19CFF : mint, 2, 0.09f);
        for (int i = 0; i < 2; ++i) {
            float y = 0.321f + 0.043f * i;
            if (choice == i) drawRect(x + 0.007f, y, w - 0.014f, 0.041f, mint);
            std::string line = !i ? t(T::Cancel) : fmt(T::Pay, dollars(bill.price)) + (bill.bank ? "  ·  BuckMe" : "");
            label(line, left, y + 0.006f, 0.021f, choice == i ? ink : white);
        }
        const auto hint = switchable ? std::string("← →   ") + t(T::Cash) + "  /  BuckMe" : t(T::CashOnly);
        label(bill.shown < 0 ? t(T::NoWallet) : low ? std::string(t(bill.insufficient()))
              + (switchable ? std::string("   ← →  ") + (bill.bank ? t(T::Cash) : "BuckMe") : "") : hint,
              left, 0.417f, 0.018f, low ? 0xFFD19CFF : muted);
        label(okKey() + "   " + t(T::Accept) + "       " + backKey() + "   " + t(T::Back),
              left, 0.461f, 0.018f, mint);
    }

    void title() const {
        if (icon.logo >= 0) drawImage(icon.logo, left, 0.136f, 0.026f, 0, 1);
        label("Car Slots", left + (icon.logo >= 0 ? 0.033f : 0.f), 0.14f, 0.036f, white, 0, 0.12f);
    }
    void draw() const {
        if (page == Page::options) return drawOptions();
        if (page == Page::price) return drawPrice();
        const auto& car = store[slot];
        const bool list = page == Page::list, actions = page == Page::actions;
        const int count = list ? rows : actions ? actionCount() : 2;
        const float base = list ? 0.254f : 0.306f;
        const float foot = base + 0.042f * count + 0.014f;
        drawRect(x, 0.12f, w, foot + 0.095f - 0.12f, dark);
        drawRect(x, 0.12f, w, 0.005f, mint);
        title();
        label(std::to_string(store.used()) + " / " + std::to_string(capacity),
              right, 0.149f, 0.021f, mint, 2);
        drawRect(left, 0.201f, w - 0.032f, 0.0015f, 0x476166FF);
        if (list) {
            label(store.canWrite() ? t(T::Shared) : t(T::ReadOnly),
                  left, 0.214f, 0.017f, muted);
            label(std::string(t(T::Page)) + " " + std::to_string(slot / rows + 1) + " / " + std::to_string(capacity / rows),
                  right, 0.214f, 0.017f, muted, 2);
        } else {
            label(number(slot + 1) + "    " + names.get(car.model), left, 0.212f, 0.024f, white);
            label(actions ? (car.parts.empty() ? t(T::ModelOnly) : fmt(T::Parts, std::to_string(car.parts.size())))
                          : choice == 0 ? fmt(T::RecallQ, "#" + std::to_string(selectedId))
                          : choice == 1 ? t(T::ReplaceQ) : t(T::ClearQ),
                  left, 0.257f, 0.019f, actions ? muted : 0xFFD19CFF);
        }
        const int start = slot / rows * rows;
        for (int i = 0; i < count; ++i) {
            float y = base + 0.042f * i;
            bool active = i == (list ? slot - start : actions ? choice : confirm);
            if (active) drawRect(x + 0.007f, y, w - 0.014f, 0.041f, mint);
            auto text = active ? ink : white;
            if (list) {
                const auto& entry = store[start + i];
                const bool out = delivery.copies.out(start + i);
                label(number(start + i + 1), left, y + 0.008f, 0.018f, active ? ink : muted);
                auto name = entry.model ? names.get(entry.model) : std::string(t(T::Free));
                if (bagCounts[i]) name += " - " + bagsInTrunk(bagCounts[i]);
                constexpr float nameX = left + 0.04f;
                float space = right - nameX;
                if (out) space -= (std::min)(0.075f, getTextWidth(t(T::Out), 0.017f)) + 0.010f;
                label(name, nameX, y + 0.006f, 0.021f, entry.model || active ? text : muted, 0, space);
                if (out) label(t(T::Out), right, y + 0.008f, 0.017f, active ? ink : mint, 2, 0.075f);
            } else {
                const std::string action[] = {
                    selectedParked ? t(T::Out) : selectedOfficial ? t(T::Protected)
                        : selectedId ? fmt(T::Recall, "#" + std::to_string(selectedId)) : t(T::Call),
                    t(T::Replace), t(T::Clear)};
                label(actions ? action[i] : !i ? t(T::Cancel) : choice == 0 ? t(T::YesRecall)
                      : choice == 1 ? t(T::YesReplace) : t(T::YesClear),
                      left, y + 0.006f, 0.021f, text);
            }
        }
        drawRect(left, foot, w - 0.032f, 0.0015f, 0x476166FF);
        if (page == Page::confirm && !choice && !delivery.copies.emptyTrunk(slot)) {
            label(t(delivery.copies.savedCargo(slot) ? T::CargoSaved
                    : delivery.copies.keepForSession(slot) ? T::Session : selectedTemporary ? T::TempHold : T::Trunk),
                  left, foot + 0.013f, 0.019f, 0xFFD19CFF, 0, w - 0.032f);
        } else if (actions && !choice && (selectedOfficial || selectedParked)) {
            label(t(selectedParked ? T::Parked : T::Official), left, foot + 0.013f, 0.019f, 0xFFD19CFF, 0, w - 0.032f);
        } else {
            const char* hint = list ? (car.model ? t(T::Actions) : t(T::Save))
                                    : actions && !choice ? (selectedId ? t(T::EmptyPark) : t(T::OnFoot)) : t(T::Accept);
            label(okKey() + "   " + hint, left, foot + 0.013f, 0.019f, mint, 0, list ? 0.188f : w - 0.032f);
            if (list) label(std::string(pad ? "X   " : "O   ") + t(T::Options), right, foot + 0.013f, 0.019f, mint, 2, 0.095f);
        }
        label(std::string(list ? "← →   " : "↑ ↓   ") + t(list ? T::Page : T::Select) + "       " +
              backKey() + "   " + t(list ? T::Close : T::Back), left, foot + 0.049f, 0.017f, muted);
    }

public:
    void init(const fs::path& mods, HMODULE instance, Wallet wallet = Wallet::detect()) {
        store.open(mods / L"GarageLibre");
        delivery.copies.reports = mods / L"GarageLibre";
        delivery.copies.persist = store.canWrite();
        delivery.copies.parking.init(delivery.copies.reports, store);
        log(delivery.copies.writer.init() ? "restauration des sacs disponible" : "restauration des sacs indisponible");
        log(delivery.copies.trunks.init() ? "coffre équipement disponible" : "coffre équipement indisponible");
        settings.open(mods / L"GarageLibre");
        registration.wallet = wallet;
        if (GetFileAttributesW((mods / L"GarageLibre" / L"vehicules.gl.buckme.pending").c_str()) != INVALID_FILE_ATTRIBUTES) {
            registration.uncertain();
            tell(t(T::BankCheck));
        }
        log(registration.canBank() ? "BuckMe disponible" : "BuckMe indisponible, espèces uniquement");
        const auto modelCount = names.load();
        delivery.copies.catalog = &names;
        preview.init();
        const bool tile = phone::install();
        if (tile) home.caption.init();
        shops.init();
        icon.init(mods, instance);
        log("Car Slots v1.0.5 langue=" + std::string(locales[language]) + " téléphone=" + std::string(tile ? "actif" : "indisponible")
            + " catalogue intégré=" + std::to_string(modelCount)
            + " emplacements=" + std::to_string(store.used()) + "/" + std::to_string(capacity));
        if (!store.canWrite()) tell(store.recovered ? t(T::Recovered)
                                                  : t(T::DataError));
        else if (!tile) tell(t(T::NoPhone));
    }
    void shutdown() {
        delivery.cancel();
        delivery.copies.releaseStored();
        home.caption.shutdown();
        icon.shutdown();
        phone::remove();
    }
    void tick() {
        if (page != Page::list) bagStart = -1;
        const auto key = std::exchange(pressed, Key::none);
        const auto now = GetTickCount64();
        icon.tick(now);
        const bool returning = delivery.copies.pending();
        const auto source = home.tick(now, page == Page::hidden && now >= ignoreUntil && !returning && !delivery.busy(),
            key == Key::ok, key != Key::none && key != Key::ok, icon.screenLogo());
        const bool launch = source != phone::Launch::none;
        const bool freeInput = page == Page::hidden && key == Key::none && !launch;
        if (shops.tick(now, delivery.copies, store, settings.removeSold, freeInput)) {
            close();
            return;
        }
        delivery.copies.tick(now, store);
        if (returning || delivery.copies.pending()) {
            if (delivery.copies.pending()) {
                drawRect(x, 0.12f, w, 0.056f, dark);
                label(std::string("Car Slots    /    ") + t(T::Returning), left, 0.134f, 0.02f, mint);
            }
            return;
        }
        if (delivery.busy()) {
            delivery.tick();
            if (delivery.busy()) {
                drawRect(x, 0.12f, w, 0.056f, dark);
                label(std::string("Car Slots    /    ") + t(T::Delivering), left, 0.134f, 0.02f, mint);
            }
            return;
        }
        delivery.copies.scanParking(now, store, page == Page::hidden && (key == Key::toggle || launch),
                                    page == Page::list);
        delivery.copies.workshop.tick(now, store);
        if (page == Page::hidden) {
            if (key == Key::toggle || launch) {
                if (!game::available(PLAYER::PLAYER_PED_ID())) return;
                settings.apply();
                icon.report();
                log(!launch ? "ouverture par Fin" : source == phone::Launch::button
                    ? "ouverture par téléphone (secours A/Entrée)" : "ouverture par téléphone (événement)");
                page = Page::list;
                refreshAt = 0;
                // Ne pas transmettre au menu la même validation qui ouvre l'application.
                ignoreUntil = launch ? now + 250 : now;
            } else {
                if (home.hint) {
                    drawRect(x, 0.12f, w, 0.056f, dark);
                    label("Car Slots", left, 0.131f, 0.025f, mint);
                    label(t(T::Opening), right, 0.135f, 0.018f, white, 2, 0.18f);
                }
                return;
            }
        } else if (!game::available(PLAYER::PLAYER_PED_ID())) {
            close();
            return;
        } else if (now >= ignoreUntil || key == Key::back || key == Key::toggle) {
            handle(key);
        }
        if (page != Page::hidden) {
            if (page == Page::actions && !selectedId &&
                (delivery.copies.id(slot) || selectedParked != delivery.copies.parking.observed[slot])) page = Page::list;
            if (page == Page::actions && selectedId && now >= refreshAt) {
                if (delivery.copies.refresh(slot) != selectedId) page = Page::list;
                else refreshProtection();
            }
            if (page == Page::list && now >= refreshAt) {
                const int start = slot / rows * rows;
                for (int i = start; i < start + rows; ++i) delivery.copies.refresh(i);
                refreshAt = now + 800;
            }
            if (page == Page::list) refreshBagCounts();
            if (page == Page::price && now >= refreshAt) {
                registration.refresh();
                refreshAt = now + 800;
            }
            phone::blockMenuInput();
            for (int vk : {VK_END, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_BACK, VK_RETURN}) blockGameKey(vk);
            blockGameKey('O');
            draw();
            if (page != Page::options)
                preview.draw(page == Page::price ? registration.model : store[slot].model, names, now);
        }
    }
};
} // namespace gl
