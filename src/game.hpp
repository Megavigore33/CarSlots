#pragma once
#include "storage.hpp"
#include "strings.hpp"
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
            tell(fmt(T::Synced, std::to_string(slot + 1)));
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
// On ne reconstitue jamais un lien à partir du type de voiture ou de sa proximité.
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
    };
    std::array<Link, capacity> links{};
    uint32_t serial = 0;
    int returning = -1;
    uint64_t until = 0;
    std::vector<uint32_t> parts;
    static std::string tag(const Link& link) { return "#" + std::to_string(link.id); }
public:
    Workshop workshop;
    uint32_t id(int slot) const {
        const auto& link = links.at(slot);
        return link.watchUntil ? 0 : link.id;
    }
    bool pending() const { return returning >= 0; }
    void forget(int slot) {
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
    void record(int slot, Vehicle v, const Car& car) {
        auto current = detach(v);
        forget(slot);
        if (!current.id || current.model != car.model) current = {v, car.model, ++serial};
        current.watchUntil = 0;
        current.recalledBy = {};
        current.retried = false;
        links[slot] = current;
        workshop.bind(slot, v, car.model, car.parts);
        log("véhicule enregistré sorti " + tag(current) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b));
    }
    uint32_t refresh(int slot) {
        auto& link = links.at(slot);
        if (link.watchUntil) return 0;
        if (link.id && !game::matches(link.entity, link.model)) forget(slot);
        return link.id;
    }
    void track(int slot, Vehicle v, uint64_t model, uint64_t created, Vector3 place) {
        detach(v);
        workshop.forget(slot);
        auto& link = links.at(slot);
        link = {v, model, ++serial, GetTickCount64() + 1500, 0, {created + 1000, created + 4000, place}};
        log("copie " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b));
    }
    void recall(int slot, uint32_t expected, Store& store, bool retry = false) {
        if (pending() || !expected || refresh(slot) != expected)
            return tell(t(T::Gone));
        auto& link = links[slot];
        const auto v = link.entity;
        const auto p = PLAYER::PLAYER_PED_ID();
        if (!game::available(p)) return tell(t(T::Unavailable));
        const bool aboard = PED::GET_VEHICLE_PED_IS_USING(p, FALSE) == v;
        const bool driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1).valid();
        const int passengers = VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v);
        const bool seatFree = VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1) != FALSE;
        if (aboard || driver || passengers != 0 || !seatFree) {
            log("rappel refusé " + tag(link) + " joueur=" + std::to_string(aboard)
                + " conducteur=" + std::to_string(driver) + " passagers=" + std::to_string(passengers)
                + " siège libre=" + std::to_string(seatFree));
            return tell(fmt(T::Occupants, tag(link)));
        }
        const float speed = ENTITY::GET_ENTITY_SPEED(v);
        const int interior = INTERIOR::GET_INTERIOR_FROM_ENTITY(v);
        const bool attached = ENTITY::IS_ENTITY_ATTACHED(v) != FALSE;
        const bool visible = ENTITY::IS_ENTITY_VISIBLE(v) != FALSE;
        if (!std::isfinite(speed) || std::abs(speed) > 0.5f || attached || interior > 0 || !visible) {
            log("rappel refusé " + tag(link) + " vitesse=" + std::to_string(speed)
                + " attache=" + std::to_string(attached) + " intérieur=" + std::to_string(interior)
                + " visible=" + std::to_string(visible));
            return tell(t(T::Park));
        }

        if (!workshop.beforeRecall(v, store, retry))
            return tell(t(T::RecallError));

        // DELETE_VEHICLE efface la référence passée en paramètre, pas forcément
        // le véhicule tout de suite. Conserver l'original pour vérifier la disparition.
        returning = slot;
        link.retried = retry;
        link.recalledBy = p;
        until = GetTickCount64() + 1300;
        alignas(16) Vehicle target = v;
        log("rappel " + tag(link) + " emplacement=" + std::to_string(slot + 1)
            + " référence=" + hex(v.a) + "/" + hex(v.b) + (retry ? " (seconde tentative)" : ""));
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
        VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&target));
    }

    void tick(uint64_t now, Store& store) {
        if (pending()) {
            auto& link = links[returning];
            if (!ENTITY::DOES_ENTITY_EXIST(link.entity)) {
                if (link.retried) {
                    log("second rappel confirmé " + tag(link));
                } else {
                    // La fiche est disponible immédiatement. Pendant 30 s, garder
                    // la référence exacte, sans relancer la pose ou les traceurs.
                    link.watchUntil = now + 30000;
                    link.checkAt = 0;
                    link.landing = {};
                    tell(fmt(T::Returned, tag(link)));
                }
                returning = -1;
            } else if (now >= until) {
                link.watchUntil = 0;
                tell(fmt(T::Timeout, tag(link)));
                returning = -1;
            }
        }
        for (int i = 0; i < capacity; ++i) {
            auto& link = links[i];
            if (i == returning) continue;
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
                    tell(fmt(T::Timeout, tag(link)));
                } else if (PLAYER::PLAYER_PED_ID() == link.recalledBy) {
                    recall(i, link.id, store, true);
                    if (pending()) link.watchUntil = expiry;
                }
                continue;
            }
            const bool wake = link.landing.due && now >= link.landing.due;
            const bool check = link.checkAt && now >= link.checkAt;
            if ((!wake && !check) || !refresh(i)) continue;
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
                if (!ok) tell(fmt(T::CheckTracker, tag(link)));
                else if (detected) tell(fmt(T::Tracker, tag(link)));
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
    void start(int slot, const Car& saved) {
        if (busy() || !saved.model) return;
        caller = PLAYER::PLAYER_PED_ID();
        if (!game::onFoot(caller)) return tell(t(T::Foot));
        if (getHookFeature("spawnVehicle") != 1 || !game::vehicleModel(saved.model))
            return tell(t(T::WrongModel));
        if (copies.pending() || copies.refresh(slot)) return tell(t(T::Already));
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
            copies.track(index, copy, car.model, created, place);
            game::prepare(copy);
            const bool ok = game::readParts(copy, current);
            game::strip(copy, current, ok);
            if (car.parts.empty()) {
                if (ok) copies.workshop.bind(index, copy, car.model, current);
                return stop(fmt(T::Bare, "#" + std::to_string(copies.id(index))));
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
        stop(fmt(T::Delivered, "#" + std::to_string(copies.id(index)),
                 std::to_string(count) + "/" + std::to_string(car.parts.size())));
    }
};
} // namespace gl
