# Car Slots 0.6.1

Mod pour GTA VI en mode histoire sur Vodka, avec ViceHook 0.13.0 ou ultérieur et le jeu Xbox Series 1.0.2.1 (build 1794606036). Les fonctions requises sont présentes dans les DLL 0.13.0 et 0.28.1 vérifiées hors jeu. Cette mise à jour conserve le nom de fichier `GarageLibre.asi` et le format des fiches des versions précédentes. Ne charge qu’un exemplaire du mod.

**100 emplacements supplémentaires** sont partagés entre Jason et Lucia et entre toutes les parties d’une même installation. Les emplacements personnels et les garages restent gérés par le jeu. Car Slots ajoute sa propre icône à l’accueil du téléphone. La liste est indépendante de Scooter Brothers.

## Utiliser le téléphone

Sélectionne l’icône de voiture rouge après les réglages. Si le jeu a déjà chargé l’ancienne image, l’icône peut rester grise. **Car Slots** apparaît en surimpression à gauche, puis dans le menu et les notifications. ViceHook 0.13 ne permet pas de renseigner la légende native d’une icône ajoutée. Utilise **Fin** si tu préfères ouvrir directement la liste.

- **Enregistrer** — Arrête-toi au volant et valide un emplacement libre. La voiture que tu conduis est aussitôt marquée *Sorti #…*. Tu peux la ranger après être descendu. L’enregistrement seul laisse ses traceurs et sa physique intacts.
- **Appeler le véhicule** — À pied, choisis une fiche. La livraison cherche jusqu’à 13 positions entre 7 et 16 m, devant toi en priorité, puis sur les côtés et derrière. Une route en pente convient. Sur route plate, le point de création est à 1,10 m au-dessus du sol mesuré. En pente, le mod ajoute jusqu’à 45 cm pour éviter que les roues en amont ne traversent la route. Si le jeu ne renvoie aucune hauteur, le point de secours se trouve 10 cm au-dessus de la position du personnage.
- **Ranger le véhicule** — Gare la voiture à l’extérieur, fais descendre tout le monde et vide le coffre. Sur la ligne *Sorti #…*, choisis *Ranger le véhicule #…*, puis *Oui, ranger*. Le mod vérifie et sauvegarde les pièces avant de retirer la voiture du monde, y compris si c’est celle que tu viens d’enregistrer. Si ce contrôle échoue, elle reste en jeu.
- **Remplacer** — Le véhicule que tu conduis devient celui marqué *Sorti*. Si tu enregistres à nouveau le même exemplaire, il garde son numéro. Remplacer la fiche par un autre véhicule laisse le précédent dans le monde.
- **Libérer l’emplacement** — Efface la fiche et laisse la voiture en jeu. Utilise cette action après avoir vérifié que le jeu conserve une voiture transférée au garage.

Le numéro identifie un exemplaire pendant la session du mod. Si tu enregistres la même voiture dans plusieurs fiches, seule la dernière permet de la ranger et suit ses modifications. Redémarrer le jeu ou recharger les extensions réinitialise les liens. Les fiches sur disque restent disponibles.

## Après le rangement

La fiche redevient disponible dès la disparition du véhicule. Pendant 30 secondes, Car Slots vérifie si le jeu fait revenir **le même exemplaire**. Si la référence complète, le modèle, le personnage et les pièces concordent, le mod tente une seule fois de le ranger à nouveau. Les contrôles habituels restent actifs. Si la voiture est occupée, roule ou revient encore une fois, elle repasse en *Sorti* pour un rangement manuel.

Une nouvelle livraison sur cette fiche, son remplacement ou sa suppression met fin à la surveillance. Car Slots ne supprime jamais une voiture sur la seule base de son modèle ou de sa position. Si le jeu recrée le véhicule avec une nouvelle référence, le mod ne peut pas l’identifier avec certitude.

## Pose du véhicule

La voiture peut se poser immédiatement. Si elle reste suspendue, le mod réactive sa physique et sa gravité environ une seconde après sa création. Il vérifie d’abord que le sol est chargé et que la voiture est vide et immobile. Si elle reste au même endroit dans les airs pendant 350 ms supplémentaires, le mod lui donne une seule petite impulsion vers le bas. Il ne déplace pas le véhicule par téléportation. Si le sol tarde à se charger, la vérification se poursuit pendant les premières secondes.

## Options

Dans la liste, appuie sur **O** au clavier ou **X** sur une manette Xbox. Utilise ↑ et ↓ pour sélectionner une ligne et ← ou → pour changer la valeur. Le réglage est enregistré immédiatement dans `mods\GarageLibre\options.ini`. Retour arrière ou B ramène à la liste.

- **Langue** — Par défaut, *Jeu* utilise la langue renvoyée par GTA VI à l’ouverture du menu. Les 13 langues sont intégrées à l’ASI, y compris les deux variantes de l’espagnol et les deux écritures du chinois. Les noms commerciaux des véhicules proviennent du catalogue local. Les diagnostics techniques restent en français. Si la détection est incorrecte, sélectionne ta langue avec les flèches.
- **Enregistrement immersif** — Désactivé au départ. En mode gratuit, aucune consultation ni modification du portefeuille. Une fois l’option activée, chaque enregistrement sur une fiche vide est payant. **Remplacer une fiche occupée est gratuit. Libérer une place ne rembourse rien.** Une place libérée redevient payante. Les appels, rangements et passages à l’atelier restent sans frais supplémentaires du mod.

## Paiement en espèces ou avec BuckMe

1. Au volant, à l’arrêt, valide une place libre. Sur le récapitulatif, utilise **← ou →** (croix directionnelle à la manette) pour passer des **Espèces** à **BuckMe**. Le solde affiché correspond au moyen choisi. Chaque nouvel enregistrement commence en espèces. Changer de moyen de paiement replace la sélection sur *Annuler*.
2. Le tarif est automatique. Car Slots utilise le prix de son catalogue local pour les 167 modèles référencés et un forfait de **6 000 $** pour les autres. Le scanner du jeu peut afficher un tarif différent pour une série spéciale ou une remise du scénario. Tu peux annuler avant de payer.
3. Choisis *Payer … et enregistrer* et valide. Le mod contrôle encore le conducteur, la voiture et les fonds. Si le paiement échoue, l’emplacement reste libre. Le mod prépare le fichier avant de débiter et demande le remboursement si Windows refuse ensuite de le mettre en place.

Le prix est identique pour les deux moyens de paiement. Le mod débite intégralement celui que tu as choisi. Un solde insuffisant ou illisible bloque l’enregistrement. Les espèces du personnage actif passent par `moneyGet` et `moneyAdd` de ViceHook. Si ces fonctions manquent, le mode payant est indisponible. Le prix finance la fiche Car Slots. L’immatriculation officielle, les garages du jeu et le statut du véhicule restent gérés par GTA VI.

**BuckMe** utilise le compte courant du jeu. Car Slots lit ce solde avec `moneyGet(2)`, vérifie que le montant complet est disponible sur ce compte et soumet une transaction de retrait au jeu. Les espèces, la réserve et l’épargne familiale restent intactes. L’intégration reprend le mécanisme de VISE 0.9.7 sous licence MIT. Elle ne nécessite aucune installation de VISE. L’option est proposée sur le build 1794606036 après vérification des fonctions du jeu et de ViceHook (0.19.0 minimum pour cette fonction, cible 0.28.1). En cas d’incompatibilité, seuls les paiements en espèces restent disponibles.

**Premier essai en jeu** — Garde une sauvegarde séparée. Note les soldes dans le jeu et active *Enregistrement immersif*. Vérifie le refus d’un montant supérieur au solde BuckMe, puis choisis une place libre et paie un prix connu. Attends la notification avant toute autre transaction. Vérifie la baisse exacte dans BuckMe, les espèces inchangées et la mention *Sorti*. Sauvegarde puis recharge pour vérifier la persistance. Les essais automatiques utilisent un inventaire simulé.

**Si le paiement reste incertain** — Car Slots attend jusqu’à six secondes la baisse exacte du solde avant de publier la fiche. Si le débit ou un éventuel remboursement ne peut pas être confirmé, il suspend BuckMe et conserve le fichier préparé `mods\GarageLibre\vehicules.gl.buckme.pending`. Un arrêt brutal pendant le paiement peut aussi laisser ce fichier. Ne paie pas de nouveau avant d’avoir comparé les soldes et vérifié le journal. Jeu fermé, garde une copie du dossier. Si le débit est confirmé et la fiche manque, le fichier en attente contient la liste préparée au moment de la tentative. Vérifie les différences avant de restaurer cette liste pour éviter de perdre les changements ultérieurs. Une fois le cas résolu, déplace le fichier en attente hors du dossier et relance le jeu.

Les fiches du mod sont partagées et enregistrées sur disque immédiatement. Le solde en jeu dépend de la sauvegarde du mode histoire. Charger une ancienne partie ne remet donc pas les fiches dans leur état antérieur. Évite de couper le jeu pendant le paiement.

## Icône personnalisée

La version 0.5.0 intègre l’illustration fournie dans `GarageLibre.asi`, pour la tuile du téléphone et le titre de l’application. Seul le fichier ASI est nécessaire sur ViceHook 0.28.1.

Le mod utilise `textureSwapAdd` pour remplacer en mémoire la texture générique `APP_ICON_DEFAULT` du téléphone. Une autre extension qui utilise la même texture peut aussi afficher la voiture rouge. Les icônes dédiées des applications du jeu et les fichiers du jeu ne sont pas modifiés. Si tu utilises déjà un dictionnaire dédié `mods\loose\CarSlots\stream\carslots.ztd`, il reste prioritaire. Sur une version de ViceHook dépourvue de ces fonctions, le téléphone garde l’ancienne tuile.

Ferme le jeu avant de remplacer l’ASI pour éviter le cache du téléphone. Après le lancement, ouvre le téléphone et Car Slots, puis vérifie aussi l’icône dans le menu. Dans `ViceHook.log`, la ligne *lectures de la tuile* compte les chargements de la texture remplacée. Si le logo apparaît uniquement dans le menu, vérifie cette ligne après deux ouvertures du téléphone.

L’original est dans `assets\carslotsicon.png` du projet source. Les ressources `tile.bc7` et `logo.bgra` sont prêtes à compiler. Pour les régénérer, exécute `./pack-icon.ps1 -Vicerpf <chemin-de-vicerpf.exe> -Game <dossier-du-jeu>` avec [vicerpf 0.9.8](https://github.com/0x000NULL/vicerpf/releases/tag/v0.9.8), puis `build.cmd test`. Aucun chargeur complémentaire n’est nécessaire pour cette icône.

## Aperçu et passage à l’atelier

Sélectionne une fiche pour voir à droite le modèle du catalogue. Sa peinture et ses accessoires peuvent différer de ceux de ta voiture. Le mod cherche l’image dans les données locales du jeu. Lorsque l’image manque, il demande une vignette à ViceHook si la fonction `thumbGet` et vicerpf sont disponibles. La première génération peut prendre quelques secondes. L’appel reste possible même sans image.

Après un achat, **reprends le volant et roule quelques secondes à l’extérieur**. Attends la notification *Modifications enregistrées* avant de quitter la partie. Le mod compare les identifiants des pièces toutes les 0,6 seconde. Il attend au moins deux secondes de stabilité et un déplacement. Il ignore les changements d’ordre, les traceurs connus et les pièces de série supplémentaires déjà présentes à la livraison.

Le suivi commence à l’enregistrement de la voiture ou à la fin de sa livraison. Il suit l’exemplaire exact, pendant cette session. Si tu enregistres la même voiture dans deux fiches, seule la dernière se met à jour. La détection repose sur les pièces lues par ViceHook. Elle peut aussi enregistrer des modifications effectuées hors magasin. Un changement de plaque seule ne déclenche pas forcément de mise à jour.

Si l’atelier a recréé la voiture ou si tu ne vois aucune notification après un changement, arrête-toi au volant et choisis **Remplacer par le véhicule actuel** sur la bonne fiche. Utilise aussi cette commande si le rangement est annulé faute de pièces vérifiables. Une lecture vide, tronquée ou anormalement réduite peut empêcher la mise à jour automatique d’une fiche existante.

## Sacs de butin

**Le coffre des copies Car Slots ne conserve aucun objet.** L’inventaire du jeu doit relier le véhicule, son coffre, les sacs et leur contenu pour que le revendeur retrouve le butin. Le mod ne crée pas ces entrées pour ses copies. Utilise pour le butin un véhicule dont le jeu reconnaît déjà le coffre. Si tu transfères une voiture dans un garage du jeu, vérifie que le jeu la conserve et propose le dépôt avant de t’en servir pour transporter des sacs.

## Installation

1. Ferme le jeu. Pour les premiers essais, garde une sauvegarde de jeu séparée et utilise une voiture ordinaire en mode libre.
2. Copie uniquement `GarageLibre.asi` dans le dossier `mods` qui contient déjà `ViceHook.dll`, à côté de `Kerosene.asi` si tu l’utilises. Choisis l’installation que tu lances, par exemple `Vodka\mods` ou `Vodka - 0.8.1\mods`. L’ASI se trouve dans `dist` après compilation ou à la racine du ZIP prêt à tester.
3. Vérifie que le chargement des mods natifs et ViceHook restent activés dans Vodka. Lance une partie et ouvre le téléphone une fois en jeu. Si tu avais déjà le téléphone ouvert, ferme-le puis rouvre-le.

Conserve ta DLL ViceHook actuelle. Kerosene est facultatif. Son fichier `Kerosene\vehicles.txt` fournit les noms et la correspondance avec les images du catalogue. Sans correspondance, le menu utilise l’identifiant hexadécimal du modèle et tente la vignette de secours.

## Vérifications conseillées

Pour tester la 0.6.1, ouvre Car Slots depuis le téléphone et appuie sur **X** pour ouvrir puis refermer les options. Vérifie que les notifications restent fermées. Quitte Car Slots et vérifie que **X** ouvre à nouveau les notifications du téléphone. Sur une fiche vide, vérifie les deux choix *Annuler* et *Payer et enregistrer*, puis compare le tarif en espèces et sur BuckMe.

Pour vérifier le rangement, enregistre une voiture ordinaire, vérifie le statut *Sorti* et range-la à pied. Appelle-la, déplace-la, puis range-la de nouveau. Vérifie pendant 30 secondes que la voiture ne revient ni au point de livraison ni à l’endroit où tu l’as laissée. Le mod ne change pas le niveau de recherche de la police.

1. Parcours deux fiches puis un emplacement libre. Vérifie que le visuel suit la sélection et disparaît sur la ligne libre. Sur une route plate dégagée, appelle une voiture et reste à distance pendant deux secondes. Vérifie que les roues rejoignent le sol sans contact avec le personnage. Recommence en pente, puis monte au volant et vérifie le démarrage.
2. **Scanne la copie après 6 secondes.** Le mod demande au jeu de la marquer comme déjà possédée et non volée. L’inscription du véhicule dans l’inventaire du mode histoire et le blocage de la revente ne sont pas garantis. Le mod ne prend aucun emplacement personnel.
3. Le mod ignore les cinq types de traceurs connus dans les anciennes fiches et tente de retirer ceux installés par le jeu. Il vérifie de nouveau la copie vers 1,5 s et 5 s. Si le retrait échoue ou reste invérifiable, un message le signale. Vérifie le résultat dans le scanner.
4. Achète une peinture ou des jantes, sors du magasin et roule jusqu’au message de sauvegarde. Range la voiture à pied, puis appelle-la de nouveau. Vérifie la modification sur la voiture livrée. L’aperçu continue d’afficher le modèle du catalogue.
5. Pour transférer B vers un garage, sors A, enregistre A si nécessaire, appelle B et gare-la. Vérifie sa présence après sauvegarde et rechargement. **Une fois B conservée par le jeu, utilise Libérer l’emplacement. Évite d’utiliser la commande Ranger sur une voiture passée dans un garage.** Si le jeu refuse B, garde sa fiche.

| Action | Clavier | Manette Xbox |
| --- | --- | --- |
| Ouvrir depuis le téléphone | Entrée sur l’icône | A sur l’icône |
| Raccourci direct | Fin | — |
| Options depuis la liste | O | X |
| Modifier une option | ← / → | Croix gauche / droite |
| Choisir une ligne ou une action | ↑ / ↓ | Croix haut / bas |
| Changer de page | ← / → | Croix gauche / droite |
| Valider | Entrée | A |
| Revenir ou fermer | Retour arrière | B |

Ferme le menu Kerosene et la console ViceHook avant d’utiliser Car Slots. En cas de conflit de commandes sur le téléphone, ferme-le et utilise **Fin** à pied.

## Ce qui est conservé

La fiche contient la clé du modèle sur 64 bits et les identifiants des pièces que ViceHook a pu lire. L’appel crée un **nouvel exemplaire** et tente de remettre les pièces enregistrées. Le bilan de livraison exclut les traceurs.

Le bilan des pièces compte les identifiants retrouvés. Même si tous sont présents, des pièces d’usine supplémentaires ou une variante différente peuvent modifier le résultat. Plaque personnalisée, contenu du coffre, carburant, dégâts, numéro de série, statut de propriété et historique du véhicule ne sont pas sauvegardés par le mod. Les règles du jeu continuent à déterminer si une copie peut entrer dans un garage. Le contrôle des obstacles est indicatif. Privilégie voitures et motos, loin du trafic, des intérieurs, des ponts et des missions.

## Fichiers et diagnostic

- **Stockage** — `mods\GarageLibre\vehicules.gl` apparaît au premier enregistrement. Chaque installation de Vodka a sa propre liste. Le mod ne lit ni ne modifie les fichiers de sauvegarde de GTA VI. Le jeu peut sauvegarder les conséquences de tes actions.
- **Secours** — À partir de la deuxième écriture, `vehicules.gl.bak` contient la version précédente. Si le fichier principal est illisible, le mod passe en lecture seule et tente d’utiliser cette copie. Jeu fermé, garde à part les deux fichiers avant de **copier** une version valide sous le nom `vehicules.gl`. Ne modifie pas le contenu à la main.
- **Journal** — Dans `mods\ViceHook.log`, recherche `[GarageLibre]` et `Car Slots v0.6.1`. Pour un paiement, cherche *BuckMe disponible*, *BuckMe emplacement*, *BuckMe confirmé* ou *BuckMe suspendu*. Pour vérifier un rangement, compare les numéros et références des lignes *véhicule enregistré sorti*, *copie*, *rappel*, *réapparition* et *second rappel confirmé*. Pour une voiture qui reste en l’air, relève les lignes *placement distance*, *réveil physique*, *impulsion de descente* ou *en attente du sol*. Pour les autres fonctions, relève les lignes *atelier #*, *aperçu indisponible*, *placement refusé*, *rappel refusé*, *Rangement annulé*, *traceur* et les éventuelles lignes `spawnVehicle`. Les tests hors jeu simulent les fonctions du jeu. L’affichage, le passage en magasin et les réactions du jeu restent à vérifier en partie.
- **Retrait** — Jeu fermé, retire `GarageLibre.asi` du dossier des mods. Tu peux conserver le dossier `GarageLibre` pour retrouver tes emplacements plus tard.

## Développement

Dans le projet source, lance `build.cmd` avec Visual Studio 2022 ou Build Tools, C++ x64 et un SDK Windows 10 ou 11. `build.cmd test` recompile puis charge l’ASI dans un simulateur qui vérifie les événements, les menus, les fichiers et les appels de livraison. **Ne copie rien de `.build\sim` dans le jeu.** La DLL de ce dossier est une doublure réservée aux tests.

Références techniques

- [Retrait BuckMe de VISE par Mikamari](https://github.com/letilav0/VISE/pull/403), [code adapté](https://github.com/letilav0/VISE/blob/55d46f99bba3b9fd47bdf99e0f54cf17b2fecd41/core/src/cash.cpp) et [structures](https://github.com/letilav0/VISE/blob/55d46f99bba3b9fd47bdf99e0f54cf17b2fecd41/core/include/vise/cash.hpp). Licence dans `LICENSE-VISE.txt`. [API des comptes de ViceHook](https://github.com/0x000NULL/vicehook/blob/cbb1ffc13505b13a19630be9bc5f096bd3e6343a/sdk/inc/main.h).

- [Langues prises en charge par Rockstar](https://store.rockstargames.com/game/buy-gta-vi?drm=PlayStation) et [évolutions du SDK ViceHook](https://github.com/0x000NULL/vicehook/blob/main/CHANGELOG.md) pour le portefeuille et les textures de téléphone.
- [Tarifs d’enregistrement](https://gtadojo.com/vehicles/prices), [relevés de scan](https://meowdb.com/gta6/vehicles), [catalogue GTA Base](https://www.gtabase.com/gta-6/vehicles/) et [scans de la Hustler](https://leonidainsights.com/en/world/vehicles/vapid-32-hustler/). Les montants sont rapprochés des identifiants locaux du jeu dans `src/fees.hpp`.

- [Chargement des mods Vodka](https://github.com/skuza-oss/vodka#mods)
- [SDK ViceHook fourni avec Kerosene 0.13.1-alpha](https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/sdk/vicehook), sous licence MIT. Les noms et signatures du GTA VI NativeDB de ScriptHook VI sont sous licence CC BY 4.0. Les mentions d’origine sont fournies avec le SDK et le paquet.
- [Événements du téléphone relevés par ViceHook](https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/docs/compat/larp-20261219-l2-phone-read.txt) et [code de référence](https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/src/flow.cpp). Ce prototype utilise `nativeWatch` et `phoneAppAdd` disponibles en 0.13.
- [Kerosene](https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/src) pour les clés de modèle, la suppression d’une entité et les [identifiants de traceurs](https://github.com/ACDevkit/Kerosene/blob/732dd890f33b16819bf4bd81edee52bba9d55f87/src/trackers.cpp). Aucun fichier du jeu ou catalogue Kerosene n’est inclus.
- [Aperçus Kerosene 0.14.2-alpha](https://github.com/ACDevkit/Kerosene/blob/v0.14.2-alpha/src/vpreview.cpp) pour les noms des images et leurs exceptions. [SDK ViceHook](https://github.com/0x000NULL/vicehook/blob/ee5d52a/sdk/inc/main.h) pour les images, les vignettes et les pièces.
- [Coffres de Save Garage](https://github.com/NotHGM/save-garage#trunks) pour la structure des coffres des voitures enregistrées dans la sauvegarde du jeu.
- [Essais d’enregistrement en mode histoire, Menyoo DX12](https://github.com/joeplenty/menyoo-dx12/issues/63) pour les limites du statut de propriété appliqué à une entité.
