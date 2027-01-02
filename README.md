<p align="center"><img src="assets/carslotsicon.png" width="60" height="60" alt="Car Slots"></p>

# Car Slots 1.3.0

**[English](#english) · [Français](#français)**

<p align="center">
  <a href="https://www.youtube.com/watch?v=upO1GQoPveo">
    <img src="assets/Car-Slots-1.3.0-YouTube.png" width="800" alt="Car Slots 1.3.0 — Watch the demo / Voir la démo">
  </a>
</p>

<p align="center">
  <a href="https://www.youtube.com/watch?v=upO1GQoPveo">▶ Watch on YouTube · Voir sur YouTube</a>
</p>

[GitHub release notes / Notes de version sur GitHub][release]

## English

Save up to **200 extra vehicles** in GTA VI Story Mode and keep up to **50 favorites** one button away. Jason and Lucia share the same collection. Open Car Slots on the in-game phone to request a car, put it away or check which trunk holds your loot.

**[Download Car-Slots-1.3.0.zip][zip]** · [Upgrading from an older version?](#installation)

[Features](#features) · [Requirements](#requirements) · [Installation](#installation) · [Controls](#controls) · [Immersive app](#immersive-app) · [Vehicle photos](#vehicle-photos) · [Favorites and sorting](#favorites-and-sorting) · [Parking](#saving-and-requesting-vehicles) · [Loot bags](#loot-bags-and-trunks) · [Workshops and sales](#workshops-and-sales) · [Payments](#payments) · [Help](#troubleshooting-and-data) · [Credits](#credits)

### Features

| Slot | Example in the app | Status |
| --- | --- | --- |
| 01 | ★ Schafter S | Out |
| 04 | Manana (1977) - 1 bag in trunk | |
| 05 | Windsor Drop - 2 bags in trunk | |

**★** marks a favorite. The number next to the model counts **saved bags**, regardless of how many items each bag contains. **Out** means the vehicle is in the world. The status column stays blank once you put it away. The **Request vehicle** action handles the trunk automatically.

- **New in 1.3.0** — [Use Car Slots on the phone screen](#immersive-app). Browse your cars, check the trunk and request a vehicle without leaving the phone.
- Organize 20 pages of 10 slots and five pages of favorites. Move or swap vehicles across pages. Each list keeps its own order.
- Choose between catalogue images and [photos of your saved vehicles](#vehicle-photos). See which of two cars of the same model has the wheels or paint you want.
- Request a car on foot, including on sloped roads. Car Slots looks for clear ground nearby and tries to remove known trackers from delivered copies.
- Find a car you left at home after reloading, keep workshop upgrades and optionally clear a slot when you sell the vehicle.
- Choose free registration or pay with cash or BuckMe. The app follows the [game language][rockstar] by default. Pick one of 13 languages in **Settings → Language**.

> **All Story Mode saves in the same installation share the collection, parking records and trunk files.** Loading an older save does not roll back these records. Back up your game save and `mods/GarageLibre/` before updating.

### Requirements

| Component | What you need |
| --- | --- |
| GTA VI | Story Mode, Xbox Series version 1.0.2.1, build `1794606036`, running on Windows x64 |
| Launcher | [Vodka][vodka] (including Vodka-continued) or Suspect Native with native mods enabled |
| [ViceHook][vh] | 0.13.0 or later for core features. The optional **Immersive app** needs phone screen support from 0.24.0 or later. **0.33.0 or later** recommended for workshop support |

**No Kerosene installation or extra data file is required.** The ASI includes a [catalogue of 327 models](src/catalog.hpp). ViceHook reads the images from your local game files. On the tested build, 279 models have a matching picture. For models without a picture, Car Slots tries a generated thumbnail if ViceHook’s `thumbGet` and vicerpf are available. You can still request a vehicle without a preview.

BuckMe requires ViceHook 0.19.0 or later. Use 0.21.0 or later for parking and shop support. These features depend on the available game and ViceHook functions. The fast controller shortcut targets ViceHook 0.33.0, build `822d85ec`. Car Slots runs without VISE or Real Garages VI.

### Installation

> **Updating from 1.2.0 or 1.1.0?** Close the game, back up `mods/GarageLibre/` and replace only `GarageLibre.asi`. Your vehicles, favorites, trunk contents, photos and settings carry over. The classic menu stays active until you enable **Immersive app**.

**Coming from 1.0.x or earlier?** Your first 100 slots keep their order. The first change to the collection upgrades `vehicules.gl`. To return to an older format, restore the previous ASI and the entire folder you backed up.

1. Close the game and download **[Car-Slots-1.3.0.zip][zip]** from the [release page][release]. GitHub’s *Source code* archives require compilation.
2. Copy **`GarageLibre.asi`** next to `ViceHook.dll` in the active launcher’s mods folder, for example `Vodka-continued/mods/` or `Suspect/Suspect/mods/`. Keep one copy of the ASI.
3. Launch Story Mode. Open the phone and select the red car icon next to Settings, or press **End**.

```text
Vodka-continued/
└── mods/
    ├── ViceHook.dll
    ├── GarageLibre.asi
    └── GarageLibre/       ← created automatically
```

To uninstall, close the game and remove `GarageLibre.asi`. Keep `mods/GarageLibre/` if you plan to use the collection again.

### Controls

**Native renderer** — If texture replacement fails, Car Slots can draw its icon on the phone screen with ViceHook 0.26.0 or later. This assumes the standard four-column grid with Car Slots immediately after Settings. Other apps that change the grid can shift the icon.

Select Car Slots directly on the home screen. If the game misses the selection event, the mod also checks **A** or **Enter** while the phone is open and the icon stays selected. On ViceHook 0.24.0 or later, the name appears below the grid when phone rendering is available. Otherwise a prompt appears on the left.

| Action | Keyboard | Xbox controller |
| --- | --- | --- |
| Open from the phone | Enter on the icon | A on the icon |
| Open the classic menu or close Car Slots | End | — |
| Switch between All vehicles and Favorites | F | Y |
| Open or close Settings from the list | O | X |
| Select a slot or action | ↑ / ↓ | D-pad up / down |
| Change page, setting or payment method | ← / → | D-pad left / right |
| Confirm | Enter | A |
| Go back or close | Backspace | B |

### Immersive app

**Off by default.** To put the app on the in-game phone, open the red car icon and follow these steps.

1. From the vehicle list, press **X** on an Xbox controller or **O** on the keyboard.
2. Select **Immersive app** just above **Debug notifications**. Press **A** or **Enter** to turn it on.
3. Press **B** or **Backspace** to return to your cars. The display changes immediately. Car Slots remembers your choice between sessions.

The selected vehicle’s preview sits above ten slots. Look under each name for the saved bag count. Press **Y** or **F** to switch to Favorites. You can move a car, request it, put it away and confirm a registration payment on the phone. Notifications and delivery progress stay on the main game screen.

**Want to see your own paint and wheels?** Enable [Saved vehicle previews](#vehicle-photos) separately. Switching displays leaves your preview and registration fee settings unchanged.

**Classic menu shortcut.** Press **End** to close Car Slots if it’s open, then **End** to open the classic menu. If you change the setting there, close the menu and select the phone icon to see the result. Car Slots also uses the classic menu if ViceHook cannot draw on the phone. Tested on Suspect Native with ViceHook 0.40.1. No VISE installation required.

### Vehicle photos

Catalogue previews are on by default. To see the cars you saved, open **Settings** with **X** on an Xbox controller or **O** on the keyboard. Turn on **Saved vehicle previews** with **← / →**, then return to the list and select a car. This also works for vehicles you saved before installing the update.

| Preview label | What you’ll see |
| --- | --- |
| **TAKING PHOTO…** | Car Slots photographs a temporary copy off-screen. The catalogue image stays visible while you wait. Allow several seconds for the first photo of each car. |
| **SAVED VEHICLE** | The photo appears in the same panel, with the paint, wheels and other parts Car Slots could recreate from the saved record. |
| **PHOTO UNAVAILABLE · CATALOGUE** | Car Slots falls back to the catalogue when available. You can still request the car. |

The main list and Favorites share each photo. Moving a car keeps its picture. After workshop changes are saved, select the vehicle again to generate a new photo. The result can differ from the car in the world, especially for damage, custom plates and details missing from the saved parts.

**Compatibility.** Tested on Suspect Native with ViceHook 0.40.1. The feature works without VISE or ViceGaragePics. Avoid loading ViceGaragePics alongside it because both use the same mirror camera. Turn off **Saved vehicle previews** to return to catalogue images.

### Favorites and sorting

Press **Y** on an Xbox controller or **F** on the keyboard while browsing the list. The same vehicle actions are available in both views. The number on the vehicle’s details screen is its position in the main list.

- **Add to favorites** puts the vehicle in the first free favorite slot. To choose a specific position, open **Favorites**, select an empty slot and pick a saved vehicle.
- **Remove from favorites** keeps the vehicle in the main list. **Clear slot** deletes the record from both lists. Replacing the car with a different one or clearing it after a tracked sale also removes the favorite.
- **Move** lets you pick a destination in the current list. Use **← / →** to change pages. Confirm with **A** or **Enter** to move to a free slot or swap with another car. Cancel with **B** or **Backspace**.

**Example** — To swap slots 14 and 6, select 14, choose **Move**, go left one page, move down two rows and confirm **Swap positions** on 06. Each car keeps its upgrades, saved bags, parking record and **Out** status. Sorting and favorites are free, even with immersive registration enabled.

Enable **Settings → Debug notifications** (off by default) to see temporary vehicle IDs and the number of parts restored. Important warnings still appear and ViceHook keeps logging details either way.

### Saving and requesting vehicles

1. **Save.** Stop in the driver’s seat and select an empty slot in the main list. Your vehicle immediately shows **Out**.
2. **Recall.** Park outdoors, get everyone out and select **Recall vehicle #…**. If you have loot bags on board, check the [save message](#loot-bags-and-trunks) before confirming.
3. **Request.** Stand on foot near a clear road and select **Request vehicle**. Car Slots brings back the same vehicle if it has kept it for this session. Otherwise, it delivers a copy, reapplies readable parts and attempts to restore the saved bags.

**Parking at home.** Park a vehicle marked **Out** in a free space at home. Leave it there for at least two seconds before saving. Keep it out in Car Slots. When you reload, the game decides whether the car reappears.

Car Slots starts looking for parked vehicles as soon as you regain control, even with the phone closed. After two matching checks, the car shows **Out** without you getting in. If the game still protects it, Car Slots blocks duplicate deliveries and leaves the car and trunk untouched. Recall becomes available once the game releases the car and Car Slots confirms the match.

**Missing parking record?** Move within 12 m of the visible car on the same level and open Car Slots to check again. If the last position is missing or more than 14 m away, the mod can use the saved parts to identify a unique model and a single unoccupied car. A saved bag or an unreadable trunk file prevents automatic recovery based on parts alone.

**Temporary and personal vehicles.** A car the game remembers temporarily can still be recalled and requested right away. If you see **Registered in game · Protected**, use the game’s garage for that car. Car Slots leaves its trunk under the game’s control. Saving a slot does not grant official ownership or change scanner and resale rules.

**Two identical cars.** Each saved vehicle has its own trunk. The number in the recall action identifies the exact vehicle during this session and may change after a reload. If you save the *same physical car* twice, only its most recent slot tracks upgrades and allows recall.

**Replace with current vehicle** updates the record. **Clear slot** removes it. Both leave the previous vehicle in the world. Request a stored car with cargo before replacing it or clearing its slot. **Take your bags out before assigning a different vehicle or clearing the slot.** Both actions reset the saved trunk.

### Loot bags and trunks

1. Carry a bag to the rear of a compatible car and use the game’s deposit prompt. After a deposit, withdrawal or sale, leave the car out for about two seconds. Opening its entry also triggers a check.
2. When recalling the car, look for **Loot bags saved to disk.** If you see **Trunk kept for this session only**, retrieve valuables before reloading or quitting.
3. After a reload or restart, select **Request vehicle**. Wait for **Loot bags restored. Check the trunk.** If restoration is pending, open the trunk, check it, close it and allow a few seconds.

If the game has yet to create the trunk inventory, Car Slots checks again when you confirm the recall. With no cargo observed or saved, the car can disappear on reload without triggering a loss warning. If a bag appears during confirmation, the recall stops.

The list reads the saved `coffre-*.glc` files without spawning vehicles. It checks each file against the vehicle’s internal record ID and model. The count updates when the mod saves a change and disappears after the last bag is removed. Empty, missing or invalid files and cargo held only in memory have no count. A warning identifies the slot if a stored car disappears and the saved cargo cannot be verified.

Car Slots supports three bag types and 16 loot types, up to 99 units of each type per bag. Random weapons and consumables are excluded. An unsupported bag prevents a partial save. The **Loadout** prompt for weapons or outfits is separate and depends on the vehicle.

### Workshops and sales

**Workshop upgrades.** When driving a tracked car, Car Slots tries to dismiss the unregistered-vehicle warning. It may flash briefly. Manual input takes priority. You still confirm repairs, purchases and sales yourself. After buying parts, drive outside for a few seconds and wait for **Changes saved**. Car Slots can save parts that ViceHook can read. Custom plates, fuel, damage, serial numbers and vehicle history are outside the saved record.

**Settings → Remove sold vehicles** is **off by default**. Turn it on to receive a warning when selecting *Sell* at Pay ’n’ Spray or entering a supported buyer’s garage. **Empty the trunk before selling.** A confirmed sale clears the slot and its saved loot, even if the buyer keeps the vehicle on site. Canceling the sale or seeing the car disappear does not clear the slot. If Car Slots cannot confirm the sale, verify the payment before clearing the slot manually.

### Payments

Registration is free by default. Enable **Settings → Immersive registration** to charge for each new slot you fill.

- Select **Cash** or **BuckMe** with ← / →. Each new registration starts on Cash with **Cancel** selected.
- The [local price list](src/fees.hpp) covers 167 models. Other models cost **$6,000**. Special editions and story discounts may differ from the in-game scanner.
- The full amount must be available in the selected account. The mod never splits a payment. Replacing a record is free. Clearing one gives no refund. Filling the empty slot again costs the normal fee.

Car Slots writes records immediately. Your in-game balance follows your Story Mode save. Loading an older save does not roll back your Car Slots collection.

### Troubleshooting and data

- **Photo missing or outdated?** Check `mods/ViceHook.log` for `[GarageLibre] studio`. A `saved` entry confirms that a photo was written. To refresh all photos, close the game and move just `mods/GarageLibre/photos/` to a backup location. Car Slots recreates the `.csp` files as you select cars with saved vehicle previews enabled.
- **No previews on Suspect Native?** Car Slots can pass the game folder supplied by Suspect to ViceHook for the current session. Check `mods/ViceHook.log` for `aperçus Suspect Native`. If you moved the game, check the `VICEHOOK_GAME_DIR` and `LARP_GAME_DIR` environment variables and the `[vicerpf] game` setting in `ViceHook.ini`. These settings take priority.
- **Parked car missing?** Move close to the visible car, open the list and wait a moment before requesting another one. The mod skips ambiguous matches. If you see **Parked. The game still controls this vehicle.**, the car has already been detected.
- **No icon or conflicting controls?** Close the ViceHook console and any other open mod menus, then try **End**. A cached or generic phone icon may appear grey.
- **Still seeing the classic menu?** Open Car Slots from its phone icon and check **Settings → Immersive app**. Look for `application immersive active` or `application immersive indisponible, menu classique` in `mods/ViceHook.log`.
- **Upgrades missing?** Stop in the driver’s seat and select **Replace with current vehicle** in the correct slot.
- **BuckMe paused?** Do not pay again until you have checked the balance and `mods/ViceHook.log`. If the expected debit or refund cannot be confirmed within six seconds, the mod suspends BuckMe and keeps the prepared list in `vehicules.gl.buckme.pending`. Back up the entire folder before recovery. A pending file alone does not prove that you were charged.
- **Data location.** Under `mods/GarageLibre/`, `vehicules.gl` stores the vehicles and the order of both lists, `vehicules.gl.bak` holds the previous version and `options.ini` stores preferences. If the main file is unreadable, the mod tries the backup in read-only mode.
- **Trunk files.** The number in `coffre-1.glc` is a permanent record ID. It can differ from the displayed slot after a move. Leave the file names unchanged. `coffre-1.glc.bak` holds the previous version when available. Car Slots never restores a backup automatically, to avoid bringing back sold loot. The `.txt` inventory report is for diagnostics only. Close the game before backing up the entire folder.

For support, search `mods/ViceHook.log` for `[GarageLibre]` and `Car Slots v1.3.0`. The startup line should include `catalogue intégré=327`. Diagnostic messages are in French. Look for `icône sur écran du téléphone active` for the icon fallback and `stationnement retrouvé`, `stationnement détecté en lecture seule` or `stationnement ignoré` for parking. For phone issues, look for `focus Car Slots`, `ouverture par téléphone` or `accès téléphone ignoré`. For internal record ID 1, search for `coffre persistant #1`. `restauration vérifiée` confirms a successful restore. `coffre non garanti` flags a possible loss.

### Building from source

Use Visual Studio 2022 or Build Tools with C++ x64 and a Windows 10 or 11 SDK. Run `build.cmd` from the repository root to create `dist/GarageLibre.asi`. Run `build.cmd test` to rebuild and run the simulator. **Never install files from `.build/sim` in the game.**

### Credits

- [ViceGarage][vgp] for the mirror camera, off-screen studio, lighting and background removal adapted from ViceGaragePics under the [MIT license](vendor/vicegaragepics/LICENSE).
- [Vodka][vodka] for mod loading and [ViceHook][vh] for the [SDK][changes], [phone events][phone], [phone controls][flow], [phone label example][pill], [vehicle functions][parts], [account API][money], [inventory transactions][inventory], [controller input][input] and [dialog handling][dialogs].
- [Spotify](https://github.com/LimPack1/Spotify-app-mod-GTVI), [VI Apps](https://github.com/ssnticrgt/vi-apps) and [Leonida Link](https://github.com/ssnticrgt/leonida-link-vi) for examples of in-game phone layouts. Car Slots draws its own interface through ViceHook.
- [ACDevkit and Kerosene contributors][kerosene] for the vehicle list adapted from `vehicles.txt` (0.15.0-alpha, model names credited to ViceViewerVI / OpenVI-CE), [model keys][src], entity handling, [tracker IDs][trackers] and [vehicle previews][preview].
- [korpsicle and Real Garages VI][rgvi] for [trunk research][stash] and [loadout support][loadout], and [ragetools/vi-natives][natives] for inventory functions.
- [Mikamari and VISE contributors][debit] for the [BuckMe debit implementation][cash] and [transaction structures][structs].
- [GTA Dojo][dojo], [MeowDB][meow], [GTA Base][base] and [Leonida Insights][hustler] for model and registration price references.
- [vicerpf][rpf] for phone icon preparation, [Save Garage][garage] for trunk research and vehicle sale statistics and [Menyoo DX12][menyoo] for ownership testing.

The bundled [ViceHook SDK][sdk], [Kerosene](vendor/LICENSE-Kerosene.txt), [VISE](vendor/LICENSE-VISE.txt) and [Real Garages VI](vendor/LICENSE-Real-Garages-VI.txt) components carry their respective MIT notices. ScriptHook VI GTA VI NativeDB names and signatures are licensed under CC BY 4.0. See the [SDK license](vendor/vicehook/LICENSE) and [third-party notices](vendor/vicehook/NOTICE.md).

[Back to English](#english) · [Français ↓](#français)

---

## Français

Enregistre jusqu’à **200 véhicules supplémentaires** dans le mode histoire de GTA VI et garde jusqu’à **50 favoris** à portée de main. Jason et Lucia partagent la même collection. Ouvre Car Slots sur le téléphone du jeu pour appeler une voiture, la ranger ou retrouver celle qui transporte ton butin.

**[Télécharger Car-Slots-1.3.0.zip][zip]** · [Tu mets le mod à jour ?](#installer-car-slots)

[Fonctionnalités](#fonctionnalités) · [Prérequis](#prérequis) · [Installation](#installer-car-slots) · [Commandes](#commandes) · [Application immersive](#application-immersive) · [Photos](#photos-des-véhicules) · [Favoris et tri](#favoris-et-tri) · [Stationnement](#enregistrer-et-appeler-un-véhicule) · [Sacs de butin](#sacs-de-butin-et-coffres) · [Atelier et revente](#atelier-et-revente) · [Paiements](#paiements) · [Aide](#dépannage-et-fichiers) · [Crédits](#crédits)

### Fonctionnalités

| Fiche | Exemple dans l’application | État |
| --- | --- | --- |
| 01 | ★ Schafter S | Sorti |
| 04 | Manana (1977) - 1 sac dans le coffre | |
| 05 | Windsor Drop - 2 sacs dans le coffre | |

Une étoile **★** signale un favori. Le nombre à côté du modèle indique combien de **sacs sont sauvegardés**, quelle que soit la quantité d’objets dans chaque sac. **Sorti** indique que le véhicule est présent dans le monde. Une fois la voiture rangée, la colonne d’état reste vide. La commande **Appeler le véhicule** gère automatiquement le coffre.

- **Nouveauté de la 1.3.0** — [Affiche Car Slots sur l’écran du téléphone](#application-immersive). Parcours tes voitures, vérifie le contenu du coffre et appelle un véhicule depuis le même écran.
- Organise tes 20 pages de 10 emplacements et tes cinq pages de favoris. Déplace ou intervertis les véhicules entre les pages. Chaque liste garde son propre ordre.
- Choisis entre les images du catalogue et les [photos de tes véhicules enregistrés](#photos-des-véhicules). Si tu possèdes deux exemplaires du même modèle, repère celui que tu veux grâce à sa peinture ou à ses jantes.
- À pied, demande une livraison, même sur une route en pente. Car Slots cherche une place dégagée à proximité et tente de retirer les traceurs connus des copies livrées.
- Retrouve une voiture garée chez toi après un chargement, conserve les modifications de l’atelier et choisis si la vente d’un véhicule doit libérer sa fiche.
- Garde l’enregistrement gratuit ou paie en espèces ou avec BuckMe. L’application suit la [langue du jeu][rockstar] par défaut. Tu peux choisir parmi 13 langues dans **Options → Langue**.

> **Toutes les parties d’une même installation partagent la collection, les positions de stationnement et les coffres.** Recharger une ancienne partie ne rétablit pas ces données à cette date. Avant une mise à jour, fais une copie de ta sauvegarde de jeu et du dossier `mods/GarageLibre/`.

### Prérequis

| Composant | Configuration |
| --- | --- |
| GTA VI | Mode histoire, version Xbox Series 1.0.2.1, build `1794606036`, sous Windows x64 |
| Lanceur | [Vodka][vodka] (dont Vodka-continued) ou Suspect Native avec le chargement des mods natifs activé |
| [ViceHook][vh] | 0.13.0 ou plus récent pour les fonctions de base. **Application immersive** nécessite les fonctions d’affichage du téléphone de la 0.24.0 ou d’une version ultérieure. **0.33.0 ou plus récent** recommandé pour l’atelier |

**Aucune installation de Kerosene ni aucun fichier de données supplémentaire n’est nécessaire.** L’ASI intègre un [catalogue de 327 modèles](src/catalog.hpp). ViceHook lit les images dans les fichiers locaux du jeu. Sur la version testée, 279 modèles ont une image correspondante. Pour les autres, Car Slots tente de générer une vignette si ViceHook propose `thumbGet` et si vicerpf est disponible. Tu peux toujours appeler le véhicule sans aperçu.

BuckMe nécessite ViceHook 0.19.0 ou plus récent. Pour le suivi du stationnement et des magasins, utilise au moins la 0.21.0. Ces fonctions dépendent des possibilités du jeu et de ViceHook. Le passage rapide de l’avertissement à la manette cible ViceHook 0.33.0, build `822d85ec`. Car Slots fonctionne sans VISE ni Real Garages VI.

### Installer Car Slots

> **Tu viens de la 1.2.0 ou de la 1.1.0 ?** Ferme le jeu, sauvegarde `mods/GarageLibre/` et remplace uniquement `GarageLibre.asi`. Tu conserves tes véhicules, tes favoris, le contenu des coffres, tes photos et tes réglages. Le menu classique reste actif tant que tu n’as pas activé **Application immersive**.

**Tu viens de la 1.0.x ou d’une version antérieure ?** Les 100 premiers emplacements gardent leur ordre. La première modification de la collection convertit `vehicules.gl`. Pour revenir à l’ancien format, restaure l’ancien ASI et le dossier complet sauvegardé avant la mise à jour.

1. Ferme le jeu et télécharge **[Car-Slots-1.3.0.zip][zip]** depuis la [page de la version][release]. Les archives *Source code* de GitHub nécessitent une compilation.
2. Copie **`GarageLibre.asi`** à côté de `ViceHook.dll` dans le dossier des mods de ton lanceur, par exemple `Vodka-continued/mods/` ou `Suspect/Suspect/mods/`. Garde un seul exemplaire de l’ASI.
3. Lance le mode histoire. Sélectionne l’icône de voiture rouge à côté des réglages du téléphone ou appuie sur **Fin**.

```text
Vodka-continued/
└── mods/
    ├── ViceHook.dll
    ├── GarageLibre.asi
    └── GarageLibre/       ← créé automatiquement
```

Pour désinstaller le mod, ferme le jeu et retire `GarageLibre.asi`. Conserve `mods/GarageLibre/` si tu souhaites retrouver ta collection plus tard.

### Commandes

**Rendu Native** — Si le remplacement de texture échoue, Car Slots peut dessiner son icône sur l’écran du téléphone avec ViceHook 0.26.0 ou ultérieur. Ce mode suppose une grille standard de quatre colonnes avec Car Slots juste après Réglages. Un mod qui réorganise la grille peut décaler l’icône.

Sélectionne directement Car Slots sur l’accueil. Si le jeu ne transmet pas la validation, le mod vérifie aussi l’appui sur **A** ou **Entrée** tant que le téléphone est ouvert et que l’icône reste sélectionnée. Quand ViceHook 0.24.0 ou ultérieur permet l’affichage sur le téléphone, le nom apparaît sous la grille. Sinon, un bandeau s’affiche à gauche.

| Action | Clavier | Manette Xbox |
| --- | --- | --- |
| Ouvrir depuis le téléphone | Entrée sur l’icône | A sur l’icône |
| Ouvrir le menu classique ou fermer Car Slots | Fin | — |
| Basculer entre Tous les véhicules et Favoris | F | Y |
| Ouvrir ou fermer les options depuis la liste | O | X |
| Sélectionner une fiche ou une action | ↑ / ↓ | Croix haut / bas |
| Changer de page, de réglage ou de moyen de paiement | ← / → | Croix gauche / droite |
| Valider | Entrée | A |
| Revenir ou fermer | Retour arrière | B |

### Application immersive

**Désactivée par défaut.** Pour afficher Car Slots sur le téléphone du jeu, ouvre l’application depuis l’icône de voiture rouge.

1. Dans la liste des véhicules, appuie sur **X** à la manette Xbox ou **O** au clavier.
2. Sélectionne **Application immersive**, juste au-dessus de **Détails de débogage**. Appuie sur **A** ou **Entrée** pour l’activer.
3. Appuie sur **B** ou **Retour arrière** pour retrouver tes voitures. L’affichage change immédiatement et ton choix est mémorisé pour les prochaines parties.

L’aperçu du véhicule sélectionné apparaît au-dessus des dix emplacements. Le nombre de sacs sauvegardés s’affiche sous le nom des véhicules concernés. Appuie sur **Y** ou **F** pour accéder aux favoris. Tu peux déplacer, appeler ou ranger une voiture et valider un paiement depuis le téléphone. Les notifications et le suivi des livraisons restent sur l’écran principal du jeu.

**Tu veux voir ta peinture et tes jantes ?** Active aussi les [aperçus personnalisés](#photos-des-véhicules). Le choix de l’affichage ne modifie ni les aperçus ni les frais d’enregistrement.

**Raccourci du menu classique.** Si Car Slots est ouvert, ferme-le avec **Fin**, puis appuie sur **Fin** pour ouvrir le menu classique. Si tu changes le réglage depuis ce menu, ferme-le et sélectionne l’icône du téléphone pour voir le résultat. Car Slots revient aussi au menu classique si ViceHook ne peut pas dessiner sur le téléphone. Fonction testée sur Suspect Native avec ViceHook 0.40.1. Aucune installation de VISE n’est nécessaire.

### Photos des véhicules

Le catalogue est affiché par défaut. Pour voir tes propres voitures, ouvre les **Options** avec **X** à la manette Xbox ou **O** au clavier. Active **Aperçus personnalisés** avec **← / →**, reviens à la liste et sélectionne une voiture. Tu peux aussi voir les photos des véhicules enregistrés avant la mise à jour.

| Libellé de l’aperçu | Ce que tu verras |
| --- | --- |
| **PHOTO EN COURS…** | Car Slots photographie une copie temporaire hors champ. L’image du catalogue reste visible pendant la prise de vue. Compte quelques secondes pour la première photo de chaque voiture. |
| **VÉHICULE ENREGISTRÉ** | La photo apparaît au même endroit, avec la peinture, les jantes et les autres pièces que Car Slots a pu reproduire à partir de la fiche. |
| **PHOTO INDISPONIBLE · CATALOGUE** | Car Slots affiche l’image du catalogue si elle existe. Tu peux toujours appeler la voiture. |

La liste générale et les favoris partagent chaque photo. Elle suit la voiture quand tu la déplaces. Après la sauvegarde des modifications en atelier, sélectionne de nouveau le véhicule pour générer une nouvelle photo. Le résultat peut différer de la voiture en jeu, en particulier pour les dégâts, les plaques personnalisées et les détails absents de la fiche.

**Compatibilité.** Fonction testée sur Suspect Native avec ViceHook 0.40.1. Elle fonctionne sans VISE ni ViceGaragePics. Évite de charger ViceGaragePics en même temps, car les deux mods utilisent la même caméra de rétroviseur. Désactive **Aperçus personnalisés** pour revenir aux images du catalogue.

### Favoris et tri

Depuis la liste, appuie sur **Y** à la manette ou **F** au clavier. Tu retrouves les mêmes actions dans les deux vues. Le numéro indiqué sur la fiche du véhicule correspond à sa position dans la liste générale.

- **Ajouter aux favoris** place le véhicule dans la première case libre des favoris. Pour choisir sa position, ouvre **Favoris**, valide une case vide et sélectionne un véhicule enregistré.
- **Retirer des favoris** conserve le véhicule dans la liste générale. **Libérer l’emplacement** supprime la fiche des deux listes. Le remplacement par un autre véhicule ou la suppression après une vente suivie retire aussi le favori.
- **Déplacer** te permet de choisir une destination dans la liste en cours. Utilise **← / →** pour changer de page. Valide avec **A** ou **Entrée** pour déplacer la voiture sur une place libre ou l’échanger avec une autre. Annule avec **B** ou **Retour arrière**.

**Exemple** — Pour échanger les places 14 et 6, sélectionne la 14, choisis **Déplacer**, passe à la page précédente, descends de deux lignes et valide **Intervertir** sur la 06. Chaque voiture garde ses modifications, ses sacs, son repère de stationnement et son état **Sorti**. Le tri et les favoris restent gratuits, même en mode immersif.

Dans **Options**, active **Détails de débogage** (désactivé par défaut) pour afficher les identifiants temporaires des véhicules et le nombre de pièces restaurées. Les alertes importantes restent visibles et ViceHook continue de consigner les détails dans son journal.

### Enregistrer et appeler un véhicule

1. **Enregistrer.** Arrête-toi au volant et sélectionne un emplacement libre dans la liste générale. La voiture est immédiatement marquée **Sorti**.
2. **Ranger.** Gare-toi à l’extérieur, fais descendre tout le monde et choisis **Ranger le véhicule #…**. Si tu transportes du butin, vérifie le [message du coffre](#sacs-de-butin-et-coffres) avant de confirmer.
3. **Appeler.** Place-toi à pied près d’une route dégagée et choisis **Appeler le véhicule**. Si Car Slots a gardé la voiture en mémoire pendant la session, tu retrouves le même exemplaire. Sinon, le mod livre une copie, réinstalle les pièces lisibles et tente de restaurer les sacs sauvegardés.

**Stationnement à domicile.** Gare une voiture marquée **Sorti** sur une place libre chez toi. Laisse-la à l’arrêt au moins deux secondes avant de sauvegarder, sans la ranger dans l’application. Au chargement, c’est le jeu qui décide si elle réapparaît.

Car Slots cherche les véhicules garés dès que tu reprends le contrôle du personnage, même téléphone fermé. Après deux vérifications concordantes, la fiche affiche **Sorti** sans que tu aies à monter à bord. Si le jeu protège encore la voiture, Car Slots empêche une seconde livraison et laisse le véhicule et son coffre intacts. Le rangement redevient disponible quand le jeu libère la voiture et que Car Slots confirme son identité.

**Repère manquant ?** Approche-toi à moins de 12 m de la voiture visible, au même niveau, puis ouvre Car Slots pour relancer la recherche. Si la dernière position manque ou se trouve à plus de 14 m, le mod peut comparer les pièces de la fiche avec celles de la voiture. Il exige un modèle unique dans la collection et un seul véhicule correspondant, sans occupant. Un sac sauvegardé ou un fichier de coffre illisible empêche le rattachement automatique sur la seule base des pièces.

**Véhicules temporaires et personnels.** Une voiture que le jeu conserve temporairement peut être rangée et rappelée immédiatement. Si tu lis **Enregistré par le jeu · Protégé**, utilise son garage. Le jeu garde la gestion de son coffre. L’enregistrement dans Car Slots ne confère aucun statut de propriétaire officiel et ne change pas les règles du scanner ou de la revente.

**Deux voitures identiques.** Chaque fiche a son propre coffre. Le numéro dans la commande de rangement identifie l’exemplaire pendant la session. Il peut changer après un chargement. Si tu enregistres deux fois *la même voiture*, seule la fiche la plus récente suit ses modifications et permet de la ranger.

**Remplacer par le véhicule actuel** met à jour la fiche. **Libérer l’emplacement** la supprime. Dans les deux cas, l’ancien véhicule reste dans le monde. Si la voiture est rangée avec son chargement, appelle-la avant de la remplacer ou de supprimer sa fiche. **Récupère tes sacs avant de remplacer le véhicule ou de libérer la fiche.** Ces deux actions réinitialisent la sauvegarde du coffre.

### Sacs de butin et coffres

1. Approche-toi de l’arrière d’une voiture compatible avec un sac et utilise la commande de dépôt du jeu. Après un dépôt, un retrait ou une vente de butin, laisse la voiture sortie environ deux secondes. Ouvrir sa fiche déclenche aussi une vérification.
2. Au rangement, vérifie que le message **Sacs de butin sauvegardés sur disque** apparaît. Si tu lis **Coffre conservé pour cette session uniquement**, récupère tes objets de valeur avant de recharger ou de quitter la partie.
3. Après un chargement ou un redémarrage, choisis **Appeler le véhicule**. Attends le message **Sacs restaurés. Vérifie le coffre** avant de reprendre un sac. Si la restauration reste en attente, ouvre le coffre, vérifie son contenu, referme-le et patiente quelques secondes.

Si le jeu n’a pas encore créé l’inventaire du coffre, Car Slots le vérifie à nouveau quand tu confirmes le rangement. Sans chargement observé ou sauvegardé, la disparition de la voiture au rechargement ne déclenche plus d’alerte de perte. Si un sac apparaît pendant la confirmation, le rangement est annulé.

La liste lit les fichiers `coffre-*.glc` sans faire apparaître les véhicules. Le mod vérifie l’identifiant interne de la fiche et le modèle. Le compteur se met à jour à chaque sauvegarde du coffre et disparaît après le retrait du dernier sac. Aucun compteur ne s’affiche si le fichier est vide, absent ou invalide, ou si le butin est conservé uniquement en mémoire. Si une voiture rangée disparaît et que le mod ne peut pas vérifier la sauvegarde du chargement, une alerte indique la fiche concernée.

Car Slots reconnaît trois types de sacs et 16 types de butin, dans la limite de 99 unités de chaque type par sac. Les armes et consommables aléatoires sont exclus. Un sac incompatible empêche une sauvegarde partielle du coffre. La commande **Équipement** pour accéder aux armes ou aux tenues est indépendante du dépôt des sacs et dépend du véhicule.

### Atelier et revente

**Modifications en atelier.** Quand tu conduis une voiture suivie par Car Slots, le mod tente de passer automatiquement l’avertissement « Véhicule non enregistré ». Il peut apparaître brièvement. Tes commandes restent prioritaires et tu confirmes toi-même les réparations, achats et ventes. Après un achat, roule quelques secondes à l’extérieur et attends **Modifications enregistrées**. Le mod conserve les pièces lisibles par ViceHook. La plaque personnalisée, le carburant, les dégâts, le numéro de série et l’historique du véhicule ne sont pas sauvegardés.

L’option **Retirer les véhicules vendus** est **désactivée par défaut**. Active-la dans **Options** pour être averti au choix de *Vendre* chez Pay ’n’ Spray ou à l’entrée du garage d’un revendeur reconnu. **Vide le coffre avant de vendre.** Une vente confirmée libère la fiche et efface son butin sauvegardé, même si le véhicule reste sur place chez le revendeur. Annuler la vente ou voir la voiture disparaître ne suffit pas à libérer la fiche. Si Car Slots ne peut pas confirmer la vente, vérifie le paiement avant de libérer la fiche manuellement.

### Paiements

L’enregistrement est gratuit par défaut. Active **Options → Enregistrement immersif** pour rendre payant chaque enregistrement sur une fiche libre.

- Choisis **Espèces** ou **BuckMe** avec ← / →. Chaque nouvel enregistrement commence en espèces avec **Annuler** sélectionné.
- Le [catalogue local](src/fees.hpp) couvre 167 modèles. Le tarif est de **6 000 $** pour les autres. Les séries spéciales et les remises du scénario peuvent expliquer un écart avec le scanner du jeu.
- Le moyen de paiement choisi doit couvrir la totalité du montant. Remplacer une fiche est gratuit. Libérer une place ne donne droit à aucun remboursement. Réutiliser cette place coûte le tarif normal.

Car Slots enregistre les fiches immédiatement. Ton solde en jeu dépend de ta sauvegarde du mode histoire. Charger une ancienne partie ne rétablit donc pas ta collection Car Slots à cette date.

### Dépannage et fichiers

- **Photo absente ou périmée ?** Cherche `[GarageLibre] studio` dans `mods/ViceHook.log`. La mention `saved` confirme l’écriture d’une photo. Pour refaire toutes les photos, ferme le jeu et déplace uniquement `mods/GarageLibre/photos/` vers un dossier de sauvegarde. Car Slots recréera les fichiers `.csp` au fil de tes sélections si les aperçus personnalisés sont activés.
- **Aucun aperçu sur Suspect Native ?** Car Slots peut transmettre à ViceHook le dossier du jeu fourni par Suspect pour la session en cours. Cherche `aperçus Suspect Native` dans `mods/ViceHook.log`. Si tu as déplacé le jeu, vérifie les variables `VICEHOOK_GAME_DIR` et `LARP_GAME_DIR` ainsi que le réglage `[vicerpf] game` dans `ViceHook.ini`. Ces réglages restent prioritaires.
- **Voiture garée introuvable ?** Rapproche-toi de la voiture visible, ouvre la liste et attends un instant avant de lancer un nouvel appel. Le mod écarte les correspondances ambiguës. Si tu lis **Stationné. Le jeu protège encore ce véhicule.**, la voiture a déjà été détectée.
- **Icône absente ou conflit de commandes ?** Ferme la console ViceHook et les menus des autres mods, puis essaie **Fin**. L’icône peut rester grise si le téléphone utilise une image générique ou en cache.
- **Le menu classique s’affiche encore ?** Ouvre Car Slots depuis son icône et vérifie **Options → Application immersive**. Dans `mods/ViceHook.log`, cherche `application immersive active` ou `application immersive indisponible, menu classique`.
- **Modifications manquantes ?** Arrête-toi au volant et choisis **Remplacer par le véhicule actuel** sur la bonne fiche.
- **BuckMe suspendu ?** Vérifie le solde et `mods/ViceHook.log` avant de repayer. Si le débit ou le remboursement attendu reste incertain après six secondes, le mod suspend BuckMe et conserve la liste préparée dans `vehicules.gl.buckme.pending`. Sauvegarde tout le dossier avant de tenter une récupération. La présence de ce fichier ne prouve pas à elle seule qu’un débit a eu lieu.
- **Emplacement des données.** Dans `mods/GarageLibre/`, tu trouveras les véhicules et l’ordre des deux listes dans `vehicules.gl`, sa version précédente dans `vehicules.gl.bak` et tes préférences dans `options.ini`. Si le fichier principal est illisible, le mod tente de lire la copie de secours en lecture seule.
- **Fichiers de coffre.** Le numéro dans `coffre-1.glc` est l’identifiant permanent de la fiche. Après un déplacement, il peut différer de la place affichée. Conserve les noms des fichiers. Une copie précédente peut exister dans `coffre-1.glc.bak`. Car Slots ne la recharge jamais automatiquement pour éviter de recréer du butin vendu. Le relevé `.txt` sert uniquement au diagnostic. Ferme le jeu avant de copier le dossier complet.

Pour diagnostiquer un problème, recherche `[GarageLibre]` et `Car Slots v1.3.0` dans `mods/ViceHook.log`. La ligne de démarrage doit afficher `catalogue intégré=327`. Pour l’icône de secours, cherche `icône sur écran du téléphone active`. Pour le stationnement, cherche `stationnement retrouvé`, `stationnement détecté en lecture seule` ou `stationnement ignoré`. Pour le téléphone, cherche `focus Car Slots`, `ouverture par téléphone` ou `accès téléphone ignoré`. Pour l’identifiant interne 1, cherche `coffre persistant #1`. La mention `restauration vérifiée` confirme le succès et `coffre non garanti` indique un risque de perte.

### Compilation

Utilise Visual Studio 2022 ou Build Tools avec les outils C++ x64 et un SDK Windows 10 ou 11. Depuis la racine du dépôt, lance `build.cmd` pour créer `dist/GarageLibre.asi`. La commande `build.cmd test` recompile le mod et lance le simulateur. **Ne copie jamais les fichiers de `.build/sim` dans le jeu.**

### Crédits

- [ViceGarage][vgp] pour la caméra de rétroviseur, le studio hors champ, l’éclairage et le détourage adaptés de ViceGaragePics sous [licence MIT](vendor/vicegaragepics/LICENSE).
- [Vodka][vodka] pour le chargement des mods et [ViceHook][vh] pour le [SDK][changes], les [événements du téléphone][phone], leur [gestion][flow], l’[exemple de légende][pill], les [fonctions liées aux véhicules][parts], l’[API des comptes][money], les [transactions d’inventaire][inventory], les [commandes de manette][input] et les [dialogues][dialogs].
- [Spotify](https://github.com/LimPack1/Spotify-app-mod-GTVI), [VI Apps](https://github.com/ssnticrgt/vi-apps) et [Leonida Link](https://github.com/ssnticrgt/leonida-link-vi) pour leurs exemples d’interface sur le téléphone. Car Slots utilise ViceHook pour dessiner sa propre interface.
- [ACDevkit et les contributeurs de Kerosene][kerosene] pour le catalogue adapté de `vehicles.txt` (0.15.0-alpha, noms de modèles issus de ViceViewerVI / OpenVI-CE), les [clés de modèles][src], la gestion des entités, les [identifiants des traceurs][trackers] et les [aperçus des véhicules][preview].
- [korpsicle et Real Garages VI][rgvi] pour les [recherches sur les coffres][stash] et le [menu Équipement][loadout], ainsi que [ragetools/vi-natives][natives] pour les fonctions d’inventaire.
- [Mikamari et les contributeurs de VISE][debit] pour le [retrait BuckMe][cash] et les [structures de transaction][structs].
- [GTA Dojo][dojo], [MeowDB][meow], [GTA Base][base] et [Leonida Insights][hustler] pour les modèles et les tarifs d’enregistrement.
- [vicerpf][rpf] pour la préparation de l’icône, [Save Garage][garage] pour les recherches sur les coffres et les compteurs de revente et [Menyoo DX12][menyoo] pour les essais sur le statut de propriété.

Les composants issus du [SDK ViceHook][sdk], de [Kerosene](vendor/LICENSE-Kerosene.txt), de [VISE](vendor/LICENSE-VISE.txt) et de [Real Garages VI](vendor/LICENSE-Real-Garages-VI.txt) conservent leurs mentions de licence MIT respectives. Les noms et signatures du GTA VI NativeDB de ScriptHook VI sont sous licence CC BY 4.0. Consulte la [licence du SDK](vendor/vicehook/LICENSE) et les [mentions d’origine](vendor/vicehook/NOTICE.md).

[Retour au français](#français) · [English ↑](#english)

[vgp]: https://github.com/vicegarage/ViceGaragePics/tree/393870c943b8a8020c39c5199b17ecb860d028e4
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
[pill]: https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/examples/phone-app/src/plugin.cpp
[phone]: https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/docs/compat/larp-20261219-l2-phone-read.txt
[flow]: https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/src/flow.cpp
[src]: https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/src
[trackers]: https://github.com/ACDevkit/Kerosene/blob/732dd890f33b16819bf4bd81edee52bba9d55f87/src/trackers.cpp
[preview]: https://github.com/ACDevkit/Kerosene/blob/v0.14.2-alpha/src/vpreview.cpp
[parts]: https://github.com/0x000NULL/vicehook/blob/ee5d52a/sdk/inc/main.h
[garage]: https://github.com/NotHGM/save-garage#trunks
[menyoo]: https://github.com/joeplenty/menyoo-dx12/issues/63
[release]: https://github.com/Megavigore33/CarSlots/releases/tag/v1.3.0
[zip]: https://github.com/Megavigore33/CarSlots/releases/download/v1.3.0/Car-Slots-1.3.0.zip
[rgvi]: https://github.com/korpsicle/real-garages-vi
[stash]: https://github.com/korpsicle/real-garages-vi/blob/ef48274cb3e1dba2288c7ef6d0a94d4ed13cc03c/docs/research/trunk-stash.md
[loadout]: https://github.com/korpsicle/real-garages-vi/blob/ef48274cb3e1dba2288c7ef6d0a94d4ed13cc03c/plugin/rgvi_loadout.cpp
[natives]: https://github.com/ragetools/vi-natives/tree/main/natives/INVENTORY
[inventory]: https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/src/spawn.cpp#L685-L741
[input]: https://github.com/0x000NULL/vicehook/blob/822d85ec/src/input.cpp
[dialogs]: https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/src/pause.cpp
