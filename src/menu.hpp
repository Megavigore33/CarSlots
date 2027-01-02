#pragma once
#include "game.hpp"
#include "preview.hpp"
#include "phone.hpp"
#include "handset.hpp"
#include "payment.hpp"
#include "settings.hpp"
#include "shops.hpp"
#include <utility>

namespace gl {
enum class Key { none, toggle, options, favorites, back, ok, up, down, left, right };
inline Key pressed = Key::none;
inline bool pad = false;
inline void onKey(DWORD vk, WORD, BYTE, BOOL, BOOL alt, BOOL held, BOOL released) {
    if (alt || held || released) return;
    switch (vk) {
    case 'O': case VK_GAMEPAD_X: pressed = Key::options; break;
    case 'F': case VK_GAMEPAD_Y: pressed = Key::favorites; break;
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
    // La position du curseur appartient à la liste. La fiche sélectionnée
    // reste stable tout au long d'une action, quelle que soit la page.
    int generalPos = 0, favoritePos = 0, movingFrom = -1, beforePicker = -1;
    bool favorites = false;
    bool picking() const { return beforePicker >= 0; }
    int position() const { return favorites ? favoritePos : generalPos; }
    int& cursor() { return favorites ? favoritePos : generalPos; }
    int limit() const { return favorites ? favoriteCapacity : capacity; }
    int selected() const { return store.atPosition(position(), favorites); }
    bool moving() const { return movingFrom >= 0; }
    int slot = 0, choice = 0, confirm = 0;
    uint32_t selectedId = 0;
    uint32_t selectedStored = 0;
    bool selectedOfficial = false, selectedTemporary = false, selectedParked = false;
    bool cargoHeld = false;
    enum class Action { vehicle, replace, move, favorite, clear };
    int actionCount() const { return cargoHeld ? 3 : 5; }
    Action action(int row) const {
        // Les deux actions d'organisation sont sûres même avec un coffre chargé.
        return static_cast<Action>(cargoHeld && row ? row + 1 : row);
    }
    uint64_t refreshAt = 0;
    phone::Home home;
    bool fromPhone = false, appFailed = false;
    uint64_t screenLostAt = 0, redrawAt = 0;
    Page renderedPage = Page::hidden;
    int renderedTexture = -1;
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
    static_assert(capacity % rows == 0 && favoriteCapacity % rows == 0);
    std::array<unsigned, rows> bagCounts{};
    int bagStart = -1;
    uint64_t bagRevision = 0;

    // Lecture seule des fiches visibles, sans entité ni inventaire en jeu.
    // Réutiliser le même contrôle de modèle, emplacement et intégrité que la restauration.
    void refreshBagCounts() {
        const int start = position() / rows * rows;
        if (bagStart == start && bagRevision == trunk::Archive::revision) return;
        for (int i = 0; i < rows; ++i) {
            const int id = store.atPosition(start + i, favorites);
            const auto model = id < 0 ? 0 : store[id].model;
            trunk::Archive file;
            bagCounts[i] = model && file.open(delivery.copies.reports, id, model)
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
        home.caption.hideApp();
        cancelSelection();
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
        const bool different = oldModel && delivery.copies.activeSlot(source) != slot;
        const bool saved = store.update(slot, car, pay ? &registration : nullptr, different);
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
        tell(fmt(T::Saved, names.get(car.model), std::to_string(store.number(slot)))
            + (pay ? "  −" + dollars(registration.price) + (registration.bank ? " BuckMe" : "") : ""));
        close();
    }
    void clear() {
        const auto oldModel = store[slot].model;
        if (!store.update(slot, Car{})) return tell(t(T::ClearError));
        delivery.copies.retire(slot, oldModel);
        delivery.copies.forget(slot);
        tell(fmt(T::Cleared, std::to_string(store.number(slot))));
        page = Page::list;
    }
    // L'ordre, la navigation et les deux présentations partagent la même liste.
    struct Option { T title, hint; bool Settings::*value; };
    static constexpr Option options[]{
        {T::Language, T::FeesHint, nullptr},
        {T::Immersive, T::FeesHint, &Settings::immersive},
        {T::RemoveSold, T::SaleHint, &Settings::removeSold},
        {T::Pictures, T::PictureHint, &Settings::pictures},
        {T::ImmersiveApp, T::AppHint, &Settings::immersiveApp},
        {T::Debug, T::DebugHint, &Settings::debug}
    };
    static constexpr int optionCount = int(std::size(options));
    std::string optionValue(int i) const {
        if (auto member = options[i].value) return t(settings.*member ? T::On : T::Off);
        return settings.selection < 0 ? std::string(t(T::Auto)) + " · " + languageNames[language]
                                      : std::string(languageNames[language]);
    }
    void optionsKey(Key key, int step) {
        if (step) { choice = (choice + step + optionCount) % optionCount; return; }
        if (key != Key::ok && key != Key::left && key != Key::right) return;
        auto next = settings;
        if (auto member = options[choice].value) {
            if (member == &Settings::immersive && !settings.immersive &&
                (!registration.wallet.add || !registration.wallet.get)) return tell(t(T::NoWallet));
            next.*member = !(next.*member);
        } else {
            const int direction = key == Key::left ? -1 : 1;
            next.selection = (settings.selection + 1 + direction + languageCount + 1) % (languageCount + 1) - 1;
        }
        if (!settings.change(next.selection, next.immersive, next.removeSold, next.debug, next.pictures, next.immersiveApp))
            return tell(t(T::OptionError));
        delivery.copies.debug = settings.debug;
        photos::jobs.enable(settings.pictures);
        if (options[choice].title == T::ImmersiveApp) appFailed = false;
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
    void refreshList() {
        bagStart = -1;
        refreshAt = 0;
        page = Page::list;
    }
    void cancelSelection() {
        if (moving()) cursor() = movingFrom;
        if (picking()) {
            generalPos = beforePicker;
            favorites = true;
        }
        movingFrom = -1;
        beforePicker = -1;
        bagStart = -1;
    }
    void selectRow() {
        const int id = selected();
        if (moving()) {
            if (position() == movingFrom) return cancelSelection();
            if (!store.move(movingFrom, position(), favorites)) return tell(t(T::WriteError));
            log(std::string(favorites ? "favoris " : "collection ") + std::to_string(movingFrom + 1)
                + " -> " + std::to_string(position() + 1));
            movingFrom = -1;
            return refreshList();
        }
        if (picking()) {
            if (!store[id].model) return;
            if (store.favorite(id)) return tell(t(T::AlreadyFavorite));
            if (!store.setFavorite(id, true, favoritePos)) return tell(t(T::WriteError));
            beforePicker = -1;
            favorites = true;
            return refreshList();
        }
        if (id < 0) {
            if (!store.canWrite()) return tell(t(T::ReadError));
            beforePicker = generalPos;
            favorites = false;
            return refreshList();
        }
        slot = id;
        if (!store[slot].model) return save();
        delivery.copies.scanParking(GetTickCount64(), store, true);
        selectedId = delivery.copies.refresh(slot);
        selectedStored = delivery.copies.storedId(slot);
        cargoHeld = selectedStored && !delivery.copies.emptyHold(slot);
        selectedParked = delivery.copies.parking.observed[slot];
        refreshProtection(true);
        page = Page::actions;
        choice = 0;
    }
    void handle(Key key) {
        if (key == Key::none) return;
        if (key == Key::toggle) return close();
        if (page == Page::list && (moving() || picking())) {
            if (key == Key::back) {
                cancelSelection();
                return refreshList();
            }
            if (key == Key::options || key == Key::favorites) return;
        }
        if (page == Page::list && key == Key::favorites) {
            favorites = !favorites;
            return refreshList();
        }
        if (key == Key::options && page == Page::list) {
            page = Page::options;
            choice = 0;
            return;
        }
        if (key == Key::options && page == Page::options) { page = Page::list; return; }
        if (key == Key::back) {
            if (page == Page::list && favorites) {
                favorites = false;
                return refreshList();
            }
            if (page == Page::list) close();
            else page = page == Page::confirm ? Page::actions : Page::list;
            return;
        }
        const int step = key == Key::up ? -1 : key == Key::down ? 1 : 0;
        if (page == Page::options) return optionsKey(key, step);
        if (page == Page::price) return paymentKey(key, step);
        if (page == Page::list) {
            int move = key == Key::left ? -rows : key == Key::right ? rows : step;
            cursor() = (position() + limit() + move) % limit();
            if (key == Key::ok) selectRow();
        } else if (page == Page::actions) {
            choice = (choice + step + actionCount()) % actionCount();
            if (key != Key::ok) return;
            if (choice && !store.canWrite()) return tell(t(T::ReadError));
            if (action(choice) == Action::move) {
                movingFrom = position();
                return refreshList();
            }
            if (action(choice) == Action::favorite) {
                const bool add = !store.favorite(slot);
                if (add && store.favoriteCount() == favoriteCapacity) return tell(t(T::FavoritesFull));
                if (!store.setFavorite(slot, add)) return tell(t(T::WriteError));
                return refreshList();
            }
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
                if (confirm && action(choice) == Action::replace) save();
                else if (confirm && action(choice) == Action::clear) clear();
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

    std::string total() const {
        return std::to_string(favorites ? store.favoriteCount() : store.used()) + " / " + std::to_string(limit());
    }
    std::string listHeading() const {
        if (moving()) return std::string(t(T::Move)) + " " + number(movingFrom + 1) + " · " + names.get(store[slot].model);
        return t(!store.canWrite() ? T::ReadOnly : picking() ? T::PickFavorite : favorites ? T::Favorites : T::Shared);
    }
    std::string pageNumber() const {
        return std::string(t(T::Page)) + " " + std::to_string(position() / rows + 1) + " / " + std::to_string(limit() / rows);
    }
    std::string rowName(int id) const {
        if (id < 0 || !store[id].model) return t(T::Free);
        return (!favorites && store.favorite(id) ? "★ " : "") + names.get(store[id].model);
    }
    std::string actionHeading() const {
        if (page == Page::confirm)
            return choice == 0 ? fmt(T::RecallQ, "#" + std::to_string(selectedId)) : t(choice == 1 ? T::ReplaceQ : T::ClearQ);
        const auto& parts = store[slot].parts;
        return parts.empty() ? t(T::ModelOnly) : fmt(T::Parts, std::to_string(parts.size()));
    }
    std::string actionLabel(int i) const {
        if (page == Page::confirm)
            return t(!i ? T::Cancel : choice == 0 ? T::YesRecall : choice == 1 ? T::YesReplace : T::YesClear);
        switch (action(i)) {
        case Action::replace: return t(T::Replace);
        case Action::move: return t(T::Move);
        case Action::favorite: return t(store.favorite(slot) ? T::RemoveFavorite : T::AddFavorite);
        case Action::clear: return t(T::Clear);
        default: return selectedParked ? t(T::Out) : selectedOfficial ? t(T::Protected)
                    : selectedId ? fmt(T::Recall, "#" + std::to_string(selectedId)) : t(T::Call);
        }
    }
    const char* safetyHint() const {
        if (page == Page::confirm && !choice && !delivery.copies.emptyTrunk(slot))
            return t(delivery.copies.savedCargo(slot) ? T::CargoSaved
                : delivery.copies.keepForSession(slot) ? T::Session : selectedTemporary ? T::TempHold : T::Trunk);
        if (page == Page::actions && !choice && (selectedOfficial || selectedParked))
            return t(selectedParked ? T::Parked : T::Official);
        return nullptr;
    }
    const char* acceptHint() const {
        if (page == Page::actions && !choice) return t(selectedId ? T::EmptyPark : T::OnFoot);
        if (page != Page::list) return t(T::Accept);
        const int id = selected();
        const bool occupied = id >= 0 && store[id].model;
        if (picking() && !occupied) return nullptr;
        return t(moving() ? (position() == movingFrom ? T::Cancel : occupied ? T::Swap : T::Move)
            : picking() || id < 0 ? T::AddFavorite : occupied ? T::Actions : T::Save);
    }
    const char* backHint() const {
        return t(page != Page::list ? T::Back : moving() || picking() ? T::Cancel : favorites ? T::Back : T::Close);
    }
    std::string paymentLabel(int i) const {
        return !i ? t(T::Cancel) : fmt(T::Pay, dollars(registration.price)) + (registration.bank ? "  ·  BuckMe" : "");
    }
    std::string paymentHint() const {
        const auto& bill = registration;
        if (bill.shown < 0) return t(T::NoWallet);
        if (bill.shown < bill.price) return std::string(t(bill.insufficient()))
            + (bill.canBank() ? std::string("   ← →  ") + (bill.bank ? t(T::Cash) : "BuckMe") : "");
        return bill.canBank() ? std::string("← →   ") + t(T::Cash) + "  /  BuckMe" : t(T::CashOnly);
    }

    void drawOptions() const {
        drawRect(x, 0.12f, w, 0.489f, dark);
        drawRect(x, 0.12f, w, 0.005f, mint);
        title();
        label(t(T::Options), right, 0.149f, 0.021f, mint, 2, 0.13f);
        for (int i = 0; i < optionCount; ++i) {
            float y = 0.207f + 0.046f * i;
            const bool active = choice == i;
            if (active) drawRect(x + 0.007f, y, w - 0.014f, 0.043f, mint);
            auto text = active ? ink : white;
            label(t(options[i].title), left, y + 0.008f, 0.020f, text, 0, i ? 0.204f : 0.094f);
            label("‹  " + optionValue(i) + "  ›", right, y + 0.008f, 0.020f, text, 2, i ? 0.079f : 0.185f);
        }
        label(t(options[choice].hint), left, 0.498f, 0.018f, muted);
        if (options[choice].hint == T::FeesHint)
            label(registration.canBank() ? std::string(t(T::Cash)) + "  /  BuckMe" : t(T::CashOnly),
                  left, 0.526f, 0.018f, muted);
        label("← →   " + std::string(t(T::Select)) + "       " + backKey() + "   " + t(T::Back),
              left, 0.568f, 0.018f, mint);
    }
    static std::string backKey() { return pad ? "B" : t(T::Backspace); }
    static std::string okKey() { return pad ? "A" : t(T::Enter); }
    void drawPrice() const {
        const auto& bill = registration;
        const bool low = bill.shown < bill.price;
        drawRect(x, 0.12f, w, 0.385f, dark);
        drawRect(x, 0.12f, w, 0.005f, mint);
        label(t(T::Register), left, 0.141f, 0.029f, white);
        label(number(store.number(slot)) + "    " + names.get(bill.model), left, 0.189f, 0.021f, muted);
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
            label(paymentLabel(i), left, y + 0.006f, 0.021f, choice == i ? ink : white);
        }
        label(paymentHint(),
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
        label(total(),
              right, 0.149f, 0.021f, mint, 2);
        drawRect(left, 0.201f, w - 0.032f, 0.0015f, 0x476166FF);
        if (list) {
            label(listHeading(), left, 0.214f, 0.017f, muted, 0, 0.195f);
            label(pageNumber(), right, 0.214f, 0.017f, muted, 2, 0.089f);
        } else {
            label(number(store.number(slot)) + "    " + names.get(car.model), left, 0.212f, 0.024f, white);
            label(actionHeading(),
                  left, 0.257f, 0.019f, actions ? muted : 0xFFD19CFF);
        }
        const int start = position() / rows * rows;
        for (int i = 0; i < count; ++i) {
            float y = base + 0.042f * i;
            bool active = i == (list ? position() - start : actions ? choice : confirm);
            if (active) drawRect(x + 0.007f, y, w - 0.014f, 0.041f, mint);
            auto text = active ? ink : white;
            if (list) {
                const int id = store.atPosition(start + i, favorites);
                const auto model = id < 0 ? 0 : store[id].model;
                const bool out = id >= 0 && delivery.copies.out(id);
                label(number(start + i + 1), left, y + 0.008f, 0.018f,
                      active ? ink : start + i == movingFrom ? mint : muted, 0, 0.036f);
                auto name = rowName(id);
                if (bagCounts[i]) name += " - " + bagsInTrunk(bagCounts[i]);
                constexpr float nameX = left + 0.04f;
                float space = right - nameX;
                if (out) space -= (std::min)(0.075f, getTextWidth(t(T::Out), 0.017f)) + 0.010f;
                label(name, nameX, y + 0.006f, 0.021f, model || active ? text : muted, 0, space);
                if (out) label(t(T::Out), right, y + 0.008f, 0.017f, active ? ink : mint, 2, 0.075f);
            } else {
                label(actionLabel(i),
                      left, y + 0.006f, 0.021f, text);
            }
        }
        drawRect(left, foot, w - 0.032f, 0.0015f, 0x476166FF);
        if (auto warning = safetyHint()) {
            label(warning, left, foot + 0.013f, 0.019f, 0xFFD19CFF, 0, w - 0.032f);
        } else {
            const char* hint = acceptHint();
            if (hint) label(okKey() + "   " + hint, left, foot + 0.013f, 0.019f, mint, 0, list ? 0.188f : w - 0.032f);
            if (list && !moving() && !picking()) {
                label(std::string(pad ? "X   " : "O   ") + t(T::Options), right, foot + 0.013f, 0.019f, mint, 2, 0.095f);
                label(std::string(pad ? "Y   " : "F   ") + t(favorites ? T::AllCars : T::Favorites),
                      right, foot + 0.049f, 0.017f, mint, 2, 0.12f);
            }
        }
        label(std::string(list ? "← →   " : "↑ ↓   ") + t(list ? T::Page : T::Select) + "       " +
              backKey() + "   " + backHint(),
              left, foot + 0.049f, 0.017f, muted, 0, list && !moving() && !picking() ? 0.165f : w - 0.032f);
    }

    static constexpr uint32_t panel = 0x1B3539FF, lineColor = 0x476166FF, warningColor = 0xFFD19CFF;
    static void phoneRow(const phone::Handset& ui, float y, const std::string& text, bool active) {
        ui.box(20, y, 472, 54, active ? mint : panel);
        ui.text(text, 34, y + 8, 28, active ? ink : white);
    }
    static void phonePicture(const phone::Handset& ui, const Preview::Image& picture, bool compact) {
        const float top = compact ? 118.f : 176.f;
        const float height = compact ? 172.f : 218.f;
        const float width = picture.square ? height : 2 * height;
        ui.box(20, top, 472, height, panel);
        if (picture.handle >= 0)
            ui.image(picture.handle, (512 - width) / 2, top, width, height);
        else
            ui.text(t(picture.handle == -2 ? T::Loading : T::NoPreview), 256, top + height / 2 - 16, 25, muted, 444, 1);
        ui.text(t(picture.caption), 256, top + height + 3, 20, muted, 444, 1);
    }
    void phoneList(const phone::Handset& ui, const Preview::Image& picture) const {
        const int id = selected();
        if (id >= 0 && store[id].model) phonePicture(ui, picture, true);
        else {
            ui.box(20, 118, 472, 172, panel);
            ui.text(number(position() + 1), 256, 142, 48, mint, 444, 1);
            ui.text(t(T::Free), 256, 212, 30, white, 444, 1);
        }
        ui.text(listHeading(), 34, 331, 22, muted, 285);
        ui.text(pageNumber(), 478, 331, 22, muted, 148, 2);
        const int start = position() / rows * rows;
        for (int i = 0; i < rows; ++i) {
            const int pos = start + i, index = store.atPosition(pos, favorites);
            const bool active = pos == position(), full = index >= 0 && store[index].model;
            const bool out = full && delivery.copies.out(index);
            const float y = 368.f + 46 * i;
            if (active) ui.box(20, y, 472, 46, mint);
            ui.text(number(pos + 1), 34, y + 8, 23, active ? ink : pos == movingFrom ? mint : muted, 44);
            const float space = out ? 296.f : 388.f;
            const bool cargo = bagCounts[i] != 0;
            ui.text(rowName(index), 88, y + (cargo ? -2 : 5), cargo ? 22.f : 27.f,
                    active ? ink : full ? white : muted, space);
            if (cargo) ui.text(bagsInTrunk(bagCounts[i]), 88, y + 22, 18, active ? ink : muted, space);
            if (out) ui.text(t(T::Out), 478, y + 8, 22, active ? ink : mint, 86, 2);
        }
        const bool normal = !moving() && !picking();
        if (auto hint = acceptHint()) ui.text(okKey() + "  " + hint, 34, 854, 24, mint, normal ? 277.f : 444.f);
        if (normal) {
            ui.text(std::string(pad ? "X  " : "O  ") + t(T::Options), 478, 854, 24, mint, 157, 2);
            ui.text(std::string(pad ? "Y  " : "F  ") + t(favorites ? T::AllCars : T::Favorites),
                    478, 900, 23, mint, 212, 2);
        }
        ui.text(std::string("← →  ") + t(T::Page), 34, 900, 23, muted, 217);
    }
    void phoneSettings(const phone::Handset& ui) const {
        for (int i = 0; i < optionCount; ++i) {
            const float y = 137.f + 91 * i;
            const bool active = choice == i;
            ui.box(20, y, 472, 84, active ? mint : panel);
            ui.text(t(options[i].title), 34, y + 5, 28, active ? ink : white);
            ui.text("‹  " + optionValue(i) + "  ›", 478, y + 43, 25, active ? ink : mint, 444, 2);
        }
        ui.note(t(options[choice].hint), 706, muted);
        if (options[choice].hint == T::FeesHint)
            ui.text(registration.canBank() ? std::string(t(T::Cash)) + "  /  BuckMe" : t(T::CashOnly), 34, 798, 22, muted);
        ui.text(std::string("← →  ") + t(T::Select), 34, 865, 26, mint);
    }
    void phonePrice(const phone::Handset& ui) const {
        const auto& bill = registration;
        const bool low = bill.shown < bill.price;
        ui.text(bill.canBank() ? std::string("‹  ") + bill.method() + "  ›" : bill.method(), 34, 450, 28, mint, 236);
        ui.text(dollars(bill.shown), 478, 450, 28, white, 196, 2);
        ui.text(t(T::Price), 34, 499, 27, white, 270);
        ui.text(dollars(bill.price), 478, 499, 28, low ? warningColor : mint, 162, 2);
        for (int i = 0; i < 2; ++i) phoneRow(ui, 568.f + 62 * i, paymentLabel(i), choice == i);
        ui.note(paymentHint(), 717, low ? warningColor : muted);
    }
    void drawPhone(const Preview::Image& picture) const {
        const phone::Handset ui;
        ui.box(0, 0, 512, 1024, 0x102124FF);
        ui.box(0, 0, 512, 12, mint);
        if (icon.logo >= 0) ui.image(icon.logo, 32, 54, 44, 44);
        ui.text("Car Slots", icon.logo >= 0 ? 88.f : 34.f, 51, 36, white, 178);
        ui.text(page == Page::options ? t(T::Options) : page == Page::price ? t(T::Register) : total(),
                478, 60, 25, mint, 201, 2);
        ui.box(34, 840, 444, 2, lineColor);
        if (page == Page::list) phoneList(ui, picture);
        else if (page == Page::options) phoneSettings(ui);
        else {
            ui.text(number(store.number(slot)) + "    " + names.get(page == Page::price ? registration.model : store[slot].model),
                    34, 122, 30, white);
            phonePicture(ui, picture, false);
            if (page == Page::price) phonePrice(ui);
            else {
                const bool actions = page == Page::actions;
                if (actions) ui.text(actionHeading(), 34, 450, 24, muted);
                else ui.note(actionHeading(), 450, warningColor);
                for (int i = 0; i < (actions ? actionCount() : 2); ++i)
                    phoneRow(ui, (actions ? 508.f : 569.f) + 62 * i, actionLabel(i), i == (actions ? choice : confirm));
            }
            if (auto warning = safetyHint()) ui.note(warning, 854, warningColor);
            else ui.text(okKey() + "  " + acceptHint(), 34, 862, 25, mint);
        }
        ui.text(backKey() + "  " + backHint(), 256, 949, 22, muted, 412, 1);
    }
    void render(uint64_t now, Key key) {
        Preview::Image picture;
        if (page != Page::options) {
            const int id = page == Page::list ? selected() : slot;
            picture = preview.update(page == Page::price ? registration.model : id < 0 ? 0 : store[id].model, names, now,
                                     page == Page::price ? -1 : id);
        }
        if (fromPhone && settings.immersiveApp && !appFailed) {
            const bool first = !home.caption.appShown;
            // Ne pas ralentir la navigation ni la première image d’une photo.
            // Pour les autres changements, ViceHook conserve le dernier dessin.
            if (!first && key == Key::none && page == renderedPage &&
                picture.handle == renderedTexture && now < redrawAt) return;
            if (home.screen && home.caption.displayApp([&] { drawPhone(picture); })) {
                if (first) log("application immersive active");
                renderedPage = page;
                renderedTexture = picture.handle;
                redrawAt = now + 80;
                return;
            }
            appFailed = true;
            log("application immersive indisponible, menu classique");
        }
        home.caption.hideApp();
        draw();
        if (page != Page::options) preview.draw(names, picture);
    }

public:
    void init(const fs::path& mods, HMODULE instance, Wallet wallet = Wallet::detect()) {
        store.open(mods / L"GarageLibre");
        delivery.copies.slots = &store;
        delivery.copies.reports = mods / L"GarageLibre";
        delivery.copies.persist = store.canWrite();
        delivery.copies.parking.init(delivery.copies.reports, store);
        log(delivery.copies.writer.init() ? "restauration des sacs disponible" : "restauration des sacs indisponible");
        log(delivery.copies.trunks.init() ? "coffre équipement disponible" : "coffre équipement indisponible");
        settings.open(mods / L"GarageLibre");
        delivery.copies.debug = settings.debug;
        photos::jobs.enable(settings.pictures);
        registration.wallet = wallet;
        if (GetFileAttributesW((mods / L"GarageLibre" / L"vehicules.gl.buckme.pending").c_str()) != INVALID_FILE_ATTRIBUTES) {
            registration.uncertain();
            tell(t(T::BankCheck));
        }
        log(registration.canBank() ? "BuckMe disponible" : "BuckMe indisponible, espèces uniquement");
        const auto modelCount = names.load();
        delivery.copies.catalog = &names;
        preview.init(mods);
        preview.personal.init(instance, mods / L"GarageLibre", store);
        const bool tile = phone::install();
        if (tile) home.caption.init();
        shops.init();
        icon.init(mods, instance);
        log("Car Slots v1.3.0 langue=" + std::string(locales[language]) + " téléphone=" + std::string(tile ? "actif" : "indisponible")
            + " catalogue intégré=" + std::to_string(modelCount)
            + " emplacements=" + std::to_string(store.used()) + "/" + std::to_string(capacity));
        if (!store.canWrite()) tell(store.recovered ? t(T::Recovered)
                                                  : t(T::DataError));
        else if (!tile) tell(t(T::NoPhone));
    }
    void shutdown() {
        photos::stop();
        delivery.cancel();
        delivery.copies.releaseStored();
        home.caption.shutdown();
        icon.shutdown();
        preview.shutdown();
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
                fromPhone = launch;
                appFailed = false;
                screenLostAt = 0;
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
        } else if (home.caption.appShown && !home.screen) {
            // Ne jamais confirmer une action à l'aveugle. Tolérer une brève
            // interruption du rendu, puis libérer les commandes si le téléphone se ferme.
            if (!screenLostAt) screenLostAt = now;
            if (now - screenLostAt >= 250 || key == Key::toggle || key == Key::back) close();
            else phone::blockMenuInput();
            return;
        } else {
            screenLostAt = 0;
            if (now >= ignoreUntil || key == Key::back || key == Key::toggle) handle(key);
        }
        if (page != Page::hidden) {
            if (page == Page::actions && !selectedId &&
                (delivery.copies.id(slot) || selectedParked != delivery.copies.parking.observed[slot])) page = Page::list;
            if (page == Page::actions && selectedId && now >= refreshAt) {
                if (delivery.copies.refresh(slot) != selectedId) page = Page::list;
                else refreshProtection();
            }
            if (page == Page::list && now >= refreshAt) {
                const int start = position() / rows * rows;
                for (int i = start; i < start + rows; ++i) {
                    const int id = store.atPosition(i, favorites);
                    if (id >= 0) delivery.copies.refresh(id);
                }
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
            blockGameKey('F');
            render(now, key);
        }
    }
};
} // namespace gl
