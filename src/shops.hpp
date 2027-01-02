#pragma once
#include "game.hpp"
#include <atomic>

// Xbox 1.0.2.1. Identifiants des textes du jeu, indépendants de la langue.
// Le magasin peut aussi proposer de réparer ou restaurer la peinture : ces
// demandes payantes ont leurs propres libellés, jamais validés ici.
namespace gl::shops {
constexpr uint32_t unowned = 0x71C84C58, unownedTitle = 0xBFDCE87C, sellFor = 0x208B8757;
constexpr uint64_t uiPoll = 0x0D8086C86FDC8EFCull, dialog = 0x8D57FCA15522B1C4ull, activity = 0x9B59BE8D75811EA2ull,
    enter = 0x4A08B8D89855593Dull, leave = 0xD7E9B1D714DD08B9ull, fenced = 0xD718021CFCC036E7ull,
    label = 0x2383CE86E9D52467ull, withArgs = 0xC353F42F8DF7CA46ull, withArg = 0x6A8A4B809BEC56D9ull;
enum Signal : unsigned {
    started = 1, contact = 2, offer = 4, paid = 8, ended = 16, tuning = 32, buyer = 64, question = 128
};
inline std::atomic<unsigned> signals{};
inline std::atomic<uint64_t> lastDialog{}, selection{};
inline std::atomic<uint32_t> vendor{};
inline unsigned fromLabel(uint32_t key) {
    switch (key) {
    case unowned: return tuning;
    case sellFor: return offer;
    case 0x190251C8: case 0x61A4B076: return buyer; // Randy et Moses
    // Autres questions de l'atelier, y compris les variantes non immatriculées.
    case 0x0C49419C: case 0xB6C99696: case 0x2E685953: case 0xAA3E13A8: // réparation
    case 0x84A18F55: case 0x12EEABE1: case 0x4B7A2874: // peinture
    case 0x192A839A: case 0x6FE0226E: case 0x7B47157E: case 0xDF925D82: // modifications
    case 0xABBB9452: case 0x8AABAD60: case 0x5191F464: case 0xE232CE09:
    case 0x7EA18700: case 0x04A5FC18: case 0xEF0C1413: return question;
    default: return 0;
    }
}
// Les callbacks de nativeWatch ne font aucun appel au jeu.
inline void observe(uint64_t id, const uint64_t* args, int count, const uint64_t* result) {
    unsigned bits = 0;
    if (id == leave) bits = ended;
    else if (!args || count < 1) return;
    else if (id == uiPoll) {
        if (count < 2 || !result || !(result[0] & 255) || !args[1]) return;
        uint64_t event[2]{};
        if (!memRead(reinterpret_cast<const void*>(args[1]), event, sizeof event)
            || uint32_t(event[0]) != 0xB841988C) return; // ITEM_SELECTED
        const auto item = uint32_t(event[1]);
        selection.store((args[0] << 32) | item);
        if (item == 0x34409E67 || item == 0xCE31DD5D || item == 0xC34A709E
            || item == 0xC4D0BE6C || item == 0xF50CB100) bits = offer;
    } else if (id == activity) bits = args[0] ? started : ended;
    else if (id == enter) {
        vendor.store(uint32_t(args[0]));
        bits = contact;
    } else if (id == fenced && int32_t(args[0]) > 0) bits = paid;
    else if (id == dialog && count >= 2) {
        lastDialog.store((args[0] << 32) | uint32_t(args[1]));
        bits = fromLabel(uint32_t(args[0])) | fromLabel(uint32_t(args[1]));
    } else if ((id == label || id == withArg || id == withArgs) && count >= 2)
        bits = fromLabel(uint32_t(args[1]));
    if (bits) signals.fetch_or(bits);
}

// ViceHook src/pause.cpp (MIT), gestionnaire de dialogues et constante A.
// Répondre à la boîte identifiée uniquement. Aucune touche clavier/manette
// globale et aucun changement du statut d'immatriculation de la voiture.
struct Page {
    uint64_t key = 0;
    uint8_t reserved[0x24]{};
    uint32_t title = 0, body = 0, buttons[5]{};
    uint8_t hold = 0, pad[7]{};
    uint32_t style = 0;
    uint8_t scripted = 0, end[3]{};
    bool warning() const {
        return scripted == 1 && title == unownedTitle && body == unowned && !hold
            && key == ((uint64_t(title) << 32) | body) && buttons[0] != 0;
    }
};
static_assert(sizeof(Page) == 0x58 && offsetof(Page, title) == 0x2c && offsetof(Page, scripted) == 0x54);
struct Alerts {
    using Ptr = uint8_t*;
    Ptr* manager = nullptr;
    using Respond = void (*)(Ptr, void*);
    Respond respond = nullptr;
    struct Press { uint64_t reserved, handle; uint32_t button, pad; };
    static_assert(sizeof(Press) == 24);
    void init() {
        size_t size = 0;
        auto base = static_cast<Ptr>(getGameImage(&size));
        if (!base || size < 0x9E24E00 || getGameVersion() != build) return;
        if (!trunk::Api::match(base + 0x53D54B0, {0x48,0x8B,0x05,0x41,0xF9,0xA4,0x04,0xC3})
            || !trunk::Api::match(base + 0x2358655, {0x48,0x39,0x11,0x74,0x21,0x48,0x83,0xC1,0x58})
            || !trunk::Api::match(base + 0x235867B, {0x40,0x8A,0x69,0x54,0x48,0x89,0xD9,0xE8})) return;
        manager = reinterpret_cast<Ptr*>(base + 0x9E24DF8);
        respond = reinterpret_cast<Respond>(base + 0x2358620);
    }
    bool current(Page& page, Ptr& owner) const {
        // count à +14h, table à +18h. Une pile de dialogues est ambiguë.
        Ptr rows = nullptr;
        uint32_t count = 0;
        return manager && memRead(manager, &owner, sizeof owner) && owner
            && memRead(owner + 0x14, &count, sizeof count) && count == 1
            && memRead(owner + 0x18, &rows, sizeof rows) && rows
            && memRead(rows, &page, sizeof page) && page.key;
    }
    bool empty() const {
        Ptr owner = nullptr;
        uint32_t count = 0;
        return manager && memRead(manager, &owner, sizeof owner)
            && (!owner || (memRead(owner + 0x14, &count, sizeof count) && count == 0));
    }
    bool accept(uint64_t expected) {
        Page page{};
        Ptr owner = nullptr;
        if (!respond || !current(page, owner) || !page.warning() || page.key != expected) return false;
        Press payload{0, expected, 0xBECD815A, 0};
        __try {
            respond(owner, &payload);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) { respond = nullptr; return false; }
    }
};

// ViceHook 0.33.0 (822d85ec), src/input.cpp et src/console.cpp.
// La commande « pad A » de ViceHook passe par les lectures SDL/XInput de
// la couche du jeu. padPress est interne : vérifier la release et l'intégralité
// de la fonction avant utilisation. Aucune console ou interface externe à ouvrir.
struct WorkshopPad {
    using Press = void (*)(WORD, DWORD, const int16_t*);
    using Owner = int (*)(char*, int);
    Press press = nullptr;
    Owner owner = nullptr;
    static constexpr DWORD duration = 120;

    static WorkshopPad detect() {
        WorkshopPad result;
        const auto dll = GetModuleHandleW(L"ViceHook.dll");
        if (!dll || getHookVersion() < 0x001500) return result;
        result.owner = std::bit_cast<Owner>(GetProcAddress(dll, "inputOwnerTop"));
        if (getHookVersion() != 0x002100 || !result.owner) return result;
        char version[96]{};
        getHookBuild(version, sizeof version);
        if (std::string_view(version) != "0.33.0 release 822d85ec") return result;
        const auto base = reinterpret_cast<const uint8_t*>(dll);
        const auto target = base + 0xBD3E0;
        char code[0x103]{};
        if (memRead(target, code, sizeof code) && checksum({code, sizeof code}) == 0x07EFE4BEu
            && trunk::Api::match(base + 0x91050, {0xE8,0x8B,0xC3,0x02,0x00}))
            result.press = std::bit_cast<Press>(target);
        return result;
    }
    bool occupied() const {
        char name[104]{};
        return owner && owner(name, sizeof name) != 0;
    }
    bool tap() {
        if (!press) return false;
        __try {
            press(0x1000, duration, nullptr); // A. Aucun axe, aucune saisie envoyée à Windows.
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            press = nullptr;
            return false;
        }
    }
};

// L'atelier dessine aussi cet avertissement dans son propre menu, hors de
// la pile de dialogues. L'entrée en magasin puis la construction du texte
// 71C84C58 servent de repères. Une seule impulsion par visite, sans répétition.
struct MenuWarning {
    static constexpr uint32_t accept = 0x43DBF61F, back = 0x308588E6; // INPUT_GAME_MENU_ACCEPT / CANCEL
    bool inside = false, seen = false, sent = false;
    uint64_t since = 0;

    static bool manualInput(const VhPad& pad) {
        if (pad.buttons & 0xF3FF) return true; // navigation, boutons et gâchettes hautes
        for (int group = 0; group < 3; ++group)
            if (PAD::IS_CONTROL_PRESSED(group, accept) || PAD::IS_CONTROL_PRESSED(group, back)) return true;
        return false;
    }
    void cancel(const char* reason) {
        if (since) log(std::string("atelier continuer annulé : ") + reason);
        since = 0;
    }
    void tick(uint64_t now, unsigned events, bool ready, bool changed, const Alerts& alerts, WorkshopPad& input) {
        if (events & ended) { *this = {}; return; }
        if (events & (started | contact)) inside = true;
        if ((events & tuning) && inside && !seen) {
            seen = true;
            since = now;
        }
        if (!since) return;
        if (!ready || !gameInView() || input.occupied() || CAM::IS_SCREEN_FADING_OUT())
            return cancel("contexte changé");
        if (changed || (events & (offer | paid | question)) || !alerts.empty())
            return cancel("autre écran");
        VhPad state{};
        const bool connected = getPadState(&state) != FALSE;
        if (manualInput(state)) return cancel("commande manuelle");
        // La création du texte précède l'affichage et la prise de focus du menu.
        const auto elapsed = now - since;
        const bool usePad = connected && input.press;
        if (elapsed > (usePad ? 450u : 850u)) return cancel("délai dépassé");
        if (elapsed < (usePad ? 80u : 520u) || CAM::IS_SCREEN_FADING_IN()) return;
        // Un événement peut aussi arriver sur un autre thread pendant cette image.
        if (lastDialog.load() || selection.load() || (signals.load() & (ended | offer | paid | question)))
            return cancel("écran en transition");
        since = 0;
        sent = true;
        if (usePad) {
            const bool ok = input.tap();
            log(std::string("atelier continuer manette A ") + (ok ? "demandé" : "indisponible")
                + " délai=" + std::to_string(elapsed) + " ms durée=" + std::to_string(WorkshopPad::duration) + " ms");
            return;
        }
        // Sans manette ou sur une autre version, conserver la commande native.
        // Ne jamais cumuler les deux méthodes ni réessayer sur l'écran suivant.
        unsigned groups = 0;
        for (int group = 0; group < 3; ++group)
            if (PAD::SET_CONTROL_VALUE_NEXT_FRAME(group, accept, 1.f)) groups |= 1u << group;
        log("atelier continuer natif groupes=" + std::to_string(groups)
            + " manette=" + std::to_string(connected) + " délai=" + std::to_string(elapsed) + " ms");
    }
};

// Les deux compteurs story000 couvrent le Pay 'n' Spray et les receleurs.
// Voir Save Garage, engine/fencing.py. Lecture seule via STATS.
struct Totals {
    int vehicles = -1;
    int64_t proceeds = -1;
    static Totals read() {
        struct Id { uint32_t base, kind, owner = 0x5B5EEFFE; };
        Id count{0x3A9437FC, 0xDD245B9C}; // fenced.vehicle
        Id money{0xD5188146, 0x45D2D4C4}; // lifetimemoneyearned.soldvehicles
        Totals result;
        int64_t cars = 0;
        int64_t dollars = 0;
        if (vh::invoke<bool>(0x37FD10C1898043D5ull, &count, &cars) && cars >= 0 && cars < INT_MAX)
            result.vehicles = int(cars);
        if (vh::invoke<bool>(0xA2198AE3A7ABEE4Bull, &money, &dollars) && dollars >= 0) result.proceeds = dollars;
        return result;
    }
};

struct Visit {
    int slot = -1;
    uint32_t serial = 0;
    Vehicle car{};
    Ped driver{};
    uint64_t model = 0, lastDrive = 0, until = 0, warned = 0, paidAt = 0;
    Totals before{};
    bool selling = false, atShop = false, measured = false;
    int reported = -1;
    bool confirmed(Totals after, uint64_t now) const {
        if (slot < 0 || now > until || !selling || !warned) return false;
        // Une seule voiture, même conducteur. Un versement ordinaire, une vente
        // de sacs, un passage au garage ou une disparition ne suffisent pas.
        const bool counted = before.vehicles >= 0 && after.vehicles >= 0;
        const bool earned = before.proceeds >= 0 && after.proceeds >= 0;
        if (counted && int64_t(after.vehicles) != int64_t(before.vehicles) + 1) return false;
        if (earned && after.proceeds <= before.proceeds) return false;
        return counted || (earned && paidAt && now - paidAt < 3000);
    }
};

class Monitor {
    Visit visit;
    Alerts alerts;
    MenuWarning warning;
    WorkshopPad input;
    uint64_t pageId = 0, opened = 0, nextRead = 0, lastTick = 0;
    bool sent = false, enabled = false;
    bool wasOpted = false;
    uint64_t fade = 0;
    unsigned deferred = 0;
    void reset() {
        visit = {};
        warning = {};
        pageId = opened = nextRead = fade = 0;
        deferred = 0;
        sent = false;
    }
    void warn(uint64_t now, const Store& store) {
        if (!visit.selling || now > visit.until) {
            visit.warned = now;
            tell(fmt(T::SaleWarn, std::to_string(store.number(visit.slot))));
        }
        visit.selling = true;
        visit.until = now + 120000;
    }
    void checkPage(uint64_t now, bool driving, bool hidden, unsigned& events) {
        Page page{};
        Alerts::Ptr owner = nullptr;
        if (!alerts.current(page, owner)) {
            pageId = 0;
            return;
        }
        if (page.key != pageId) {
            pageId = page.key;
            opened = now;
            sent = false;
            log("atelier dialogue titre=" + hex(page.title) + " texte=" + hex(page.body)
                + " page=" + hex(page.key));
            if (page.title == sellFor || page.body == sellFor) events |= offer;
        }
        if (!sent && !warning.sent && driving && hidden && page.warning() && now - opened >= 120 && now - opened < 1500) {
            sent = true;
            warning.seen = true;
            log(alerts.accept(page.key) ? "atelier avertissement acquitté" : "atelier avertissement conservé");
        }
    }
public:
    void init(Alerts source = {}, WorkshopPad controls = WorkshopPad::detect()) {
        signals.store(0);
        lastDialog.store(0);
        selection.store(0);
        vendor.store(0);
        alerts = source;
        input = controls;
        if (!alerts.manager) alerts.init();
        enabled = getGameVersion() == build && getHookVersion() >= 0x001500;
        if (!enabled) return;
        int watched = 0;
        for (auto id : {dialog, activity, enter, leave, fenced, label, withArgs, withArg, uiPoll})
            if (nativeWatch(id, observe)) ++watched;
        log("atelier dialogues=" + std::to_string(alerts.manager != nullptr)
            + " événements=" + std::to_string(watched) + "/9 appui A=" + std::to_string(input.press != nullptr));
    }
    // Un retour vrai demande au menu d'abandonner toute confirmation obsolète.
    bool tick(uint64_t now, Copies& copies, Store& store, bool opted, bool hidden) {
        if (!enabled) return false;
        unsigned events = signals.exchange(0);
        const auto shown = lastDialog.exchange(0);
        const auto selected = selection.exchange(0);
        if (lastTick && (wasOpted != opted || now - lastTick > 4000)) {
            reset();
            events = 0;
        }
        wasOpted = opted;
        lastTick = now;
        const Ped player = PLAYER::PLAYER_PED_ID();
        if (!game::alive(player)) { reset(); return false; }
        // Un fondu peut masquer la livraison au receleur. Ne rien valider dans
        // le noir, et oublier le contexte en cas de chargement prolongé.
        if (CAM::IS_SCREEN_FADED_OUT()) {
            warning.cancel("fondu");
            if (!fade) fade = now;
            if (visit.slot < 0 || player != visit.driver || now - fade > 3500) reset();
            else deferred |= events & (contact | buyer | started | ended | offer | paid);
            return false;
        }
        if (fade) {
            if (player != visit.driver || now - fade > 3500) reset();
            events |= std::exchange(deferred, 0u);
            fade = 0;
        }
        auto v = PED::GET_VEHICLE_PED_IS_USING(player, FALSE);
        if (v.valid() && !ENTITY::DOES_ENTITY_EXIST(v)) v = {};
        if (visit.slot >= 0 && (visit.driver != player || (v.valid() && visit.car != v))) {
            reset();
            events = 0;
        }
        const int slot = copies.activeSlot(v);
        const bool driving = slot >= 0 && game::matches(v, store[slot].model)
            && VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) == player && !trunk::official(v);
        if (driving) {
            if (visit.slot != slot || visit.serial != copies.id(slot)) {
                reset();
                visit.slot = slot;
                visit.serial = copies.id(slot);
                visit.driver = player;
                visit.car = v;
                visit.model = store[slot].model;
            }
            visit.lastDrive = now;
        } else if (visit.slot < 0 || player != visit.driver || (v.valid() && !visit.selling)
                   || now - visit.lastDrive > (visit.selling ? 18000ull : 3500ull)) {
            reset();
            return false;
        }
        const int i = visit.slot;
        if (copies.assignment[i] != visit.serial || store[i].model != visit.model
            || copies.storedId(i) || copies.pending()
            || (game::matches(visit.car, visit.model) && trunk::official(visit.car))) {
            reset();
            return false;
        }
        if (shown) log("atelier dialogue natif=" + hex(shown));
        if (events & tuning) log("atelier texte véhicule non enregistré emplacement=" + std::to_string(i + 1));
        checkPage(now, driving, hidden, events);
        warning.tick(now, events, driving && hidden, shown || selected || pageId, alerts, input);
        if (!opted || !store.canWrite()) return false;
        const auto number = std::to_string(store.number(i));
        if (selected && (selected >> 32) != 0xC44A10D7)
            log("atelier sélection=" + hex(selected) + " emplacement=" + number);
        if (events & started) {
            visit.atShop = true;
            log("atelier entrée emplacement=" + number);
        }
        if (events & (contact | buyer)) {
            const auto shop = (events & contact) ? vendor.load() : 0u;
            log("vente contact=" + hex(shop) + " emplacement=" + number);
            if ((events & buyer) || !visit.atShop || shop == 0xC71DBE0E || shop == 0x9C8CB2DC)
                warn(now, store);
        }
        if (events & offer) {
            log("vente confirmation ouverte emplacement=" + number);
            warn(now, store);
        }
        if (events & paid) {
            visit.paidAt = now;
            log("vente signal véhicule emplacement=" + number);
        }
        if (events & ended) {
            visit.atShop = false;
            if (visit.selling) visit.until = (std::min)(visit.until, now + 3000);
        }
        if (now < nextRead && !events) return false;
        nextRead = now + 200;
        const auto totals = Totals::read();
        const bool first = !visit.measured;
        if (first || !visit.selling || now > visit.until) {
            if (events || first)
                log("vente suivi emplacement=" + number + " véhicules=" + std::to_string(totals.vehicles)
                    + " gains=" + std::to_string(totals.proceeds));
            visit.measured = true;
            if (!visit.selling || now > visit.until) {
                visit.selling = false;
                visit.warned = visit.paidAt = 0;
            }
            visit.before = totals;
            return false;
        }
        if (events || (totals.vehicles != visit.before.vehicles && totals.vehicles != visit.reported)) {
            visit.reported = totals.vehicles;
            log("vente emplacement=" + number + " compteurs=" + std::to_string(visit.before.vehicles)
                + "/" + std::to_string(totals.vehicles) + " gains=" + std::to_string(visit.before.proceeds)
                + "/" + std::to_string(totals.proceeds));
        }
        if (!visit.confirmed(totals, now)) return false;
        const auto model = visit.model;
        reset();
        if (!store.update(i, Car{})) {
            tell(t(T::ClearError));
            return false;
        }
        copies.retire(i, model);
        copies.forget(i);
        log("vente confirmée emplacement=" + number + " modèle=" + hex(model));
        tell(fmt(T::Sold, number));
        return true;
    }
};
} // namespace gl::shops
