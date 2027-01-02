#pragma once
#include "storage.hpp"
#include "photos.hpp"
#include "strings.hpp"
#include "restore.hpp"
#include <memory>
#include "names.hpp"
#include <natives.h>
#include <cmath>
#include <iterator>
#include <utility>

namespace gl {
inline void log(const std::string& msg) { logLine(("[GarageLibre] " + msg).c_str()); }
inline void tell(const std::string& msg) {
    log(msg);
    showNotification(("Car Slots  /  " + msg).c_str());
}
namespace game {
// Les signatures générées du SDK 0.13 tronquent certaines clés de modèle à 32 bits.
inline uint64_t model(Entity e) { return vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e); }
inline bool vehicleModel(uint64_t k) { return k && vh::invoke<bool>(0xD21824F5CAB09D98ull, k); }
inline void request(uint64_t k) { vh::invoke<void>(0x9DB903CF05D701C5ull, k, FALSE); }
inline bool loaded(uint64_t k) { return vh::invoke<bool>(0x622A2E49ED7C4747ull, k); }
inline void release(uint64_t k) { vh::invoke<void>(0xD742B065B5269106ull, k); }

inline bool alive(Entity e) {
    return e.valid() && ENTITY::DOES_ENTITY_EXIST(e) && !ENTITY::IS_ENTITY_DEAD(e);
}
inline bool available(Ped p) {
    return alive(p) && !CAM::IS_SCREEN_FADED_OUT();
}
inline bool onFoot(Ped p) {
    return available(p) && !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)
        && !PED::GET_VEHICLE_PED_IS_USING(p, FALSE).valid()
        && !ENTITY::IS_ENTITY_IN_WATER(p) && !ENTITY::IS_ENTITY_IN_AIR(p);
}

inline bool readParts(Vehicle car, std::vector<uint32_t>& parts) {
    parts.resize(maxParts);
    const int count = getVehicleParts(car, parts.data(), maxParts);
    if (count < 0 || count > maxParts) { parts.clear(); return false; }
    parts.resize(count);
    std::erase(parts, uint32_t(0));
    return true;
}

inline bool capture(Car& car, Vehicle& source) {
    const auto p = PLAYER::PLAYER_PED_ID();
    if (!available(p) || !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) {
        tell(t(T::Wheel));
        return false;
    }
    const auto v = PED::GET_VEHICLE_PED_IS_USING(p, FALSE);
    if (!alive(v) || !ENTITY::IS_ENTITY_A_VEHICLE(v) ||
        VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) != p) {
        tell(t(T::Driver));
        return false;
    }
    const float speed = ENTITY::GET_ENTITY_SPEED(v);
    if (!std::isfinite(speed) || std::abs(speed) > 1.0f) {
        tell(t(T::Stop));
        return false;
    }
    car.model = model(v);
    if (!vehicleModel(car.model)) {
        tell(t(T::Unknown));
        return false;
    }
    if (!readParts(v, car.parts)) {
        tell(t(T::Unreadable));
        return false;
    }
    source = v;
    return true;
}

inline bool sane(Vector3 pos) {
    return std::abs(pos.x) < 100000.f && std::abs(pos.y) < 100000.f && std::abs(pos.z) < 4000.f
        && (pos.x || pos.y || pos.z);
}

// Trois petits volumes le long de la carrosserie au lieu d'une sphère de
// 3,2 m de rayon qui englobait le sol, les trottoirs et la file voisine.
inline bool clearAt(Ped p, Vector3 road, float heading, float grade) {
    // Garder les sondes à la même hauteur même si la livraison est plus basse.
    // Sinon la sphère de 1,15 m peut rencontrer la chaussée elle-même.
    for (float along : {0.f, 1.5f, -1.5f}) {
        const Vector3 test{road.x - along * std::sin(heading),
                           road.y + along * std::cos(heading),
                           road.z + 1.47f + along * grade};
        if (MISC::IS_POSITION_OCCUPIED(test, 1.15f, FALSE, TRUE, TRUE, TRUE, FALSE, p, FALSE))
            return false;
    }
    return true;
}

inline bool findPlace(Ped p, Vector3& place, float& heading) {
    const Vector3 origin = ENTITY::GET_ENTITY_COORDS(p, FALSE);
    heading = ENTITY::GET_ENTITY_HEADING(p);
    if (!sane(origin) || !std::isfinite(heading)) return false;
    constexpr Vector3 points[] = {
        {0, 8, 0}, {0, 12, 0}, {3.8f, 8, 0}, {-3.8f, 8, 0},
        {0, 16, 0}, {4, 13, 0}, {-4, 13, 0}, {7, 3, 0}, {-7, 3, 0},
        {0, -8, 0}, {4, -10, 0}, {-4, -10, 0}, {0, -14, 0}
    };
    std::optional<Vector3> fallback;
    int occupied = 0, levels = 0, missed = 0;
    constexpr float lift = 1.10f;
    const float base = origin.z - 1.f;
    for (const Vector3 delta : points) {
        const auto candidate = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, delta);
        const float d = std::hypot(origin.x - candidate.x, origin.y - candidate.y);
        if (!sane(candidate) || d < 6.f || d > 17.f) continue;
        const float tolerance = std::min(7.f, 2.f + 0.38f * d);
        Vector3 probe{candidate.x, candidate.y, origin.z + tolerance + 1.f};
        alignas(16) float ground[4]{}, normal[4]{};
        auto measure = [&] {
            return MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(probe, reinterpret_cast<Any>(ground),
                                                              reinterpret_cast<Any>(normal)) && std::isfinite(ground[0]);
        };
        bool known = measure();
        if (!known) { probe.z = 1000.f; known = measure(); }
        if (!known) {
            ++missed;
            if (!fallback && d <= 9.f) {
                if (clearAt(p, {candidate.x, candidate.y, base}, heading, 0.f))
                    fallback = Vector3{candidate.x, candidate.y, base + lift};
            }
            continue;
        }
        if (std::abs(ground[0] - base) > tolerance) { ++levels; continue; }
        float grade = 0;
        if (std::isfinite(normal[0]) && std::isfinite(normal[1]) && normal[2] > 0.5f)
            grade = std::clamp((normal[0] * std::sin(heading) - normal[1] * std::cos(heading))
                               / normal[2], -0.55f, 0.55f);
        if (!clearAt(p, {candidate.x, candidate.y, ground[0]}, heading, grade)) { ++occupied; continue; }
        // Garder un peu de marge pour les roues du côté amont.
        const float height = lift + std::min(0.45f, 1.25f * std::abs(grade));
        place = {candidate.x, candidate.y, ground[0] + height};
        log("placement distance=" + std::to_string(d) + " dénivelé=" + std::to_string(ground[0] - base)
            + " hauteur=" + std::to_string(height) + " m");
        return true;
    }
    // Ne jamais passer outre un obstacle ou une différence d'étage mesurée.
    if (fallback && !levels && !occupied) {
        place = *fallback;
        log("placement de secours à hauteur du joueur + 0,10 m (sol non renseigné)");
        return true;
    }
    log("placement refusé, occupés=" + std::to_string(occupied) + " hors niveau="
        + std::to_string(levels) + " sol absent=" + std::to_string(missed));
    return false;
}

inline void prepare(Vehicle v) {
    ENTITY::SET_ENTITY_VISIBLE(v, TRUE);
    VEHICLE::SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER(v, TRUE);
    VEHICLE::SET_VEHICLE_IS_STOLEN(v, FALSE);
    // Déverrouiller seulement la nouvelle copie, jamais le véhicule capturé.
    VEHICLE::SET_VEHICLE_DOORS_LOCKED(v, 1);
    VEHICLE::_0xE0EF4FFB6A7C23C7(v, FALSE);
    VEHICLE::_0xEF7185CF3B34C7C6(v, FALSE);
}
// Identifiants du catalogue 1.0.2.1, contrôlés avec Kerosene (trackers.cpp).
constexpr uint32_t trackerSlot = 0x8C570222;
constexpr std::array<uint32_t, 5> trackerParts{
    0x8BC8BE8D, 0x3A402C7E, 0xBCD8A25F, 0x6CFDDD3E, 0x2147F71C
};
inline bool tracker(uint32_t id) {
    return id == trackerSlot || std::find(trackerParts.begin(), trackerParts.end(), id) != trackerParts.end();
}

inline bool matches(Vehicle v, uint64_t expected) {
    return alive(v) && ENTITY::IS_ENTITY_A_VEHICLE(v) && model(v) == expected;
}

// Le véhicule peut rester en sommeil jusqu'au premier contact. Ne jamais le
// bloquer volontairement : si le jeu le pose tout seul, on le laisse tranquille.
struct Landing {
    uint64_t due = 0, limit = 0;
    Vector3 origin{};
    bool released = false;

    void tick(Vehicle v, uint64_t now, const std::string& tag) {
        due = 0;
        const float speed = ENTITY::GET_ENTITY_SPEED(v);
        if (!std::isfinite(speed) || std::abs(speed) > 0.05f || ENTITY::IS_ENTITY_ATTACHED(v)
            || !ENTITY::IS_ENTITY_VISIBLE(v) || INTERIOR::GET_INTERIOR_FROM_ENTITY(v) > 0
            || VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1).valid()
            || VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v) != 0
            || VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(v)) return;
        const auto pos = ENTITY::GET_ENTITY_COORDS(v, FALSE);
        if (!sane(pos) || std::hypot(pos.x - origin.x, pos.y - origin.y) > 0.5f) return;
        if (ENTITY::IS_ENTITY_WAITING_FOR_WORLD_COLLISION(v) || !ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(v)) {
            STREAMING::REQUEST_COLLISION_AT_COORD(pos);
            if (now < limit) due = now + 200;
            else log("pose " + tag + " en attente du sol, délai dépassé");
            return;
        }
        // Certains véhicules endormis ne sont pas encore signalés comme en vol.
        // Après le réveil, ne pousser que la copie restée suspendue au même point.
        if (released && (std::abs(pos.z - origin.z) > 0.04f || now > limit)) return;
        ENTITY::FREEZE_ENTITY_POSITION(v, FALSE);
        ENTITY::SET_ENTITY_DYNAMIC(v, TRUE);
        ENTITY::SET_ENTITY_HAS_GRAVITY(v, TRUE);
        PHYSICS::ACTIVATE_PHYSICS(v);
        if (!released) {
            log("réveil physique " + tag);
            released = true;
            origin = pos;
            due = now + 350;
        } else if (ENTITY::IS_ENTITY_IN_AIR(v) || ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(v, FALSE) > 0.12f) {
            ENTITY::SET_ENTITY_VELOCITY(v, {0.f, 0.f, -0.35f});
            log("impulsion de descente " + tag);
        }
    }
};

// Le préréglage d'usine peut réinstaller un traceur, même quand la fiche
// enregistrée n'en contenait pas. Ne jamais substituer un autre préréglage.
inline void strip(Vehicle v, const std::vector<uint32_t>& parts, bool readable, bool retry = false) {
    bool found = false;
    for (auto id : trackerParts) {
        if (readable && std::find(parts.begin(), parts.end(), id) == parts.end()) continue;
        if (retry || !removeVehiclePart(v, id))
            vh::invoke<void>(0xBAF45734DD937C4Eull, v, uint64_t(id));
        found = true;
    }
    if (found || std::find(parts.begin(), parts.end(), trackerSlot) != parts.end())
        vh::invoke<void>(0xBAF45734DD937C4Eull, v, uint64_t(trackerSlot));
}
} // namespace game

#include "parking.hpp"

// Comparer à l'état réellement observé après montage. La livraison peut ajouter
// des pièces de série ou ne pas réussir à remettre toutes les pièces demandées.
class Workshop {
    using Parts = std::vector<uint32_t>;
    struct Binding {
        Vehicle entity{};
        uint64_t model = 0;
        Parts baseline;
    };
    std::array<Binding, capacity> cars{};
    Parts live, sorted, candidate;
    int watching = -1;
    uint64_t next = 0, since = 0;
    bool moved = false;

    void reset() {
        watching = -1;
        candidate.clear();
        moved = false;
    }
    bool read(const Binding& car) {
        if (!game::readParts(car.entity, live) || live.size() >= maxParts) return false;
        std::erase_if(live, game::tracker);
        // Une chute brutale du nombre de pièces peut signaler un chargement partiel.
        if (live.size() * 4 < car.baseline.size() * 3) return false;
        sorted = live;
        std::sort(sorted.begin(), sorted.end());
        return true;
    }
    bool commit(int slot, Store& store) {
        auto& car = cars[slot];
        if (car.model != store[slot].model) return false;
        if (sorted == car.baseline) return true;
        Car updated = store[slot];
        std::erase_if(updated.parts, game::tracker);
        Parts removed;
        std::set_difference(car.baseline.begin(), car.baseline.end(), sorted.begin(), sorted.end(),
                            std::back_inserter(removed));
        for (auto part : removed) {
            auto it = std::find(updated.parts.begin(), updated.parts.end(), part);
            if (it != updated.parts.end()) updated.parts.erase(it);
        }
        // Conserver l'ordre de montage et les doublons utiles (roues, etc.).
        // Ignorer les options d'usine absentes de la fiche et déjà présentes à la livraison.
        for (auto part : live) {
            const auto count = std::count(sorted.begin(), sorted.end(), part);
            if (count > std::count(car.baseline.begin(), car.baseline.end(), part)
                && count > std::count(updated.parts.begin(), updated.parts.end(), part))
                updated.parts.push_back(part);
        }
        if (updated.parts.empty()) return false;
        if (updated != store[slot]) {
            if (!store.update(slot, updated)) return false;
            log("atelier #" + std::to_string(slot + 1) + " pièces=" + std::to_string(updated.parts.size()));
            tell(fmt(T::Synced, std::to_string(store.number(slot))));
        }
        car.baseline = sorted;
        return true;
    }
public:
    void forget(int slot) {
        if (watching == slot) reset();
        cars.at(slot) = {};
    }
    void detach(Vehicle v) {
        for (int i = 0; i < capacity; ++i) if (cars[i].entity == v) forget(i);
    }
    void bind(int slot, Vehicle v, uint64_t model, Parts parts) {
        // Si un même véhicule a servi à créer deux fiches, seule la dernière suit l'atelier.
        detach(v);
        forget(slot);
        if (parts.size() >= maxParts) return;
        std::erase_if(parts, game::tracker);
        std::sort(parts.begin(), parts.end());
        cars[slot] = {v, model, std::move(parts)};
    }
    bool beforeRecall(Vehicle v, Store& store, bool retry = false) {
        for (int i = 0; i < capacity; ++i) {
            const auto& car = cars[i];
            if (car.entity != v) continue;
            if (watching == i) reset();
            // Un retour inattendu peut rétablir les anciennes pièces. Ne jamais
            // réécrire la fiche ni supprimer une voiture différente en arrière-plan.
            if (car.model != store[i].model || !read(car)) return false;
            return retry ? sorted == car.baseline : commit(i, store);
        }
        // Si le montage n'a pas pu être vérifié, aucune base de comparaison fiable.
        // L'utilisateur peut réenregistrer la voiture au volant avant de la rappeler.
        return false;
    }
    void tick(uint64_t now, Store& store) {
        if (now < next || !store.canWrite()) return;
        if (now > next + 1500) reset();
        next = now + 600;
        if (std::none_of(cars.begin(), cars.end(), [](const auto& c) { return c.model != 0; })) return;
        const auto ped = PLAYER::PLAYER_PED_ID();
        if (!game::available(ped) || !PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE, FALSE, FALSE)) return reset();
        const auto v = PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);
        if (!v.valid()) return reset();
        int slot = 0;
        while (slot < capacity && cars[slot].entity != v) ++slot;
        if (slot == capacity) return reset();
        const auto& car = cars[slot];
        if (store[slot].model != car.model || !game::matches(v, car.model)) return forget(slot);
        if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) != ped || INTERIOR::GET_INTERIOR_FROM_ENTITY(v) > 0
            || !ENTITY::IS_ENTITY_VISIBLE(v) || ENTITY::IS_ENTITY_ATTACHED(v) || !read(car)
            || sorted == car.baseline) return reset();
        // Les essayages en magasin ne doivent pas déclencher une écriture.
        if (watching != slot || candidate != sorted) {
            watching = slot;
            candidate = sorted;
            since = now;
            moved = false;
        }
        const auto speed = ENTITY::GET_ENTITY_SPEED(v);
        if (std::isfinite(speed) && std::abs(speed) > 1.0f) moved = true;
        if (!moved || now - since < 2000) return;
        if (!commit(slot, store)) {
            next = now + 15000;
            tell(t(T::SyncError));
        }
        reset();
    }
};

// Les références de script ne sont valides que dans la session courante.
// Une référence reste réservée à sa fiche, même pendant un rangement avec coffre.
class Copies {
    struct Link {
        Vehicle entity{};
        uint64_t model = 0;
        uint32_t id = 0;
        uint64_t checkAt = 0;
        int checks = 0;
        game::Landing landing{};
        uint64_t watchUntil = 0;
        Ped recalledBy{};
        bool retried = false;
        uint64_t gearAt = 0, inspectAt = 0;
        trunk::Kind type = trunk::Kind::other;
        bool enabled = false;
        bool stowed = false, warned = false;
        bool emptyHold = false;
        bool noInventory = false, loadSeen = false;
        uint64_t verifyAt = 0;
        Vector3 stowedAt{};
        uint64_t fastUntil = 0, retryWindow = 0;
        unsigned hides = 0;
        std::optional<trunk::Manifest> cargo;
        std::shared_ptr<trunk::Sync> sync;
    };
    std::vector<Link> links = std::vector<Link>(capacity);
    uint32_t serial = 0;
    int returning = -1;
    uint64_t until = 0;
    std::vector<uint32_t> parts;
    static std::string tag(const Link& link) { return "#" + std::to_string(link.id); }
    void status(T detailed, T simple, const Link& link) const {
        const auto message = fmt(detailed, tag(link));
        if (!debug) log(message);
        tell(debug ? message : t(simple));
    }
    static std::string registrationDetails(const trunk::Registration& state) {
        return " marqueur=" + std::to_string(state.marked) + " inventaire=" + hex(state.inventory)
            + " objet=" + std::to_string(state.item) + " icône personnelle=" + hex(uint32_t(state.personal))
            + " temporaire=" + hex(uint32_t(state.temporary))
            + (state.protectedCar() ? " protégé" : state.transient() ? " temporaire" : " libre");
    }
    static void reportRegistration(int slot, const Link& link, const trunk::Registration& state) {
        log("statut " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(link.entity.a) + "/" + hex(link.entity.b) + registrationDetails(state));
    }
    // Tant que le jeu conserve le véhicule, l'inventaire reste sur son
    // propriétaire réel. Aucune copie de sac ni de transaction de vente.
    static void reveal(Link& link) {
        if (!link.stowed) return;
        const auto v = link.entity;
        link.stowed = false;
        link.emptyHold = false;
        link.noInventory = false;
        if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v)
            || !ENTITY::IS_ENTITY_A_VEHICLE(v) || game::model(v) != link.model) return;
        ENTITY::SET_ENTITY_VISIBLE(v, TRUE);
        ENTITY::SET_ENTITY_COLLISION(v, TRUE, TRUE, FALSE);
        ENTITY::FREEZE_ENTITY_POSITION(v, FALSE);
    }
    static bool conceal(Vehicle v) {
        ENTITY::FREEZE_ENTITY_POSITION(v, TRUE);
        ENTITY::SET_ENTITY_COLLISION(v, FALSE, TRUE, FALSE);
        ENTITY::SET_ENTITY_VISIBLE(v, FALSE);
        return !ENTITY::IS_ENTITY_VISIBLE(v) && ENTITY::GET_ENTITY_COLLISION_DISABLED(v);
    }
    static bool keep(Link& link) {
        const auto v = link.entity;
        if (ENTITY::GET_ENTITY_COLLISION_DISABLED(v) || ENTITY::IS_ENTITY_IN_AIR(v)
            || ENTITY::IS_ENTITY_IN_WATER(v)) return false;
        if (!ENTITY::IS_ENTITY_A_MISSION_ENTITY(v)) ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, FALSE);
        if (!ENTITY::IS_ENTITY_A_MISSION_ENTITY(v)) return false;
        link.stowed = true;
        link.stowedAt = ENTITY::GET_ENTITY_COORDS(v, FALSE);
        if (!conceal(v)) {
            reveal(link);
            return false;
        }
        link.landing = {};
        link.inspectAt = 0;
        const auto now = GetTickCount64();
        link.verifyAt = now + 200;
        link.fastUntil = now + 20000;
        link.retryWindow = 0;
        link.hides = 0;
        return true;
    }
    // Le moteur peut réactiver l'affichage ou les collisions au changement de
    // voiture. Ne toucher qu'à la référence initiale, vide et restée sur place.
    void verifyStored(int slot, uint64_t now, Ped player) {
        auto& link = links[slot];
        const auto v = link.entity;
        if (!game::matches(v, link.model)) return missingStored(slot);
        link.verifyAt = now + (now < link.fastUntil ? 200 : 1000);
        const bool visible = ENTITY::IS_ENTITY_VISIBLE(v) != FALSE;
        const bool collision = !ENTITY::GET_ENTITY_COLLISION_DISABLED(v);
        const char* reason = nullptr;
        if (trunk::official(v)) reason = "véhicule officiel";
        else if (ENTITY::IS_ENTITY_ATTACHED(v)) reason = "véhicule attaché";
        else if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1).valid()) reason = "conducteur";
        else if (VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v) != 0) reason = "passager";
        else if (!visible && !collision) return;
        else if (assignment[slot] != link.id || !ENTITY::IS_ENTITY_A_MISSION_ENTITY(v))
            reason = "suivi perdu";
        else if (PED::GET_VEHICLE_PED_IS_USING(player, FALSE) == v || !VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1))
            reason = "place occupée";
        else {
            const auto here = ENTITY::GET_ENTITY_COORDS(v, FALSE);
            const auto pos = link.stowedAt;
            if (!game::sane(here) || !game::sane(pos) || std::abs(here.z - pos.z) > 1.f
                || std::hypot(here.x - pos.x, here.y - pos.y) > 1.5f
                || !(std::abs(ENTITY::GET_ENTITY_SPEED(v)) <= .5f)) reason = "déplacement";
            else if (link.cargo && trunk::Manifest::read(v, nullptr, &writer) != link.cargo)
                reason = "coffre différent ou non vérifiable";
        }
        const auto details = tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b)
            + " visible=" + std::to_string(visible) + " collisions=" + std::to_string(collision);
        if (!reason) {
            if (!link.retryWindow || now - link.retryWindow >= 10000) {
                link.retryWindow = now;
                link.hides = 0;
            }
            if (link.hides >= 3) reason = "réactivations répétées";
            else if (!conceal(v)) reason = "masquage refusé";
            else {
                ++link.hides;
                link.verifyAt = now + 200;
                link.fastUntil = (std::max)(link.fastUntil, now + 3000);
                log("rangement maintenu " + details + " tentative=" + std::to_string(link.hides));
                return;
            }
        }
        const bool empty = link.emptyHold;
        reveal(link);
        log(std::string(empty ? "rangement temporaire interrompu " : "rangement avec coffre interrompu ")
            + details + " cause=" + reason);
        if (empty) return status(T::Timeout, T::TimeoutShort, link);
        tell(t(T::CargoChanged));
    }
    bool linked(Vehicle v) const {
        return std::any_of(links.begin(), links.end(), [v](const Link& l) { return l.id && l.entity == v; });
    }
    void equipment(Link& link, uint64_t now) {
        link.gearAt = 0;
        if (!trunks.entity || link.type == trunk::Kind::other) return;
        link.gearAt = now + 2000;
        if (trunk::official(link.entity)) return;
        if (!trunks.apply(link.entity, link.model, link.type)) {
            if (!link.warned) log("coffre " + tag(link) + " équipement différé, contrôle="
                + (trunks.issue ? trunks.issue : "accès"));
            link.warned = true;
        } else if (!link.enabled) {
            link.enabled = true;
            log("coffre " + tag(link) + (link.type == trunk::Kind::bike ? " armes" : " équipement")
                + " modèle=" + hex(link.model));
        }
    }
    trunk::Kind vehicleKind(const Link& link) {
        if (catalog && catalog->car(link.model)) return trunk::Kind::car;
        return trunks.classify(link.entity, link.model);
    }
    void startEquipment(Link& link) {
        if (!trunks.entity || !game::matches(link.entity, link.model)) return;
        link.type = vehicleKind(link);
        if (link.type == trunk::Kind::other)
            log("coffre " + tag(link) + " modèle sans catégorie ni agencement=" + hex(link.model));
        equipment(link, GetTickCount64());
    }
    void attachStorage(int slot, bool delivered) {
        auto& link = links[slot];
        if (!persist || !game::matches(link.entity, link.model) || trunk::official(link.entity)) return;
        link.sync = std::make_shared<trunk::Sync>();
        if (!link.sync->open(reports, slot, link.model, delivered, GetTickCount64(), slots)) return;
        if (!delivered) {
            auto cargo = trunk::Manifest::read(link.entity, nullptr, &writer);
            if (cargo && cargo->count) link.loadSeen = true;
            if (cargo && cargo->readable()) link.sync->capture(*cargo, true);
        }
    }
    void missingStored(int slot) {
        const auto& link = links.at(slot);
        const auto number = std::to_string(slot + 1);
        const bool safe = link.emptyHold || savedCargo(slot, true);
        log("exemplaire rangé absent " + tag(link) + " emplacement=" + number
            + " modèle=" + hex(link.model) + (link.emptyHold ? " sans chargement" :
                safe ? " coffre vérifié sur disque" : " coffre non garanti"));
        forget(slot);
        if (!safe) tell(fmt(T::CargoRisk, slots ? std::to_string(slots->number(slot)) : number));
    }
public:
    const Store* slots = nullptr;
    bool debug = false;
    Workshop workshop;
    Parking parking;
    // Dernière attribution de chaque fiche, même si la vente a déjà fait
    // disparaître la voiture avant la publication des statistiques du jeu.
    std::array<uint32_t, capacity> assignment{};
    trunk::Api trunks;
    trunk::Writer writer;
    bool persist = false;
    const Names* catalog = nullptr;
    fs::path reports;
    void retire(int slot, uint64_t oldModel) {
        assignment[slot] = 0;
        parking.clear(slot);
        parking.flush();
        if (!persist || !oldModel) return;
        trunk::Archive file;
        if (!file.open(reports, slot, oldModel) || !file.store({})) {
            log("coffre persistant #" + std::to_string(slot + 1) + " ancienne sauvegarde non réinitialisée");
            tell(t(T::CargoError));
        }
    }
    bool changingCargo(Vehicle v) const {
        for (const auto& link : links)
            if (link.entity == v && link.sync && link.sync->restoring()) return true;
        return false;
    }
    bool savedCargo(int slot, bool verifyDisk = false) const {
        const auto& link = links.at(slot);
        return link.sync && link.cargo && link.sync->covers(slot, link.model, *link.cargo, verifyDisk);
    }
    // Relevé à la demande, pas de parcours des inventaires à chaque image.
    unsigned inspect(int slot, uint32_t expected) {
        if (!expected || refresh(slot) != expected) return 0;
        auto& link = links[slot];
        const char* reason = "non applicable";
        bool unallocated = false;
        auto current = trunk::Manifest::read(link.entity, &reason, &writer, &unallocated);
        link.noInventory = link.type == trunk::Kind::car && unallocated && !link.cargo && !link.loadSeen
            && link.sync && link.sync->emptyArchive();
        if (!current) {
            log("coffre " + tag(link) + " inventaire non vérifié, contrôle=" + reason);
            return 0;
        }
        const auto count = current->count;
        if (count || current->readable()) link.loadSeen = count != 0;
        if (link.sync && current->readable()) link.sync->capture(*current, true);
        const bool same = current == link.cargo;
        const bool written = !same && current->write(reports, slot, link.model, link.cargo);
        log("coffre " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " inventaire=" + hex(uint32_t(current->inventory))
            + (current->storage ? " objets dans le coffre=" : " entrées non classées=") + std::to_string(count)
            + (same ? " inchangé" : written ? " relevé écrit" : " sans fichier"));
        link.cargo = std::move(current);
        return count;
    }
    bool registered(int slot, bool report = false, bool* temporary = nullptr) const {
        const auto& link = links.at(slot);
        if (temporary) *temporary = false;
        if (!id(slot) || !game::matches(link.entity, link.model)) return false;
        const auto state = trunk::registration(link.entity);
        if (temporary) *temporary = state.transient();
        if (report) reportRegistration(slot, link, state);
        return state.protectedCar();
    }
    unsigned observedCount(int slot) const {
        const auto& cargo = links.at(slot).cargo;
        return cargo ? cargo->count : 0;
    }
    bool keepForSession(int slot) const {
        const auto& link = links.at(slot);
        return link.cargo ? link.cargo->count != 0 : link.type == trunk::Kind::car && !link.noInventory;
    }
    bool emptyTrunk(int slot) const {
        const auto& link = links.at(slot);
        return link.noInventory || (link.cargo && link.cargo->readable() && link.cargo->count == 0);
    }
    uint32_t storedId(int slot) const {
        const auto& link = links.at(slot);
        return link.stowed ? link.id : 0;
    }
    bool emptyHold(int slot) const { return storedId(slot) && links[slot].emptyHold; }
    void refreshEmptyHold(int slot) {
        if (emptyHold(slot) && !game::matches(links[slot].entity, links[slot].model)) missingStored(slot);
    }
    void releaseStored() {
        parking.flush();
        for (auto& link : links) {
            if (link.sync && !link.stowed && !link.watchUntil && !link.sync->restoring()
                && !link.sync->stopped() && game::matches(link.entity, link.model)) {
                const auto live = trunk::Manifest::read(link.entity, nullptr, &writer);
                if (live) link.sync->capture(*live, true);
            }
            reveal(link);
        }
    }
    uint32_t id(int slot) const {
        const auto& link = links.at(slot);
        return link.watchUntil || link.stowed ? 0 : link.id;
    }
    bool out(int slot) const { return id(slot) || parking.observed.at(slot); }
    bool pending() const { return returning >= 0; }
    void forget(int slot) {
        parking.dismiss(slot);
        reveal(links.at(slot));
        workshop.forget(slot);
        links.at(slot) = {};
    }
    Link detach(Vehicle v) {
        for (int i = 0; i < capacity; ++i) {
            if (links[i].entity != v) continue;
            const auto old = links[i];
            forget(i);
            return old;
        }
        return {};
    }
    // Appelé uniquement après la validation de la fiche sur disque. Le suivi
    // de l'exemplaire au volant n'implique ni livraison ni retrait de traceur.
    void record(int slot, Vehicle v, const Car& car, uint64_t oldModel = 0) {
        const bool same = links[slot].entity == v && links[slot].model == car.model && !links[slot].watchUntil;
        if (!same) {
            retire(slot, oldModel);
            for (int i = 0; i < capacity; ++i)
                if (i != slot && links[i].entity == v && !links[i].watchUntil) retire(i, links[i].model);
        }
        auto current = detach(v);
        forget(slot);
        if (!current.id || current.model != car.model) current = {v, car.model, ++serial};
        current.watchUntil = 0;
        current.recalledBy = {};
        current.retried = false;
        links[slot] = current;
        assignment[slot] = current.id;
        workshop.bind(slot, v, car.model, car.parts);
        startEquipment(links[slot]);
        if (!same || !links[slot].sync) attachStorage(slot, false);
        parking.remember(slot, v, car.model);
        parking.flush();
        log("véhicule enregistré sorti " + tag(current) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b));
    }
    uint32_t refresh(int slot) {
        auto& link = links.at(slot);
        if (link.watchUntil || link.stowed) return 0;
        if (link.id && !game::matches(link.entity, link.model)) forget(slot);
        return link.id;
    }
    void track(int slot, Vehicle v, uint64_t model, uint64_t created, Vector3 place) {
        detach(v);
        workshop.forget(slot);
        parking.clear(slot);
        parking.flush();
        auto& link = links.at(slot);
        link = {v, model, ++serial, GetTickCount64() + 1500, 0, {created + 1000, created + 4000, place}};
        assignment[slot] = link.id;
        startEquipment(link);
        attachStorage(slot, true);
        log("copie " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b));
    }
    bool parked(int slot, uint32_t expected, bool stored = false, bool* temporary = nullptr) {
        // Le contrôle périodique a pu traiter la disparition depuis l'ouverture de la fiche.
        if (stored && !storedId(slot)) return false;
        if (pending() || !expected || (stored ? storedId(slot) : refresh(slot)) != expected) {
            tell(t(T::Gone));
            return false;
        }
        auto& link = links[slot];
        const auto v = link.entity;
        const auto p = PLAYER::PLAYER_PED_ID();
        if (!game::available(p)) { tell(t(T::Unavailable)); return false; }
        if (stored && !game::matches(v, link.model)) {
            missingStored(slot);
            return false;
        }
        const auto state = trunk::registration(v);
        if (state.protectedCar() || state.transient()) reportRegistration(slot, link, state);
        if (state.protectedCar()) {
            log("véhicule officiel protégé " + tag(link));
            tell(t(T::Official));
            return false;
        }
        if (temporary) *temporary = state.transient();
        const bool aboard = PED::GET_VEHICLE_PED_IS_USING(p, FALSE) == v;
        const bool driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1).valid();
        const int passengers = VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v);
        const bool seatFree = VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1) != FALSE;
        if (aboard || driver || passengers != 0 || !seatFree) {
            log("rappel refusé " + tag(link) + " joueur=" + std::to_string(aboard)
                + " conducteur=" + std::to_string(driver) + " passagers=" + std::to_string(passengers)
                + " siège libre=" + std::to_string(seatFree));
            status(T::Occupants, T::OccupantsShort, link);
            return false;
        }
        const float speed = ENTITY::GET_ENTITY_SPEED(v);
        const int interior = INTERIOR::GET_INTERIOR_FROM_ENTITY(v);
        const bool attached = ENTITY::IS_ENTITY_ATTACHED(v) != FALSE;
        const bool visible = ENTITY::IS_ENTITY_VISIBLE(v) != FALSE;
        if (!std::isfinite(speed) || std::abs(speed) > 0.5f || attached || interior > 0 || (!visible && !stored)) {
            log("rappel refusé " + tag(link) + " vitesse=" + std::to_string(speed)
                + " attache=" + std::to_string(attached) + " intérieur=" + std::to_string(interior)
                + " visible=" + std::to_string(visible));
            tell(t(T::Park));
            return false;
        }
        return true;
    }

    // Déplacer l'exemplaire déjà sorti conserve son inventaire vivant.
    // S'il a disparu, surtout ne pas livrer une copie vide à sa place.
    bool bring(int slot, uint32_t expected, bool stored = false) {
        if (!parked(slot, expected, stored)) return false;
        auto& link = links[slot];
        const auto p = PLAYER::PLAYER_PED_ID();
        if (!game::onFoot(p)) { tell(t(T::Foot)); return false; }
        if (!stored && link.type == trunk::Kind::other && vehicleKind(link) == trunk::Kind::other
            && !(link.cargo && link.cargo->storage)) {
            log("déplacement refusé, catégorie inconnue modèle=" + hex(link.model));
            tell(t(T::WrongModel));
            return false;
        }
        Vector3 pos{};
        float heading = 0;
        if (INTERIOR::GET_INTERIOR_FROM_ENTITY(p) > 0 || !game::findPlace(p, pos, heading)) {
            tell(t(T::Blocked));
            return false;
        }
        if (!stored) inspect(slot, expected);
        if (link.id != expected) { tell(t(T::Gone)); return false; }
        STREAMING::REQUEST_COLLISION_AT_COORD(pos);
        ENTITY::_SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET(link.entity, pos, heading, FALSE, FALSE, 0.f);
        if (stored) {
            const bool empty = link.emptyHold;
            reveal(link);
            startEquipment(link);
            log(std::string(empty ? "sortie temporaire " : "sortie avec coffre ")
                + tag(link) + " emplacement=" + std::to_string(slot + 1));
        }
        const auto now = GetTickCount64();
        link.landing = {now + 1000, now + 4000, pos};
        link.inspectAt = now + 1500;
        log("déplacement " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(link.entity.a) + "/" + hex(link.entity.b));
        return true;
    }

    void recall(int slot, uint32_t expected, Store& store, bool retry = false) {
        bool temporary = false;
        if (!parked(slot, expected, false, &temporary)) return;
        auto& link = links[slot];
        const auto v = link.entity;
        const auto p = PLAYER::PLAYER_PED_ID();
        if (link.sync && link.sync->pending()) return tell(t(T::CargoWait));
        bool unallocated = false;
        const auto observed = trunk::Manifest::read(v, nullptr, &writer, &unallocated);
        // L'absence de composant n'est pas une erreur de lecture. Exiger la
        // même réponse à la sélection puis à la confirmation et vérifier le
        // fichier. Garder malgré tout l'entité, sans supprimer son inventaire.
        if (link.noInventory && (!unallocated || link.loadSeen || !link.sync || !link.sync->emptyArchive())) {
            inspect(slot, expected);
            return tell(t(T::CargoChanged));
        }
        // Si le contenu a changé depuis la confirmation ou la première
        // tentative, ne jamais supprimer la voiture en arrière-plan.
        if ((link.cargo && observed != link.cargo) || ((retry || !link.cargo) && observed && observed->count)) {
            inspect(slot, expected);
            return tell(t(T::CargoChanged));
        }

        if (link.sync && observed && observed->readable() && !link.sync->restoring()
            && !link.sync->stopped() && !link.sync->capture(*observed, true))
            return tell(t(T::CargoError));
        if (!workshop.beforeRecall(v, store, retry))
            return tell(t(T::RecallError));

        // Ne pas passer par DELETE_VEHICLE pour un coffre chargé, y compris
        // si les objets de la berline n'ont pas pu être identifiés.
        // Un véhicule temporaire peut être recréé par le jeu après DELETE.
        // Garder le même exemplaire, y compris quand son coffre est vide.
        const bool cargo = keepForSession(slot);
        if (cargo || temporary || link.noInventory) {
            if ((retry && cargo) || !keep(link)) {
                if (!cargo) {
                    log("rangement temporaire refusé " + tag(link));
                    return status(T::Timeout, T::TimeoutShort, link);
                }
                log("rangement avec coffre refusé " + tag(link));
                return tell(t(T::CargoChanged));
            }
            link.emptyHold = !cargo;
            log(std::string(link.noInventory ? "rangement sans inventaire " :
                temporary ? "rangement temporaire " : "rangement avec coffre ")
                + tag(link) + " emplacement=" + std::to_string(slot + 1)
                + " référence=" + hex(v.a) + "/" + hex(v.b));
            parking.clear(slot);
            parking.flush();
            if (link.emptyHold) return status(T::Returned, T::ReturnedShort, link);
            return tell(t(savedCargo(slot) ? T::CargoSaved : T::Session));
        }

        // DELETE_VEHICLE efface la référence passée en paramètre, pas forcément
        // le véhicule tout de suite. Conserver l'original pour vérifier la disparition.
        returning = slot;
        link.retried = retry;
        link.recalledBy = p;
        link.inspectAt = 0;
        until = GetTickCount64() + 1300;
        alignas(16) Vehicle target = v;
        log("rappel " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b) + (retry ? " (seconde tentative)" : ""));
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
        VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&target));
    }

    int activeSlot(Vehicle v) const {
        if (v.valid()) for (int i = 0; i < capacity; ++i)
            if (id(i) && links[i].entity == v && returning != i) return i;
        return -1;
    }
    void scanParking(uint64_t now, const Store& store, bool force = false, bool browsing = false) {
        if (!parking.list || (!force && now < parking.due) || pending() || !store.canWrite()) return;
        parking.due = now + 1100;
        const auto player = PLAYER::PLAYER_PED_ID();
        if (!game::available(player)) { parking.suspend(); return; }
        const auto origin = ENTITY::GET_ENTITY_COORDS(player, FALSE);
        if (!game::sane(origin)) { parking.suspend(); return; }
        const bool loading = parking.loading(now);
        bool search = false;
        std::array<uint64_t, capacity> targets{};
        std::array<bool, capacity> recover{};
        for (int i = 0; i < capacity; ++i) {
            if (!store[i].model || links[i].stowed || links[i].watchUntil) continue;
            if (refresh(i)) {
                parking.remember(i, links[i].entity, links[i].model);
                continue;
            }
            const auto& s = parking.spots[i];
            const bool checking = parking.candidate[i].valid();
            // Le rangement d'une autre livraison peut avoir effacé le repère
            // d'une partie plus ancienne. Rechercher aussi au chargement.
            recover[i] = (loading || force || browsing || (checking && parking.basis[i] == Parking::Match::nearby))
                && store[i].parts.size() >= 64 && Parking::uniqueModel(i, store);
            if (recover[i] || (s.model == store[i].model && (force || checking || s.nearSpot(origin, 250.f, 120.f)))) {
                targets[i] = store[i].model;
                search = true;
            }
        }
        parking.flush();
        if (!search || !parking.list) { parking.dismissAll(); return; }
        std::vector<Vehicle> vehicles(1024);
        const int count = parking.list(1, vehicles.data(), int(vehicles.size()));
        if (count <= 0 || count >= int(vehicles.size())) {
            if (force) log("stationnement liste indisponible, véhicules=" + std::to_string(count));
            parking.dismissAll();
            return;
        }
        int examined = 0;
        std::array<Vehicle, capacity> found{};
        std::array<bool, capacity> ambiguous{};
        std::array<uint64_t, capacity> plates{};
        std::array<uint32_t, capacity> stamps{};
        std::array<Parking::Match, capacity> matches{};
        for (int j = 0; j < count; ++j) {
            const auto v = vehicles[j];
            if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v)) continue;
            const auto model = game::model(v);
            if (!model || std::find(targets.begin(), targets.end(), model) == targets.end()) continue;
            if (v == photos::prop || linked(v) || !game::matches(v, model)
                || !ENTITY::IS_ENTITY_VISIBLE(v) || ENTITY::IS_ENTITY_ATTACHED(v)
                || ENTITY::IS_ENTITY_IN_AIR(v)) continue;
            const auto driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1);
            if (driver.valid() && driver != player) continue;
            const bool stopped = std::abs(ENTITY::GET_ENTITY_SPEED(v)) < .5f;
            if (!stopped && driver != player) continue;
            const auto pos = ENTITY::GET_ENTITY_COORDS(v, FALSE);
            if (!game::sane(pos)) continue;
            const auto distance = std::hypot(pos.x - origin.x, pos.y - origin.y);
            const bool nearby = distance <= 60.f;
            if (nearby) ++examined;
            const auto state = trunk::registration(v);
            const bool protectedCar = state.protectedCar();
            const auto plate = parking.number(v);
            int owner = -1;
            for (int i = 0; i < capacity; ++i) {
                const auto& s = parking.spots[i];
                if (targets[i] != model) continue;
                const bool observed = parking.observed[i] && parking.candidate[i] == v;
                if (!stopped && !observed) continue;
                const bool anchored = s.model == model;
                if (!nearby && !(anchored && s.nearSpot(pos, 14.f, 3.f))) continue;
                if (protectedCar && force)
                    log("stationnement sous contrôle du jeu emplacement=" + std::to_string(i + 1)
                        + " distance=" + std::to_string(distance) + registrationDetails(state));
                auto match = anchored ? parking.match(i, pos, plate, v, store) : Parking::Match::none;
                // Si le joueur repart, ne suivre que l'exemplaire déjà reconnu,
                // avec la même plaque et la même empreinte complète.
                const bool driving = observed && driver == player && plate == parking.candidatePlate[i];
                if (driving) match = parking.basis[i];
                std::vector<uint32_t> live;
                // Ne pas contourner un échec de plaque ou d'étage autour
                // d'une place connue. La voiture doit être inoccupée.
                if (match == Parking::Match::none && recover[i] && distance <= (protectedCar ? 30.f : 12.f)
                    && std::abs(pos.z - origin.z) <= 2.5f && !driver.valid()
                    && (!anchored || std::hypot(pos.x - s.pos().x, pos.y - s.pos().y) > 14.f)
                    && !VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v)
                    && (protectedCar || VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1))) {
                    if (!game::readParts(v, live) || live.size() >= maxParts || !Parking::sameBuild(store[i], live, 64)) {
                        if (force) log("stationnement configuration différente emplacement=" + std::to_string(i + 1)
                            + " fiche=" + std::to_string(store[i].parts.size()) + " véhicule=" + std::to_string(live.size()));
                        continue;
                    }
                    stamps[i] = Parking::fingerprint(live);
                    match = Parking::Match::nearby;
                }
                if (match == Parking::Match::none) {
                    if (!anchored) continue;
                    parking.diagnostic(i, now, !s.nearSpot(pos, 2.5f, 1.8f) ? "position ou étage"
                        : !plate ? "plaque absente et pièces non confirmées"
                        : "plaque, pièces ou modèle en double");
                    continue;
                }
                if (protectedCar || observed) {
                    if (!Parking::uniqueModel(i, store) || (!observed && driver.valid())
                        || VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v) != 0) continue;
                    if (live.empty() && (!game::readParts(v, live) || live.size() >= maxParts)) continue;
                    stamps[i] = Parking::fingerprint(live);
                    if (!stamps[i] || (driving && stamps[i] != parking.candidateParts[i])
                        || (!Parking::sameBuild(store[i], live, 64)
                            && !(match == Parking::Match::plate && s.parts == stamps[i]))) {
                        parking.diagnostic(i, now, "configuration du véhicule protégé différente");
                        continue;
                    }
                }
                if (match == Parking::Match::nearby && persist && !protectedCar) {
                    // Aucun transfert de butin à partir d'une simple correspondance de pièces.
                    trunk::Archive file;
                    if (!file.open(reports, i, model) || !file.saved.empty()) {
                        parking.diagnostic(i, now, "coffre non vide ou illisible sans repère fiable");
                        continue;
                    }
                }
                if (owner >= 0) ambiguous[owner] = ambiguous[i] = true;
                if (found[i].valid() && found[i] != v) ambiguous[i] = true;
                found[i] = v;
                plates[i] = plate;
                matches[i] = match;
                owner = i;
            }
        }
        if (force) log("stationnement recherche, véhicules=" + std::to_string(count)
            + " modèles garés à proximité=" + std::to_string(examined));
        for (int i = 0; i < capacity; ++i) {
            const auto v = found[i];
            if (ambiguous[i]) parking.diagnostic(i, now, "plusieurs correspondances");
            if (links[i].id || ambiguous[i] || !v.valid()) { parking.dismiss(i); continue; }
            if (!parking.confirm(i, v, plates[i], matches[i], now, stamps[i])) continue;
            std::vector<uint32_t> liveParts;
            if (!game::matches(v, store[i].model) || !game::readParts(v, liveParts)
                || liveParts.empty() || linked(v) || (stamps[i] && stamps[i] != Parking::fingerprint(liveParts))) {
                parking.dismiss(i);
                parking.diagnostic(i, now, "véhicule ou pièces indisponibles");
                continue;
            }
            const auto state = trunk::registration(v);
            if (state.protectedCar()) {
                if (!stamps[i]) { parking.dismiss(i); continue; }
                if (!parking.observed[i])
                    log("stationnement détecté en lecture seule emplacement=" + std::to_string(i + 1)
                        + " modèle=" + hex(store[i].model) + " pièces=" + std::to_string(liveParts.size())
                        + registrationDetails(state));
                parking.observed[i] = true;
                continue;
            }
            if (parking.observed[i])
                log("stationnement libéré par le jeu emplacement=" + std::to_string(i + 1) + registrationDetails(state));
            auto& link = links[i];
            link = {v, store[i].model, ++serial};
            assignment[i] = link.id;
            parking.dismiss(i);
            workshop.bind(i, v, link.model, std::move(liveParts));
            startEquipment(link);
            const bool recovered = matches[i] == Parking::Match::nearby;
            attachStorage(i, !recovered);
            if (recovered) {
                // Ne pas réutiliser la plaque d'une livraison plus récente
                // si celle de la voiture retrouvée est encore indisponible.
                parking.clear(i);
                parking.remember(i, v, link.model);
            }
            log("stationnement retrouvé " + tag(link) + " emplacement=" + std::to_string(i + 1)
                + " modèle=" + hex(link.model) + " par=" +
                (recovered ? "configuration complète à proximité" :
                    matches[i] == Parking::Match::plate ? "plaque" : matches[i] == Parking::Match::parts
                    ? "pièces et place" : matches[i] == Parking::Match::newPlate
                    ? "plaque changée, place et pièces vérifiées" : "plaque et pièces, position différente"));
        }
        parking.flush();
    }
    void tick(uint64_t now, Store& store) {
        if (pending()) {
            auto& link = links[returning];
            if (!ENTITY::DOES_ENTITY_EXIST(link.entity)) {
                parking.clear(returning);
                parking.flush();
                if (link.retried) {
                    log("second rappel confirmé " + tag(link));
                } else {
                    // La fiche est disponible immédiatement. Pendant 30 s, garder
                    // la référence exacte, sans relancer la pose ou les traceurs.
                    link.watchUntil = now + 30000;
                    link.checkAt = 0;
                    link.landing = {};
                    status(T::Returned, T::ReturnedShort, link);
                }
                returning = -1;
            } else if (now >= until) {
                link.watchUntil = 0;
                status(T::Timeout, T::TimeoutShort, link);
                returning = -1;
            }
        }
        for (int i = 0; i < capacity; ++i) {
            auto& link = links[i];
            if (i == returning) continue;
            if (link.stowed) {
                if (now < link.verifyAt) continue;
                const auto player = PLAYER::PLAYER_PED_ID();
                if (game::available(player)) verifyStored(i, now, player);
                continue;
            }
            if (link.watchUntil) {
                if (now >= link.watchUntil) { forget(i); continue; }
                if (pending() || !ENTITY::DOES_ENTITY_EXIST(link.entity)) continue;
                const auto expiry = std::exchange(link.watchUntil, uint64_t{});
                if (!refresh(i)) continue;
                log("réapparition " + tag(link) + " emplacement=" + std::to_string(i + 1)
                    + " référence=" + hex(link.entity.a) + "/" + hex(link.entity.b));
                // En cas de changement de personnage ou de refus, la voiture
                // redevient simplement « Sorti » et reste rappelable à la main.
                if (link.retried) {
                    status(T::Timeout, T::TimeoutShort, link);
                } else if (PLAYER::PLAYER_PED_ID() == link.recalledBy) {
                    recall(i, link.id, store, true);
                    if (pending()) link.watchUntil = expiry;
                }
                continue;
            }
            const bool gear = link.gearAt && now >= link.gearAt;
            const bool sync = link.sync && !link.sync->stopped() && now >= link.sync->due;
            const bool inspectNow = link.inspectAt && now >= link.inspectAt;
            const bool wake = link.landing.due && now >= link.landing.due;
            const bool check = link.checkAt && now >= link.checkAt;
            if ((!wake && !check && !gear && !inspectNow && !sync) || !refresh(i)) continue;
            if (sync && game::available(PLAYER::PLAYER_PED_ID())) {
                const char* reason = "véhicule protégé";
                const auto reading = trunk::Manifest::read(link.entity, &reason, &writer);
                if (reading && (reading->count || reading->readable())) link.loadSeen = reading->count != 0;
                link.sync->tick(now, link.entity, reading, reason, writer);
            }
            if (gear) equipment(link, now);
            if (inspectNow) {
                link.inspectAt = 0;
                const auto pos = ENTITY::GET_ENTITY_COORDS(link.entity, FALSE);
                if (!game::sane(pos) || std::hypot(pos.x - link.landing.origin.x, pos.y - link.landing.origin.y) > 4.f)
                    log("déplacement non confirmé " + tag(link));
                inspect(i, link.id);
                if (!link.id) continue;
            }
            if ((wake || check) && trunk::official(link.entity)) {
                link.checkAt = link.landing.due = 0;
                continue;
            }
            if (wake) link.landing.tick(link.entity, now, tag(link));
            if (!check) continue;
            const bool ok = game::readParts(link.entity, parts);
            const bool detected = ok && std::any_of(parts.begin(), parts.end(), game::tracker);
            if (link.checks < 2 && (detected || !ok)) {
                log("nouveau retrait des traceurs " + tag(link));
                game::strip(link.entity, parts, ok, link.checks == 1);
            }
            ++link.checks;
            if (link.checks == 1) link.checkAt = now + 3500;
            else if (link.checks == 2 && (detected || !ok)) link.checkAt = now + 400;
            else {
                link.checkAt = 0;
                if (!ok) status(T::CheckTracker, T::CheckTrackerShort, link);
                else if (detected) status(T::Tracker, T::TrackerShort, link);
                else log("copie " + tag(link) + " sans traceur connu au dernier contrôle");
            }
        }
    }
};

class Delivery {
    enum class Phase { idle, loading, settling, fitting, checking };
    Phase phase = Phase::idle;
    int index = 0;
    Car car;
    Ped caller{};
    Vehicle copy{};
    Vector3 place{};
    uint64_t created = 0;
    uint64_t deadline = 0, next = 0;
    size_t cursor = 0;
    std::vector<uint32_t> current;

    void stop(const std::string& why) {
        cancel();
        tell(why);
    }
    bool present(uint32_t part) const {
        return std::find(current.begin(), current.end(), part) != current.end();
    }
public:
    Copies copies;
    bool busy() const { return phase != Phase::idle; }
    void cancel() {
        if (phase == Phase::loading) game::release(car.model);
        phase = Phase::idle;
    }
    bool request(int slot, const Car& saved) {
        if (busy() || !saved.model) return false;
        copies.refreshEmptyHold(slot);
        if (auto stored = copies.storedId(slot)) return copies.bring(slot, stored, true);
        start(slot, saved);
        return busy();
    }
    void start(int slot, const Car& saved) {
        if (busy() || !saved.model) return;
        caller = PLAYER::PLAYER_PED_ID();
        if (!game::onFoot(caller)) return tell(t(T::Foot));
        if (getHookFeature("spawnVehicle") != 1 || !game::vehicleModel(saved.model))
            return tell(t(T::WrongModel));
        if (copies.pending() || copies.storedId(slot) || copies.refresh(slot) || copies.parking.candidate[slot].valid())
            return tell(t(T::Already));
        index = slot;
        car = saved;
        const auto removed = std::erase_if(car.parts, game::tracker);
        if (removed) log("traceurs ignorés dans la fiche=" + std::to_string(removed));
        copy = {};
        cursor = 0;
        next = GetTickCount64() + 50;
        deadline = next + 8000;
        phase = Phase::loading;
        game::request(car.model);
        log("appel #" + std::to_string(index + 1) + " modèle=" + hex(car.model));
    }

    // spawnVehicle peut rendre la main au jeu pendant plusieurs images. Aucun
    // nouvel appel en cas de réponse tardive, et aucun retrait du stockage.
    void tick() {
        if (!busy()) return;
        const auto now = GetTickCount64();
        if (PLAYER::PLAYER_PED_ID() != caller || !game::available(caller))
            return stop(t(T::Switched));
        if (phase == Phase::loading) {
            if (!game::onFoot(caller)) return stop(t(T::Stay));
            if (copies.refresh(index)) return stop(t(T::Already));
            if (!game::loaded(car.model)) {
                if (now >= deadline) return stop(t(T::Slow));
                if (now >= next) { game::request(car.model); next = now + 100; }
                return;
            }
            float angle = 0;
            if (!game::findPlace(caller, place, angle))
                return stop(t(T::Blocked));
            STREAMING::REQUEST_COLLISION_AT_COORD(place);
            const bool ok = spawnVehicle(car.model, place, angle, &copy) != FALSE;
            created = GetTickCount64();
            game::release(car.model);
            phase = Phase::settling;
            deadline = created + 1800;
            if (!ok || !copy.valid()) return stop(t(T::Denied));
            // Une référence réutilisée par une nouvelle livraison ne doit
            // jamais déclencher le second rappel de la précédente.
            copies.detach(copy);
            return;
        }
        if (!game::matches(copy, car.model)) {
            if (phase == Phase::settling && now < deadline) return;
            return stop(t(T::Lost));
        }
        if (phase == Phase::settling) {
            if (trunk::official(copy)) return stop(t(T::Official));
            game::prepare(copy);
            copies.track(index, copy, car.model, created, place);
            const bool ok = game::readParts(copy, current);
            game::strip(copy, current, ok);
            if (car.parts.empty()) {
                if (ok) copies.workshop.bind(index, copy, car.model, current);
                const auto detail = fmt(T::Bare, "#" + std::to_string(copies.id(index)));
                if (!copies.debug) log(detail);
                return stop(copies.debug ? detail : t(T::BareShort));
            }
            if (!ok) return stop(t(T::NoParts));
            phase = Phase::fitting;
            return;
        }
        if (phase == Phase::fitting) {
            // Les ajouts remplacent la pièce de leur catégorie. Conserver les
            // pièces d'usine inconnues de la copie pour éviter un démontage à tort.
            int budget = 6;
            while (cursor < car.parts.size() && budget > 0) {
                const auto part = car.parts[cursor++];
                if (!present(part)) {
                    addVehiclePart(copy, part);
                    --budget;
                }
            }
            if (cursor == car.parts.size()) phase = Phase::checking;
            return;
        }
        const bool ok = game::readParts(copy, current);
        game::strip(copy, current, ok);
        if (!ok) return stop(t(T::NoParts));
        if (!current.empty()) copies.workshop.bind(index, copy, car.model, current);
        auto count = std::count_if(car.parts.begin(), car.parts.end(), [&](auto id){return present(id);});
        if (size_t(count) != car.parts.size()) {
            std::string missing;
            for (auto part : car.parts) if (!present(part)) missing += " " + hex(part);
            log("pièces absentes" + missing);
        }
        log("contrôle #" + std::to_string(index + 1) + " présentes=" + std::to_string(count)
            + "/" + std::to_string(car.parts.size()) + " total=" + std::to_string(current.size()));
        const auto detail = fmt(T::Delivered, "#" + std::to_string(copies.id(index)),
                                std::to_string(count) + "/" + std::to_string(car.parts.size()));
        if (!copies.debug) log(detail);
        stop(copies.debug ? detail : t(size_t(count) == car.parts.size() ? T::DeliveredShort : T::Partial));
    }
};
} // namespace gl
