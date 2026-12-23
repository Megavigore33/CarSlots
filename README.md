<p align="center"><img src="assets/carslotsicon.png" width="60" height="60" alt="Car Slots"></p>

# Car Slots 0.8.1

**[English](#english) · [Français](#français)**

[Download Car Slots 0.8.1 / Télécharger Car Slots 0.8.1][release]

## English

Keep up to **100 extra vehicles** in GTA VI Story Mode without buying another garage. Save your ride from the in-game phone, stash a loot bag in the trunk and request the car again after a restart. Each slot keeps its own bags, even when two cars share the same model.

[Features](#features) · [Requirements](#requirements) · [Installation](#installation) · [Controls](#controls) · [Vehicle requests](#saving-and-requesting-vehicles) · [Loot bags](#loot-bags-and-trunks) · [Payments](#payments) · [Credits](#credits)

### Features

- **Shared collection.** Jason and Lucia share all 100 slots across every Story Mode save in the same Vodka installation. The game still manages personal vehicles and garages.
- **Phone app.** Browse ten vehicles per page, with model names and catalogue previews when available. The preview may show different paint or wheels.
- **Delivery and recall.** Request a vehicle on foot. Car Slots looks for clear ground nearby, including sloped roads, and tries to remove known trackers from delivered copies.
- **Trunk storage.** On compatible vehicles, deposit and retrieve loot bags using the game’s trunk interaction. Car Slots tracks changes after deposits, withdrawals and sales.
- **Personal vehicle protection.** If the game marks a vehicle as registered, Car Slots leaves its trunk alone and blocks moving or recalling that vehicle.
- **Workshop upgrades.** Car Slots tracks changes to parts ViceHook can read. After a purchase, drive outside for a few seconds and wait for the save notification.
- **Optional registration fees.** Pay with cash or BuckMe, or keep registration free.
- **13 interface languages.** The app follows the [game language][rockstar] by default. Choose **Settings → Language** to override it.

### Requirements

| Component | What you need |
| --- | --- |
| GTA VI | Story Mode, Xbox Series version 1.0.2.1, build `1794606036`, running on Windows x64 |
| [Vodka][vodka] | Native mod loading enabled |
| [ViceHook][vh] | 0.13.0 or later for core features. **0.28.1 recommended** for payments and the custom phone icon |
| [Kerosene][kerosene] | Optional. Its `vehicles.txt` supplies vehicle names and preview mappings |

BuckMe requires ViceHook 0.19.0 or later and compatible game functions. Car Slots checks them at startup. Car Slots runs without VISE or Real Garages VI.

### Installation

1. Close the game. Back up your Story Mode save before testing the mod.
2. Download **`Car-Slots-0.8.1.zip`** from the [0.8.1 release][release]. The automatic *Source code* archives require compilation.
3. Extract **`GarageLibre.asi`** into the active Vodka installation’s `mods` folder, next to `ViceHook.dll`. Keep only one copy of the ASI.
4. Launch Story Mode. Open the phone and select the red car icon next to Settings, or press **End**.

```text
Vodka/
└── mods/
    ├── ViceHook.dll
    ├── GarageLibre.asi
    └── GarageLibre/       ← created automatically
```

**Updating** — Replace only `GarageLibre.asi` with the game closed. Keep the entire `mods/GarageLibre/` folder, including any `coffre-*.glc` files. Your 0.6.1 vehicle list and settings still work. To uninstall, remove the ASI. You can keep the folder for future use.

### Controls

| Action | Keyboard | Xbox controller |
| --- | --- | --- |
| Open from the phone | Enter on the icon | A on the icon |
| Open or close directly | End | — |
| Open or close Settings from the list | O | X |
| Select a slot or action | ↑ / ↓ | D-pad up / down |
| Change page, setting or payment method | ← / → | D-pad left / right |
| Confirm | Enter | A |
| Go back or close | Backspace | B |

### Saving and requesting vehicles

1. Stop in the driver’s seat and select an empty slot. The vehicle is immediately marked **Out #…**.
2. To put it away, park outdoors and have everyone get out. Choose **Recall vehicle #…**. If you have loot on board, check the [trunk message](#loot-bags-and-trunks) before confirming.
3. To get it back, stand on foot by a clear road and open the slot. The action depends on the vehicle’s status.

| What you see | What to choose | What happens |
| --- | --- | --- |
| **Out #…** | **Bring here with trunk contents** | Moves the same vehicle to you, with its inventory. It must be parked outdoors and unoccupied. |
| **Trunk #…** | **Bring here with trunk contents** | Returns the original vehicle that Car Slots set aside this session. |
| No active vehicle number | **Request vehicle** | Delivers a new copy, reapplies readable parts and attempts to restore saved loot bags. |
| **Registered in game · Protected** | Leave the vehicle under the game’s control | The game manages the vehicle and its trunk. You can still clear the Car Slots record. |

The number next to **Out** or **Trunk** identifies a vehicle for this session. Its **slot number** stays the same across reloads. If you save the same vehicle in several slots, only the most recent one tracks upgrades and allows recall.

**Replace with current vehicle** updates a record. **Clear slot** removes it. Both leave the previous vehicle in the world. **Take your bags out before switching a slot to a different vehicle or clearing it.** Either action resets the slot’s trunk data.

Car Slots registration does not grant in-game ownership or change the scanner, resale or garage rules. Custom plates, fuel, damage, serial numbers and vehicle history are outside the saved record.

### Loot bags and trunks

1. Carry a bag to the rear of a compatible car and use the game’s deposit prompt. After a deposit, withdrawal or sale, leave the car out for about two seconds. Opening its entry in Car Slots also triggers an immediate check.
2. When recalling the car, look for **Loot bags saved to disk.** If you see **Trunk kept for this session only**, retrieve your valuables before reloading or quitting.
3. After loading a save or restarting the game, choose **Request vehicle**. Wait for **Loot bags restored. Check the trunk** before taking a bag out. If restoration is pending, open the trunk, check it, close it and give the game a few seconds.

> **All saves share the same collection and trunk files.** Loading an older Story Mode save won’t roll back the contents. Start with low-value loot while testing this feature.

Car Slots supports three bag types and 16 loot types, up to 99 units of each type per bag. It records each bag’s position and contents. Random weapons and consumables are excluded. An unsupported bag prevents a partial save. On supported vehicles, look for **Loadout** at the rear to access weapons or outfits. This prompt is separate from bag storage and may be unavailable even if you can deposit a bag.

**New in 0.8.1** — If the game removes a stored car during a reload, Car Slots checks the file against the model, slot, bags, positions and quantities. An exact match clears the temporary vehicle number silently. If the contents are at risk, the warning identifies the slot. Keep the files and check the [log](#troubleshooting-and-data).

### Payments

Registration is free by default. Enable **Settings → Immersive registration** to charge for each new slot you fill.

- Select **Cash** or **BuckMe** with ← / →. Each new registration starts on Cash with **Cancel** selected.
- The [local price list](src/fees.hpp) covers 167 models. Other models cost **$6,000**. Special editions and story discounts may differ from the in-game scanner.
- The full amount must be available in the selected account. The mod never splits a payment. Replacing a record is free. Clearing one gives no refund. Filling the empty slot again costs the normal fee.

Car Slots writes records immediately. Your in-game balance follows your Story Mode save. Loading an older save does not roll back your Car Slots collection.

### Troubleshooting and data

- **No icon or conflicting controls?** Close the Kerosene menu and ViceHook console, then try **End**. A cached or generic phone icon may appear grey.
- **Upgrades missing?** Stop in the driver’s seat and select **Replace with current vehicle** in the correct slot.
- **BuckMe paused?** Do not pay again until you have checked the balance and `mods/ViceHook.log`. If the expected debit or refund cannot be confirmed within six seconds, the mod suspends BuckMe and keeps the prepared list in `vehicules.gl.buckme.pending`. Back up the entire folder before recovery. A pending file alone does not prove that you were charged.
- **Data location.** Under `mods/GarageLibre/`, `vehicules.gl` stores the collection, `vehicules.gl.bak` holds the previous version and `options.ini` stores preferences. If the main file is unreadable, the mod tries the backup in read-only mode.
- **Trunk files.** `coffre-1.glc` stores slot 1’s bags. `coffre-1.glc.bak` holds the previous version when available. Car Slots never restores a backup automatically, to avoid bringing back sold loot. The `.txt` inventory report is for diagnostics only. Close the game before backing up the entire folder.

For support, search `mods/ViceHook.log` for `[GarageLibre]` and `Car Slots v0.8.1`. Diagnostic messages are in French. For slot 1, search for `coffre persistant #1`. `restauration vérifiée` confirms a successful restore. `coffre non garanti` flags a possible loss.

### Building from source

Use Visual Studio 2022 or Build Tools with C++ x64 and a Windows 10 or 11 SDK. Run `build.cmd` from the repository root to create `dist/GarageLibre.asi`. Run `build.cmd test` to rebuild and run the simulator. **Never install files from `.build/sim` in the game.**

### Credits

- [Vodka][vodka] for mod loading and [ViceHook][vh] for the [SDK][changes], [phone events][phone] and [handling][flow], [vehicle functions][parts], [account API][money] and [inventory transactions][inventory].
- [ACDevkit and Kerosene contributors][kerosene] for [model keys][src], entity handling, [tracker IDs][trackers] and [vehicle previews][preview].
- [korpsicle and Real Garages VI][rgvi] for [trunk research][stash] and [loadout support][loadout], and [ragetools/vi-natives][natives] for inventory functions.
- [Mikamari and VISE contributors][debit] for the [BuckMe debit implementation][cash] and [transaction structures][structs].
- [GTA Dojo][dojo], [MeowDB][meow], [GTA Base][base] and [Leonida Insights][hustler] for model and registration price references.
- [vicerpf][rpf] for phone icon preparation, [Save Garage][garage] for trunk research and [Menyoo DX12][menyoo] for ownership testing.

The bundled [ViceHook SDK][sdk], [Kerosene](vendor/LICENSE-Kerosene.txt), [VISE](vendor/LICENSE-VISE.txt) and [Real Garages VI](vendor/LICENSE-Real-Garages-VI.txt) components carry their respective MIT notices. ScriptHook VI GTA VI NativeDB names and signatures are licensed under CC BY 4.0. See the [SDK license](vendor/vicehook/LICENSE) and [third-party notices](vendor/vicehook/NOTICE.md).

[Back to English](#english) · [Français ↓](#français)

---

## Français

Conserve jusqu’à **100 véhicules supplémentaires** dans le mode histoire de GTA VI sans acheter de garage. Enregistre ta voiture depuis le téléphone du jeu, dépose un sac de butin dans le coffre et retrouve-le à la prochaine livraison, même après un redémarrage. Chaque emplacement conserve ses propres sacs, y compris si tu possèdes deux voitures du même modèle.

[Fonctionnalités](#fonctionnalités) · [Prérequis](#prérequis) · [Installation](#installer-car-slots) · [Commandes](#commandes) · [Appeler un véhicule](#enregistrer-et-appeler-un-véhicule) · [Sacs de butin](#sacs-de-butin-et-coffres) · [Paiements](#paiements) · [Crédits](#crédits)

### Fonctionnalités

- **Collection partagée.** Jason et Lucia partagent les 100 emplacements entre toutes les parties d’une même installation de Vodka. Le jeu continue de gérer les véhicules personnels et les garages.
- **Application pour le téléphone.** Parcours dix véhicules par page, avec leur nom et un aperçu du catalogue lorsque ces informations sont disponibles. La peinture et les jantes de l’aperçu peuvent différer des tiennes.
- **Livraison et rangement.** À pied, demande une livraison. Car Slots cherche un endroit dégagé à proximité, y compris sur une route en pente, et tente de retirer les traceurs connus des copies livrées.
- **Coffres.** Sur les véhicules compatibles, utilise les interactions du jeu pour déposer et récupérer tes sacs. Car Slots suit les changements après un dépôt, un retrait ou une vente.
- **Protection des véhicules personnels.** Quand le jeu reconnaît un véhicule comme enregistré, Car Slots laisse le jeu gérer son coffre et bloque le déplacement et le rangement de cet exemplaire.
- **Modifications en atelier.** Car Slots suit les changements de pièces que ViceHook peut lire. Après un achat, roule quelques secondes à l’extérieur et attends la notification de sauvegarde.
- **Frais d’enregistrement facultatifs.** Paie en espèces ou avec BuckMe, ou conserve la gratuité.
- **Interface en 13 langues.** L’application reprend la [langue du jeu][rockstar] par défaut. Pour la changer, ouvre **Options → Langue**.

### Prérequis

| Composant | Configuration |
| --- | --- |
| GTA VI | Mode histoire, version Xbox Series 1.0.2.1, build `1794606036`, sous Windows x64 |
| [Vodka][vodka] | Chargement des mods natifs activé |
| [ViceHook][vh] | 0.13.0 ou plus récent pour les fonctions de base. **0.28.1 recommandé** pour les paiements et l’icône personnalisée |
| [Kerosene][kerosene] | Facultatif. Son fichier `vehicles.txt` fournit les noms des véhicules et les correspondances avec les aperçus |

BuckMe nécessite ViceHook 0.19.0 ou plus récent et des fonctions du jeu compatibles. Car Slots les vérifie au démarrage. Car Slots fonctionne sans VISE ni Real Garages VI.

### Installer Car Slots

1. Ferme le jeu. Garde une copie de ta sauvegarde du mode histoire avant de tester le mod.
2. Télécharge **`Car-Slots-0.8.1.zip`** depuis la [page de la version 0.8.1][release]. Les archives automatiques *Source code* nécessitent une compilation.
3. Extrais **`GarageLibre.asi`** dans le dossier `mods` de l’installation de Vodka que tu utilises, à côté de `ViceHook.dll`. Garde un seul exemplaire de l’ASI.
4. Lance le mode histoire. Ouvre le téléphone et sélectionne l’icône de voiture rouge à côté des réglages, ou appuie sur **Fin**.

```text
Vodka/
└── mods/
    ├── ViceHook.dll
    ├── GarageLibre.asi
    └── GarageLibre/       ← créé automatiquement
```

**Mise à jour** — Jeu fermé, remplace uniquement `GarageLibre.asi`. Conserve tout le dossier `mods/GarageLibre/`, y compris les fichiers `coffre-*.glc`. Tes véhicules et tes réglages de la 0.6.1 restent compatibles. Pour désinstaller le mod, retire l’ASI. Tu peux garder le dossier pour retrouver tes véhicules plus tard.

### Commandes

| Action | Clavier | Manette Xbox |
| --- | --- | --- |
| Ouvrir depuis le téléphone | Entrée sur l’icône | A sur l’icône |
| Ouvrir ou fermer directement | Fin | — |
| Ouvrir ou fermer les options depuis la liste | O | X |
| Sélectionner une fiche ou une action | ↑ / ↓ | Croix haut / bas |
| Changer de page, de réglage ou de moyen de paiement | ← / → | Croix gauche / droite |
| Valider | Entrée | A |
| Revenir ou fermer | Retour arrière | B |

### Enregistrer et appeler un véhicule

1. Arrête-toi au volant et sélectionne un emplacement libre. La voiture est immédiatement marquée **Sorti #…**.
2. Pour la ranger, gare-toi à l’extérieur et fais descendre tout le monde. Choisis **Ranger le véhicule #…**. Si tu transportes du butin, vérifie le [message du coffre](#sacs-de-butin-et-coffres) avant de confirmer.
3. Pour la récupérer, place-toi à pied près d’une route dégagée et ouvre sa fiche. La commande dépend de l’état du véhicule.

| Affichage | Commande | Résultat |
| --- | --- | --- |
| **Sorti #…** | **Faire venir avec le coffre** | Déplace la voiture jusqu’à toi avec son inventaire. Elle doit être à l’arrêt, à l’extérieur et sans occupant. |
| **Coffre #…** | **Faire venir avec le coffre** | Ramène l’exemplaire que Car Slots a mis de côté pendant cette session. |
| Aucun numéro de véhicule actif | **Appeler le véhicule** | Livre un nouvel exemplaire, réinstalle les pièces lisibles et tente de restaurer les sacs enregistrés. |
| **Enregistré par le jeu · Protégé** | Laisse le jeu gérer le véhicule | Le jeu conserve la gestion du coffre. Tu peux toujours libérer la fiche Car Slots. |

Le numéro à côté de **Sorti** ou **Coffre** identifie un exemplaire pendant la session. Le **numéro de l’emplacement** reste le même après un chargement. Si tu enregistres la même voiture dans plusieurs fiches, seule la plus récente suit les modifications et permet de la ranger.

**Remplacer par le véhicule actuel** met à jour une fiche. **Libérer l’emplacement** la supprime. Dans les deux cas, l’ancien véhicule reste en jeu. **Récupère tes sacs avant d’attribuer la fiche à un autre véhicule ou de la libérer.** Ces deux actions réinitialisent les données du coffre.

L’enregistrement dans Car Slots ne confère aucun statut de propriétaire dans le jeu. Les règles du scanner, de la revente et des garages restent inchangées. Le mod ne sauvegarde pas la plaque personnalisée, le carburant, les dégâts, le numéro de série ni l’historique du véhicule.

### Sacs de butin et coffres

1. Approche-toi de l’arrière d’une voiture compatible avec un sac et utilise la commande de dépôt du jeu. Après un dépôt, un retrait ou une vente, laisse la voiture sortie environ deux secondes. Ouvrir sa fiche dans Car Slots déclenche aussi une vérification immédiate.
2. Au rangement, vérifie que le message **Sacs de butin sauvegardés sur disque** s’affiche. Si tu lis **Coffre conservé pour cette session uniquement**, récupère tes objets de valeur avant de recharger ou de quitter la partie.
3. Après un chargement ou un redémarrage, choisis **Appeler le véhicule**. Attends le message **Sacs restaurés. Vérifie le coffre** avant de reprendre un sac. Si la restauration reste en attente, ouvre le coffre, vérifie son contenu, referme-le et patiente quelques secondes.

> **Toutes tes parties partagent la même collection et les mêmes coffres.** Charger une ancienne sauvegarde du mode histoire ne rétablit pas le contenu des coffres à cette date. Commence avec du butin de faible valeur pour tester cette fonctionnalité.

Car Slots reconnaît trois types de sacs et 16 types de butin, dans la limite de 99 unités de chaque type par sac. Le mod conserve la place et le contenu de chaque sac. Il exclut les armes et consommables aléatoires. Un sac incompatible empêche une sauvegarde partielle du coffre. Sur les modèles compatibles, approche-toi de l’arrière du véhicule pour accéder aux armes ou aux tenues via **Équipement**. Ce menu peut être absent même si le dépôt de sacs fonctionne.

**Nouveauté de la 0.8.1** — Si le jeu supprime un véhicule rangé pendant un chargement, Car Slots vérifie le modèle, l’emplacement, les sacs, leurs positions et les quantités sur disque. Si tout correspond, le numéro temporaire disparaît sans notification. En cas de risque de perte, l’alerte identifie la fiche concernée. Conserve les fichiers et consulte le [journal](#dépannage-et-fichiers).

### Paiements

L’enregistrement est gratuit par défaut. Active **Options → Enregistrement immersif** pour rendre payant chaque enregistrement sur une fiche libre.

- Choisis **Espèces** ou **BuckMe** avec ← / →. Chaque nouvel enregistrement commence en espèces avec **Annuler** sélectionné.
- Le [catalogue local](src/fees.hpp) couvre 167 modèles. Le tarif est de **6 000 $** pour les autres. Les séries spéciales et les remises du scénario peuvent expliquer un écart avec le scanner du jeu.
- Le moyen de paiement choisi doit couvrir la totalité du montant. Remplacer une fiche est gratuit. Libérer une place ne donne droit à aucun remboursement. Réutiliser cette place coûte le tarif normal.

Car Slots enregistre les fiches immédiatement. Ton solde en jeu dépend de ta sauvegarde du mode histoire. Charger une ancienne partie ne rétablit donc pas ta collection Car Slots à cette date.

### Dépannage et fichiers

- **Icône absente ou conflit de commandes ?** Ferme le menu Kerosene et la console ViceHook, puis essaie **Fin**. L’icône peut rester grise si le téléphone utilise une image générique ou en cache.
- **Modifications manquantes ?** Arrête-toi au volant et choisis **Remplacer par le véhicule actuel** sur la bonne fiche.
- **BuckMe suspendu ?** Vérifie le solde et `mods/ViceHook.log` avant de repayer. Si le débit ou le remboursement attendu reste incertain après six secondes, le mod suspend BuckMe et conserve la liste préparée dans `vehicules.gl.buckme.pending`. Sauvegarde tout le dossier avant de tenter une récupération. La présence de ce fichier ne prouve pas à elle seule qu’un débit a eu lieu.
- **Emplacement des données.** Dans `mods/GarageLibre/`, tu trouveras la collection dans `vehicules.gl`, sa version précédente dans `vehicules.gl.bak` et tes préférences dans `options.ini`. Si le fichier principal est illisible, le mod tente de lire la copie de secours en lecture seule.
- **Fichiers de coffre.** `coffre-1.glc` contient les sacs de la fiche 1. Une copie précédente peut exister dans `coffre-1.glc.bak`. Car Slots ne la recharge jamais automatiquement pour éviter de recréer du butin vendu. Le relevé `.txt` sert uniquement au diagnostic. Ferme le jeu avant de copier le dossier complet.

Pour diagnostiquer un problème, recherche `[GarageLibre]` et `Car Slots v0.8.1` dans `mods/ViceHook.log`. Pour la fiche 1, cherche `coffre persistant #1`. La mention `restauration vérifiée` confirme le succès et `coffre non garanti` indique un risque de perte.

### Compilation

Utilise Visual Studio 2022 ou Build Tools avec les outils C++ x64 et un SDK Windows 10 ou 11. Depuis la racine du dépôt, lance `build.cmd` pour créer `dist/GarageLibre.asi`. La commande `build.cmd test` recompile le mod et lance le simulateur. **Ne copie jamais les fichiers de `.build/sim` dans le jeu.**

### Crédits

- [Vodka][vodka] pour le chargement des mods et [ViceHook][vh] pour le [SDK][changes], les [événements du téléphone][phone] et leur [gestion][flow], les [fonctions liées aux véhicules][parts], l’[API des comptes][money] et les [transactions d’inventaire][inventory].
- [ACDevkit et les contributeurs de Kerosene][kerosene] pour les [clés de modèles][src], la gestion des entités, les [identifiants des traceurs][trackers] et les [aperçus des véhicules][preview].
- [korpsicle et Real Garages VI][rgvi] pour les [recherches sur les coffres][stash] et le [menu Équipement][loadout], ainsi que [ragetools/vi-natives][natives] pour les fonctions d’inventaire.
- [Mikamari et les contributeurs de VISE][debit] pour le [retrait BuckMe][cash] et les [structures de transaction][structs].
- [GTA Dojo][dojo], [MeowDB][meow], [GTA Base][base] et [Leonida Insights][hustler] pour les modèles et les tarifs d’enregistrement.
- [vicerpf][rpf] pour la préparation de l’icône, [Save Garage][garage] pour les recherches sur les coffres et [Menyoo DX12][menyoo] pour les essais sur le statut de propriété.

Les composants issus du [SDK ViceHook][sdk], de [Kerosene](vendor/LICENSE-Kerosene.txt), de [VISE](vendor/LICENSE-VISE.txt) et de [Real Garages VI](vendor/LICENSE-Real-Garages-VI.txt) conservent leurs mentions de licence MIT respectives. Les noms et signatures du GTA VI NativeDB de ScriptHook VI sont sous licence CC BY 4.0. Consulte la [licence du SDK](vendor/vicehook/LICENSE) et les [mentions d’origine](vendor/vicehook/NOTICE.md).

[Retour au français](#français) · [English ↑](#english)

[vh]: https://github.com/0x000NULL/vicehook
[kerosene]: https://github.com/ACDevkit/Kerosene
[rpf]: https://github.com/0x000NULL/vicerpf/releases/tag/v0.9.8
[debit]: https://github.com/letilav0/VISE/pull/403
[cash]: https://github.com/letilav0/VISE/blob/55d46f99bba3b9fd47bdf99e0f54cf17b2fecd41/core/src/cash.cpp
[structs]: https://github.com/letilav0/VISE/blob/55d46f99bba3b9fd47bdf99e0f54cf17b2fecd41/core/include/vise/cash.hpp
[money]: https://github.com/0x000NULL/vicehook/blob/cbb1ffc13505b13a19630be9bc5f096bd3e6343a/sdk/inc/main.h
[rockstar]: https://store.rockstargames.com/game/buy-gta-vi?drm=PlayStation
[changes]: https://github.com/0x000NULL/vicehook/blob/main/CHANGELOG.md
[dojo]: https://gtadojo.com/vehicles/prices
[meow]: https://meowdb.com/gta6/vehicles
[base]: https://www.gtabase.com/gta-6/vehicles/
[hustler]: https://leonidainsights.com/en/world/vehicles/vapid-32-hustler/
[vodka]: https://github.com/skuza-oss/vodka#mods
[sdk]: https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/sdk/vicehook
[phone]: https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/docs/compat/larp-20261219-l2-phone-read.txt
[flow]: https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/src/flow.cpp
[src]: https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/src
[trackers]: https://github.com/ACDevkit/Kerosene/blob/732dd890f33b16819bf4bd81edee52bba9d55f87/src/trackers.cpp
[preview]: https://github.com/ACDevkit/Kerosene/blob/v0.14.2-alpha/src/vpreview.cpp
[parts]: https://github.com/0x000NULL/vicehook/blob/ee5d52a/sdk/inc/main.h
[garage]: https://github.com/NotHGM/save-garage#trunks
[menyoo]: https://github.com/joeplenty/menyoo-dx12/issues/63
[release]: https://github.com/Megavigore33/CarSlots/releases/tag/v0.8.1
[rgvi]: https://github.com/korpsicle/real-garages-vi
[stash]: https://github.com/korpsicle/real-garages-vi/blob/ef48274cb3e1dba2288c7ef6d0a94d4ed13cc03c/docs/research/trunk-stash.md
[loadout]: https://github.com/korpsicle/real-garages-vi/blob/ef48274cb3e1dba2288c7ef6d0a94d4ed13cc03c/plugin/rgvi_loadout.cpp
[natives]: https://github.com/ragetools/vi-natives/tree/main/natives/INVENTORY
[inventory]: https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/src/spawn.cpp#L685-L741
