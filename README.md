<p align="center"><img src="assets/carslotsicon.png" width="60" height="60" alt="Car Slots"></p>

# Car Slots 0.6.1

**[English](#english) · [Français](#français)**

## English

Keep up to **100 extra vehicles** in GTA VI Story Mode without buying another garage. Open Car Slots on the in-game phone to save your current ride, request a delivery or put a vehicle away.

[Features](#features) · [Requirements](#requirements) · [Installation](#installation) · [Controls](#controls) · [Payments](#payments) · [Credits](#credits)

### Features

- **Shared collection.** Jason and Lucia share all 100 slots across every Story Mode save in the same Vodka installation. The game still manages personal vehicles and garages.
- **Phone app.** Browse ten vehicles per page, with model names and catalogue previews when available. The preview may show different paint or wheels.
- **Delivery and recall.** Request a vehicle on foot. Car Slots looks for clear ground nearby, including sloped roads, and tries to remove known trackers from delivered copies.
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

BuckMe requires ViceHook 0.19.0 or later and compatible game functions. Car Slots checks them at startup. You do not need to install VISE.

### Installation

1. Close the game. Back up your Story Mode save before testing the mod.
2. In **Releases**, download **`Car-Slots-0.6.1.zip`**. The automatic *Source code* archives require compilation.
3. Extract **`GarageLibre.asi`** into the active Vodka installation’s `mods` folder, next to `ViceHook.dll`. Keep only one copy of the ASI.
4. Launch Story Mode. Open the phone and select the red car icon next to Settings, or press **End**.

```text
Vodka/
└── mods/
    ├── ViceHook.dll
    ├── GarageLibre.asi
    └── GarageLibre/       ← created automatically
```

**Updating** — Replace only `GarageLibre.asi` with the game closed. Keep the `GarageLibre` folder. To uninstall, remove the ASI. You can keep the folder for future use.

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

### Your first vehicle

1. **Save.** Stop in the driver’s seat and select an empty slot. The vehicle is immediately marked **Out #…**.
2. **Recall.** Park outdoors, empty the trunk and get everyone out. Select **Recall vehicle #…** and confirm. Car Slots checks the parts before removing the vehicle from the world. The record stays in your list.
3. **Request.** Stand on foot near a clear road. Select the saved slot, then **Request vehicle**. The mod creates a new copy and tries to reinstall the saved parts.

**Replace with current vehicle** updates the selected record. Replacing it with another vehicle leaves the previous one in the world. **Clear slot** deletes the record and leaves the vehicle in the world. Use this after verifying that a garage has kept the vehicle.

> **Empty the trunk before recall.** Car Slots saves the model and readable parts. It does not preserve loot, custom plates, fuel, damage, serial numbers, ownership or vehicle history. Registration in Car Slots does not grant official in-game ownership.

The **Out** number identifies a specific vehicle during the current session. Reloading the game or plugins resets these links. If the same vehicle appears in multiple slots, only the most recent one tracks upgrades and allows recall.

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

For support, search `mods/ViceHook.log` for `[GarageLibre]` and `Car Slots v0.6.1`. Diagnostic messages are in French.

### Building from source

Use Visual Studio 2022 or Build Tools with C++ x64 and a Windows 10 or 11 SDK. Run `build.cmd` from the repository root to create `dist/GarageLibre.asi`. Run `build.cmd test` to rebuild and run the simulator. **Never install files from `.build/sim` in the game.**

### Credits

- [Vodka][vodka] for mod loading and [ViceHook][vh] for the [SDK][changes], [phone events][phone] and [handling][flow], [vehicle functions][parts] and [account API][money].
- [ACDevkit and Kerosene contributors][kerosene] for [model keys][src], entity handling, [tracker IDs][trackers] and [vehicle previews][preview].
- [Mikamari and VISE contributors][debit] for the [BuckMe debit implementation][cash] and [transaction structures][structs].
- [GTA Dojo][dojo], [MeowDB][meow], [GTA Base][base] and [Leonida Insights][hustler] for model and registration price references.
- [vicerpf][rpf] for phone icon preparation, [Save Garage][garage] for trunk research and [Menyoo DX12][menyoo] for ownership testing.

The bundled [ViceHook SDK][sdk], [Kerosene](vendor/LICENSE-Kerosene.txt) and [VISE](vendor/LICENSE-VISE.txt) components carry their respective MIT notices. ScriptHook VI GTA VI NativeDB names and signatures are licensed under CC BY 4.0. See the [SDK license](vendor/vicehook/LICENSE) and [third-party notices](vendor/vicehook/NOTICE.md).

[Back to English](#english) · [Français ↓](#français)

---

## Français

Conserve jusqu’à **100 véhicules supplémentaires** dans le mode histoire de GTA VI sans acheter de garage. Depuis le téléphone du jeu, Car Slots te permet d’enregistrer le véhicule que tu conduis, de le faire livrer ou de le ranger.

[Fonctionnalités](#fonctionnalités) · [Prérequis](#prérequis) · [Installation](#installer-car-slots) · [Commandes](#commandes) · [Paiements](#paiements) · [Crédits](#crédits)

### Fonctionnalités

- **Collection partagée.** Jason et Lucia partagent les 100 emplacements entre toutes les parties d’une même installation de Vodka. Le jeu continue de gérer les véhicules personnels et les garages.
- **Application pour le téléphone.** Parcours dix véhicules par page, avec leur nom et un aperçu du catalogue lorsque ces informations sont disponibles. La peinture et les jantes de l’aperçu peuvent différer des tiennes.
- **Livraison et rangement.** À pied, demande une livraison. Car Slots cherche un endroit dégagé à proximité, y compris sur une route en pente, et tente de retirer les traceurs connus des copies livrées.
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

BuckMe nécessite ViceHook 0.19.0 ou plus récent et des fonctions du jeu compatibles. Car Slots les vérifie au démarrage. L’installation de VISE est inutile.

### Installer Car Slots

1. Ferme le jeu. Garde une copie de ta sauvegarde du mode histoire avant de tester le mod.
2. Dans **Releases**, télécharge **`Car-Slots-0.6.1.zip`**. Les archives automatiques *Source code* nécessitent une compilation.
3. Extrais **`GarageLibre.asi`** dans le dossier `mods` de l’installation de Vodka que tu utilises, à côté de `ViceHook.dll`. Garde un seul exemplaire de l’ASI.
4. Lance le mode histoire. Ouvre le téléphone et sélectionne l’icône de voiture rouge à côté des réglages, ou appuie sur **Fin**.

```text
Vodka/
└── mods/
    ├── ViceHook.dll
    ├── GarageLibre.asi
    └── GarageLibre/       ← créé automatiquement
```

**Mise à jour** — Jeu fermé, remplace uniquement `GarageLibre.asi`. Conserve le dossier `GarageLibre`. Pour désinstaller le mod, retire l’ASI. Tu peux garder le dossier pour retrouver tes véhicules plus tard.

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

### Ton premier véhicule

1. **Enregistrer.** Arrête-toi au volant et sélectionne un emplacement libre. La voiture est immédiatement marquée **Sorti #…**.
2. **Ranger.** Gare-toi à l’extérieur, vide le coffre et fais descendre tout le monde. Choisis **Ranger le véhicule #…** et confirme. Car Slots vérifie les pièces avant de retirer la voiture du monde. Sa fiche reste dans la liste.
3. **Appeler.** À pied, place-toi près d’une route dégagée. Sélectionne la fiche, puis **Appeler le véhicule**. Le mod crée un nouvel exemplaire et tente de réinstaller les pièces enregistrées.

**Remplacer par le véhicule actuel** met à jour la fiche sélectionnée. Si tu la remplaces par une autre voiture, la précédente reste en jeu. **Libérer l’emplacement** efface la fiche et laisse la voiture en jeu. Utilise cette commande après avoir vérifié qu’un garage du jeu conserve bien la voiture.

> **Vide le coffre avant de ranger le véhicule.** Car Slots conserve le modèle et les pièces lisibles. Le butin, la plaque personnalisée, le carburant, les dégâts, le numéro de série, la propriété et l’historique du véhicule ne sont pas sauvegardés. L’enregistrement dans Car Slots ne vaut pas immatriculation officielle dans le jeu.

Le numéro **Sorti** identifie un exemplaire précis pendant la session. Relancer le jeu ou recharger les extensions réinitialise ces liens. Si tu enregistres la même voiture dans plusieurs fiches, seule la plus récente suit les modifications et permet de la ranger.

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

Pour diagnostiquer un problème, recherche `[GarageLibre]` et `Car Slots v0.6.1` dans `mods/ViceHook.log`. Les messages de diagnostic sont en français.

### Compilation

Utilise Visual Studio 2022 ou Build Tools avec les outils C++ x64 et un SDK Windows 10 ou 11. Depuis la racine du dépôt, lance `build.cmd` pour créer `dist/GarageLibre.asi`. La commande `build.cmd test` recompile le mod et lance le simulateur. **Ne copie jamais les fichiers de `.build/sim` dans le jeu.**

### Crédits

- [Vodka][vodka] pour le chargement des mods et [ViceHook][vh] pour le [SDK][changes], les [événements du téléphone][phone] et leur [gestion][flow], les [fonctions liées aux véhicules][parts] et l’[API des comptes][money].
- [ACDevkit et les contributeurs de Kerosene][kerosene] pour les [clés de modèles][src], la gestion des entités, les [identifiants des traceurs][trackers] et les [aperçus des véhicules][preview].
- [Mikamari et les contributeurs de VISE][debit] pour le [retrait BuckMe][cash] et les [structures de transaction][structs].
- [GTA Dojo][dojo], [MeowDB][meow], [GTA Base][base] et [Leonida Insights][hustler] pour les modèles et les tarifs d’enregistrement.
- [vicerpf][rpf] pour la préparation de l’icône, [Save Garage][garage] pour les recherches sur les coffres et [Menyoo DX12][menyoo] pour les essais sur le statut de propriété.

Les composants issus du [SDK ViceHook][sdk], de [Kerosene](vendor/LICENSE-Kerosene.txt) et de [VISE](vendor/LICENSE-VISE.txt) conservent leurs mentions de licence MIT respectives. Les noms et signatures du GTA VI NativeDB de ScriptHook VI sont sous licence CC BY 4.0. Consulte la [licence du SDK](vendor/vicehook/LICENSE) et les [mentions d’origine](vendor/vicehook/NOTICE.md).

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
