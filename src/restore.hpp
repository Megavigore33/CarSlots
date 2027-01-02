#pragma once
#include "cargo.hpp"
#include "strings.hpp"

namespace gl::trunk {
// Une livraison neuve peut restaurer son fichier une seule fois. Après
// vérification, le coffre vivant fait foi, y compris après retrait ou vente.
class Sync {
    Archive file;
    const Store* slots = nullptr;
    enum class Mode { observe, restore, stopped } mode = Mode::observe;
    uint64_t started = 0, deadline = 0;
    std::optional<Contents> candidate;
    Contents confirmed, expected;
    int inventory = -1, candidateInventory = -1;
    Guid root{};
    bool waiting = false, requested = false;

    void report(const std::string& message) const {
        logLine(("[GarageLibre] coffre persistant #" + std::to_string(file.slot + 1) + " " + message).c_str());
    }
    void notify(T text) const {
        const auto number = slots ? slots->number(file.slot) : file.slot + 1;
        showNotification(("Car Slots  /  #" + std::to_string(number) + "  " + t(text)).c_str());
    }
    void stop(const std::string& why) {
        report(why + ", fichier conservé");
        mode = Mode::stopped;
        notify(T::CargoError);
    }
    void wait(uint64_t now, const char* why) {
        if (deadline && now >= deadline) return stop("ajout non confirmé");
        if (!waiting && now >= started + 12000) {
            waiting = true;
            report(std::string("en attente, ") + why);
            notify(T::CargoWait);
        }
    }
    // Une seule modification par transaction. Le GUID du sac fraîchement
    // créé ne peut être obtenu qu'en relisant l'inventaire après validation.
    std::optional<Addition> nextRow(const Manifest& live) {
        expected = live.bags;
        for (const auto& [pos, bag] : file.saved) {
            if (!expected.contains(pos)) {
                expected[pos].kind = bag.kind;
                return Addition{live.trunkId, live.container, pos, bag.kind, 1};
            }
            auto& current = expected.at(pos);
            if (current.kind != bag.kind || !live.bagIds.contains(pos)) return {};
            for (const auto& [key, qty] : bag.items) {
                if (current.items.contains(key)) {
                    if (current.items.at(key) != qty) return {};
                    continue;
                }
                current.items[key] = qty;
                return Addition{live.bagIds.at(pos), bag.kind, insideBag, key, qty};
            }
        }
        return {};
    }

public:
    uint64_t due = 0;
    bool restoring() const { return mode == Mode::restore; }
    bool stopped() const { return mode == Mode::stopped; }
    bool pending() const { return restoring() && deadline != 0; }
    bool emptyArchive() const {
        return mode == Mode::observe && file.ok && file.saved.empty()
            && (!candidate || candidate->empty()) && file.unchanged();
    }
    // Le menu utilise la copie en mémoire. Relire le fichier à la disparition
    // de l'exemplaire pour détecter aussi une suppression ou un remplacement.
    bool covers(int slot, uint64_t model, const Manifest& cargo, bool verifyDisk) const {
        return mode == Mode::observe && file.ok && file.slot == slot && file.model == model
            && cargo.readable() && !cargo.bags.empty() && file.saved == cargo.bags
            && (!verifyDisk || file.unchanged());
    }
    bool open(const fs::path& dir, int slot, uint64_t model, bool delivered, uint64_t now, const Store* list = nullptr) {
        *this = {};
        slots = list;
        started = now;
        due = now + (delivered ? 1800 : 400);
        if (!file.open(dir, slot, model)) {
            stop("fichier illisible ou incompatible");
            return false;
        }
        if (!file.saved.empty()) {
            if (!delivered) {
                stop("ancienne fiche occupée");
                return false;
            }
            mode = Mode::restore;
            report("restauration prévue, sacs=" + std::to_string(file.saved.size()));
        }
        return true;
    }
    // Un relevé fiable obtenu lors d'une action explicite peut être enregistré
    // immédiatement. En conduite, attendre deux relevés concordants.
    bool capture(const Manifest& live, bool force) {
        if (mode != Mode::observe || !live.readable()) return false;
        if (live.bags == file.saved) { candidate.reset(); return true; }
        if (!force && candidate != live.bags) {
            candidate = live.bags;
            return true;
        }
        if (!file.store(live.bags)) { stop("écriture impossible"); return false; }
        report("sauvegarde vérifiée, sacs=" + std::to_string(live.bags.size()));
        candidate.reset();
        return true;
    }

    template<class Engine>
    void tick(uint64_t now, Vehicle v, const std::optional<Manifest>& reading,
              const char* reason, Engine& engine) {
        if (stopped() || now < due) return;
        due = now + (restoring() ? 250 : 800);
        if (!reading || !reading->readable()) {
            candidate.reset();
            if (restoring()) {
                // Sur 1.0.2.1, le chemin 3EAE920 -> 5DC38B0 demande au jeu
                // d'allouer le composant d'inventaire absent (type 0x23).
                // La réponse ne vaut pas preuve de propriété. Le prochain
                // relevé vérifiera le véhicule et les conteneurs créés.
                if (!reading && !requested && inventory == -1 && engine.invalid && v.valid()
                    && !official(v) && vh::invoke<int>(0xE4281958371DFEECull, v) == -1) {
                    requested = true;
                    const bool ok = vh::invoke<bool>(0x3BA6786D32DAC86Eull, v);
                    report(ok ? "création de l’inventaire demandée" : "création de l’inventaire refusée");
                }
                due = now + 1000;
                wait(now, reading ? "coffre absent ou contenu non pris en charge" : reason);
            }
            return;
        }
        const Manifest& live = *reading;
        if (!restoring()) { capture(live, false); return; }
        if (!valid(file.saved, spaces(live.container))) return stop("capacité ou emplacement incompatible");
        if (inventory != -1 && (inventory != live.inventory || root != live.trunkId))
            return stop("inventaire remplacé pendant la restauration");

        if (deadline) {
            if (live.bags == confirmed) return wait(now, "transaction en cours");
            if (live.bags != expected) return stop("résultat différent de la transaction demandée");
            deadline = 0;
            confirmed = live.bags;
        }
        if (live.bags == file.saved) {
            mode = Mode::observe;
            candidate.reset();
            report("restauration vérifiée, sacs=" + std::to_string(live.bags.size()));
            notify(T::CargoReady);
            return;
        }
        if (live.bags != confirmed) {
            // Ne pas fusionner avec des objets déposés par le joueur entre-temps.
            if (inventory != -1) return stop("contenu modifié pendant la restauration");
            candidate.reset();
            return wait(now, "coffre déjà occupé");
        }
        if (inventory == -1) {
            if (!candidate || live.trunkId != root || candidateInventory != live.inventory) {
                candidate = live.bags;
                candidateInventory = live.inventory;
                root = live.trunkId;
                return;
            }
            inventory = live.inventory;
        }
        if (!file.unchanged()) return stop("fichier modifié pendant la restauration");
        const auto row = nextRow(live);
        if (!row || !row->allowed()) return stop("opération non reconnue");
        uint32_t receipt = 0;
        const auto result = engine.add(v, inventory, *row, receipt);
        report("objet=" + hex(row->key) + " quantité=" + std::to_string(row->amount)
            + " place=" + hex(row->place) + " étape=" + engine.phase + " transaction=" + hex(receipt));
        if (result != Submitted::accepted)
            return stop(result == Submitted::uncertain ? "résultat incertain" : "ajout refusé");
        deadline = now + 8000;
    }
};
} // namespace gl::trunk
