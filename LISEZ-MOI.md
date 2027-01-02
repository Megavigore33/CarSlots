# Car Slots 1.3.0

Mod pour GTA VI en mode histoire sur Vodka ou Suspect Native, avec ViceHook 0.13.0 ou ultérieur et le jeu Xbox Series 1.0.2.1 (build 1794606036). Pour le suivi du stationnement et les interactions en magasin, utilise ViceHook 0.21.0 ou ultérieur avec les fonctions correspondantes disponibles. Les essais des photos visent ViceHook 0.40.1 sur Suspect Native. La 1.3.0 conserve le nom `GarageLibre.asi` et lit les anciennes fiches. Avant la mise à jour, sauvegarde le dossier du mod comme indiqué dans la section [Installation](#installation). Ne charge qu’un exemplaire du mod.

**200 emplacements supplémentaires** sur **20 pages de 10** sont partagés entre Jason et Lucia et entre toutes les parties d’une même installation. Les emplacements personnels et les garages restent gérés par le jeu. Car Slots ajoute sa propre icône à l’accueil du téléphone. La liste est indépendante de Scooter Brothers.

## Utiliser le téléphone

Sélectionne l’icône de voiture rouge après les réglages, puis appuie sur **A** ou **Entrée**. Si le jeu a déjà chargé l’ancienne image, l’icône peut rester grise. **Fin** ouvre directement la liste en mode classique.

### Application immersive · 1.3.0

Ouvre Car Slots depuis le téléphone. Dans la liste, appuie sur **X** (manette) ou **O** (clavier). Sélectionne **Application immersive** et active-la avec **← / →** ou **A / Entrée**. Le menu passe immédiatement sur l’écran du téléphone. Si tu as ouvert la liste avec **Fin**, ferme-la puis sélectionne l’icône du téléphone pour essayer le nouvel affichage.

L’option est désactivée par défaut. Les dix emplacements de la page restent visibles sous l’aperçu. Le nombre de sacs apparaît sous le nom du véhicule. **Y / F** ouvre les favoris. Les commandes, les confirmations et les alertes de coffre restent les mêmes. **B / Retour arrière** revient à la page précédente, puis à l’accueil du téléphone. Les notifications et le suivi d’une livraison ou d’un rangement restent sur l’écran de jeu.

Le mode immersif nécessite les fonctions d’affichage du téléphone de ViceHook 0.24.0 ou ultérieur. Aucune installation de VISE n’est nécessaire. Si ViceHook ne peut pas dessiner sur le téléphone, Car Slots conserve le menu classique. Si le téléphone se ferme en pleine confirmation, la validation est annulée. En cas de problème d’affichage, ferme le menu avec **Fin**, puis rouvre-le avec **Fin** et désactive l’option. Cherche *application immersive active* ou *application immersive indisponible* dans `mods\ViceHook.log`.

Depuis la 1.0.2, Car Slots oublie la sélection à la fermeture du téléphone et à chaque nouvel accueil. Si le jeu ne transmet pas la validation, le mod peut détecter directement **A** ou **Entrée** tant que le téléphone est ouvert et que l’icône reste sélectionnée. Avec les fonctions d’affichage de ViceHook 0.24.0 ou ultérieur, le nom **Car Slots** apparaît sous la grille après un court instant. Sinon, le mod affiche un bandeau à gauche.

Pour signaler un souci d’ouverture, indique ta version de ViceHook et cherche dans `mods/ViceHook.log` les lignes *focus Car Slots*, *ouverture par téléphone* et *accès téléphone ignoré*. La mention *secours A/Entrée* indique que le mod a détecté le bouton directement.

- **Enregistrer** — Arrête-toi au volant et valide un emplacement libre. La voiture que tu conduis est aussitôt marquée *Sorti*. Tu peux la ranger après être descendu. L’enregistrement seul laisse ses traceurs et sa physique intacts.
- **Appeler le véhicule** — À pied, choisis une fiche. L’appel gère le coffre automatiquement. Si un exemplaire est rangé avec son inventaire, tu retrouves cette même voiture. Sinon, Car Slots tente de restaurer les sacs sauvegardés après la livraison. La livraison cherche jusqu’à 13 positions entre 7 et 16 m, devant toi en priorité, puis sur les côtés et derrière. Une route en pente convient. Sur route plate, le point de création est à 1,10 m au-dessus du sol mesuré. En pente, le mod ajoute jusqu’à 45 cm pour éviter que les roues en amont ne traversent la route. Si le jeu ne renvoie aucune hauteur, le point de secours se trouve 10 cm au-dessus de la position du personnage.
- **Ranger le véhicule** — Gare la voiture à l’extérieur, fais descendre tout le monde et choisis *Ranger le véhicule #…*. Si tu transportes du butin, vérifie que la confirmation indique *Sacs de butin sauvegardés sur disque* avant de choisir *Oui, ranger*. Une mention de conservation pour la session uniquement signifie que la sauvegarde sur disque de ce chargement n’est pas confirmée.
- **Remplacer** — Le véhicule que tu conduis devient celui marqué *Sorti*. Si tu enregistres à nouveau le même exemplaire, il garde son numéro. Remplacer la fiche par un autre véhicule laisse le précédent dans le monde.
- **Libérer l’emplacement** — Efface la fiche et laisse la voiture en jeu. Utilise cette action après avoir vérifié que le jeu conserve une voiture transférée au garage.

Pendant la session, Car Slots suit chaque exemplaire à partir de sa référence complète dans le jeu et lui attribue un numéro visible dans la commande de rangement. Deux voitures appelées depuis des fiches différentes restent distinctes même si elles ont le même modèle et la même plaque. Un exemplaire gardé en mémoire après rangement reste lié à sa fiche et ne peut pas être récupéré par la recherche de stationnement d’une autre fiche. Si tu enregistres la même voiture dans plusieurs fiches, seule la dernière permet de la ranger et suit ses modifications. Après un chargement, Car Slots peut attribuer un nouveau numéro à un véhicule retrouvé sur place.

## Organiser la collection et les favoris

- **Déplacer ou intervertir** — Sélectionne un véhicule, choisis **Déplacer**, puis va à la destination avec les flèches ou la croix directionnelle. Gauche et droite changent de page. Valide avec **A** ou **Entrée**. Sur une place libre, la voiture change de place. Sur une place occupée, les deux voitures échangent leurs positions. **B** ou **Retour arrière** annule.
- **Ajouter aux favoris** — Choisis cette action sur une fiche pour lui attribuer la première place libre parmi les **50 favoris**. Une **★** précède son nom dans la liste générale. Pour choisir directement sa place, ouvre les favoris et valide une case libre, puis sélectionne la voiture dans la liste générale.
- **Y** sur manette ou **F** au clavier bascule entre les deux listes. Les favoris ont cinq pages de dix places et leur propre ordre. Tu peux y utiliser les mêmes actions, y compris **Déplacer**, sans réorganiser la liste générale. Chaque fiche indique son numéro dans la liste générale.
- **Retirer des favoris** enlève seulement l’étoile et le raccourci. **Libérer l’emplacement** supprime la fiche dans les deux listes. Une vente suivie ou le remplacement par une autre voiture retire aussi le favori.

Pour échanger les places 14 et 6, sélectionne la voiture 14, choisis **Déplacer**, passe à la page précédente et descends de deux lignes. Valide **Intervertir** sur la ligne 06. Les voitures conservent leurs pièces, leur coffre, leur état *Sorti* et leur suivi de stationnement. Le tri et les favoris sont gratuits, même en mode immersif.

## Voir les sacs dans la liste

Dès la première ouverture après un chargement, la liste indique le nombre de sacs de butin sauvegardés à côté du nom du véhicule, par exemple *Manana (1977) - 1 sac dans le coffre*. Un sac contenant plusieurs objets compte une seule fois. Si le coffre est vide, seul le nom apparaît. La mention *Sorti* à droite indique que la voiture est en circulation. Elle disparaît au rangement.

Car Slots lit les fichiers texte `coffre-<identifiant>.glc` des emplacements affichés sans appeler de véhicule. Il vérifie le modèle, l’identifiant interne de la fiche et l’intégrité du fichier. Le compteur suit les sauvegardes du coffre, y compris après le retrait du dernier sac. Un chargement conservé uniquement en mémoire, un fichier absent ou invalide et les anciens relevés `.txt` ne produisent aucun compteur.

## Retrouver une voiture garée chez soi

Gare une voiture marquée *Sorti* sur une place libre de ton habitation et descends sans la ranger dans l’application. Laisse-la à l’arrêt au moins deux secondes avant de sauvegarder. Au prochain chargement, le jeu décide si la voiture réapparaît.

**Depuis la 1.0.5**, Car Slots cherche les voitures garées dès que tu reprends le contrôle de ton personnage, même téléphone fermé. Deux observations concordantes suffisent pour afficher *Sorti* sans monter à bord. Si la fiche indique *Stationné. Le jeu protège encore ce véhicule.*, Car Slots bloque une deuxième livraison et laisse le véhicule et son coffre intacts. Le rangement redevient disponible quand le jeu libère la voiture et que le mod confirme son identité.

Car Slots conserve la dernière position, le modèle, la plaque lisible et une empreinte des pièces dans `mods/GarageLibre/parking.glp`. L’ouverture de l’application relance la recherche. Si la voiture est visible, laisse la liste ouverte un instant pour la seconde vérification.

- Quand la plaque manque, Car Slots vérifie la place et les pièces. Il tient compte des doublons de pièces et ignore les traceurs.
- Près du dernier arrêt connu, si la plaque a changé, la voiture doit être à moins de 1,5 m de la position mémorisée, avec la même empreinte et la configuration de la fiche. Cette vérification exige un modèle unique dans la collection.
- Si le dernier arrêt mémorisé est ailleurs, le mod peut reconnaître une voiture proche du joueur par sa plaque et son empreinte complètes, sur le même niveau.
- Si le repère a disparu ou se trouve à plus de 14 m, la recherche de proximité démarre pendant les 30 premières secondes de jeu et reprend à l’ouverture de la liste. Le mod peut repérer une voiture protégée jusqu’à 30 m à la même hauteur. Pour le rattachement ordinaire par les pièces, approche-toi à moins de 12 m. Le modèle doit être unique dans ta collection et la voiture à l’arrêt, sans occupant. Elle doit posséder toutes les pièces de la fiche hors traceurs (au moins 64, avec au plus deux pièces supplémentaires). Si le coffre contient un sac sauvegardé ou que son fichier est illisible, le mod refuse le rattachement sur la seule base des pièces.
- Les véhicules personnels du jeu restent protégés. Si plusieurs voitures ou plusieurs fiches correspondent, le mod refuse le rattachement. Une nouvelle livraison remplace le repère de l’exemplaire précédent.

**Mise à jour depuis la 0.8.1** — Les anciennes fiches restent utilisables. Si une voiture était déjà garée avant la mise à jour, vérifie d’abord que tu as récupéré tout le butin de la fiche. Tu peux ensuite reprendre le volant et remplacer sa propre fiche à l’arrêt pour lancer le suivi sans créer de doublon. Ce remplacement réinitialise la sauvegarde du coffre. Pour les autres fiches, un appel normal suivi d’un stationnement suffit. Comme la collection, les positions sont partagées entre les sauvegardes de cette installation.

## Après le rangement

**Véhicule temporaire** — Si GTA VI garde en mémoire ta dernière voiture sans lui attribuer de garage, tu peux la ranger et la rappeler tout de suite. Car Slots vérifie son statut à l’ouverture de la fiche et à la validation. Le marqueur de la dernière voiture utilisée ne suffit plus à bloquer le rangement.

**Pour récupérer une voiture temporaire**, choisis *Appeler le véhicule* à pied. Car Slots garde l’exemplaire temporaire à l’écart même avec un coffre vide pour éviter que GTA VI le fasse réapparaître après sa suppression. Tant que le jeu le conserve, tu retrouves le même numéro. Si le jeu le décharge, la fiche permet une nouvelle livraison. Libérer ou remplacer la fiche rend l’ancien véhicule visible à l’endroit où tu l’as rangé s’il existe encore.

**Pour récupérer une voiture rangée avec son coffre**, ouvre sa fiche à pied puis choisis *Appeler le véhicule*. Car Slots déplace le véhicule initial avec son inventaire. Le numéro reste le même. Si la route est encombrée, réessaie sur un espace dégagé. Récupère la voiture avant de pouvoir remplacer ou libérer sa fiche.

**Après un rangement ordinaire**, la fiche redevient disponible dès la disparition du véhicule. Pendant 30 secondes, Car Slots vérifie si le jeu fait revenir **le même exemplaire**. Si la référence complète, le modèle, le personnage et les pièces concordent, le mod tente une seule fois de le ranger à nouveau. Les contrôles habituels restent actifs. Si la voiture est occupée, roule ou revient encore une fois, elle repasse en *Sorti* pour un rangement manuel.

Une nouvelle livraison sur cette fiche, son remplacement ou sa suppression met fin à la surveillance. Car Slots ne supprime jamais une voiture sur la seule base de son modèle ou de sa position. Si le jeu recrée le véhicule avec une nouvelle référence, le mod ne peut pas l’identifier avec certitude.

## Pose du véhicule

La voiture peut se poser immédiatement. Si elle reste suspendue, le mod réactive sa physique et sa gravité environ une seconde après sa création. Il vérifie d’abord que le sol est chargé et que la voiture est vide et immobile. Si elle reste au même endroit dans les airs pendant 350 ms supplémentaires, le mod lui donne une seule petite impulsion vers le bas. Ce réveil ne téléporte pas le véhicule. Si le sol tarde à se charger, la vérification se poursuit pendant les premières secondes.

## Options

Dans la liste, appuie sur **O** au clavier ou **X** sur une manette Xbox. Utilise ↑ et ↓ pour sélectionner une ligne et ← ou → pour changer la valeur. Le réglage est enregistré immédiatement dans `mods\GarageLibre\options.ini`. Retour arrière ou B ramène à la liste.

- **Langue** — Par défaut, *Jeu* utilise la langue renvoyée par GTA VI à l’ouverture du menu. Les 13 langues sont intégrées à l’ASI, y compris les deux variantes de l’espagnol et les deux écritures du chinois. Les noms commerciaux des véhicules proviennent du catalogue intégré à Car Slots. Les diagnostics techniques restent en français. Si la détection est incorrecte, sélectionne ta langue avec les flèches.
- **Enregistrement immersif** — Désactivé au départ. En mode gratuit, aucune consultation ni modification du portefeuille. Une fois l’option activée, chaque enregistrement sur une fiche vide est payant. **Remplacer une fiche occupée est gratuit. Libérer une place ne rembourse rien.** Une place libérée redevient payante. Les appels, rangements et passages à l’atelier restent sans frais supplémentaires du mod.
- **Retirer les véhicules vendus** — Désactivé par défaut. Active cette option pour recevoir un avertissement au choix de *Vendre* chez Pay ’n’ Spray ou à l’entrée chez un revendeur reconnu. Le jeu reste maître de la confirmation et du prix. Vide le coffre avant la vente. **Une vente confirmée libère la fiche et efface sa sauvegarde de butin**, même si le véhicule reste sur place chez le revendeur. Recharger une ancienne partie ne rétablit pas la fiche.
- **Aperçus personnalisés** — Affiche les photos de tes véhicules à la place des images du catalogue quand elles sont disponibles.
- **Application immersive** — Affiche Car Slots sur le téléphone quand tu l’ouvres depuis son icône. Ce choix est indépendant du paiement à l’enregistrement.
- **Détails de débogage** — Désactivé par défaut. Active cette option pour voir le numéro temporaire du véhicule et le bilan des pièces retrouvées dans les notifications. Les avertissements de sécurité et le journal ViceHook restent disponibles dans les deux modes.

Le mod croise la voiture suivie, l’interaction de vente et les statistiques de véhicules vendus du mode histoire. Une annulation, la disparition du véhicule ou un gain d’argent ordinaire ne suffisent pas. Si le magasin ou les compteurs ne sont pas reconnus, la fiche reste disponible. En cas de vente sans retrait automatique, vérifie le paiement et la fiche avant de libérer l’emplacement manuellement.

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

Le dictionnaire dédié `mods/loose/CarSlots/stream/carslots.ztd`, si tu l’utilises, garde la priorité. Quand `textureSwapAdd` est disponible, le mod remplace en mémoire l’icône générique du téléphone. Une autre extension qui utilise cette même texture peut aussi afficher la voiture rouge.

**Rendu Native de Vodka-continued** — Si le remplacement de texture échoue, Car Slots peut dessiner son logo sur l’écran du téléphone avec ViceHook 0.26.0 ou ultérieur. Le mod utilise la grille standard à quatre colonnes et suppose que Car Slots est la première application ajoutée après Réglages. Un autre mod qui réorganise la grille peut décaler le logo. Si la grille est illisible ou non prise en charge, le téléphone garde son icône par défaut. Aucun fichier du jeu n’est modifié.

Ferme le jeu avant de remplacer l’ASI. Dans `mods/ViceHook.log`, cherche *icône sur écran du téléphone active* et *grille du téléphone* pour le rendu de secours, ou *lectures de la tuile* pour le remplacement de texture. Vérifie aussi que le logo disparaît quand tu ouvres une autre application.

L’original est dans `assets\carslotsicon.png` du projet source. Les ressources `tile.bc7` et `logo.bgra` sont prêtes à compiler. Pour les régénérer, exécute `./pack-icon.ps1 -Vicerpf <chemin-de-vicerpf.exe> -Game <dossier-du-jeu>` avec [vicerpf 0.9.8](https://github.com/0x000NULL/vicerpf/releases/tag/v0.9.8), puis `build.cmd test`. Aucun chargeur complémentaire n’est nécessaire pour cette icône.

## Aperçus personnalisés · 1.2.0

Dans la liste, ouvre **Options** avec **X** ou **O**, puis active **Aperçus personnalisés** avec ← ou →. L’option est désactivée par défaut. La prise de vue utilise ViceHook et le moteur du jeu. Elle ne nécessite ni VISE ni ViceGaragePics. Évite de charger ViceGaragePics en même temps, car les deux mods utilisent la même caméra.

Sélectionne une voiture enregistrée et laisse sa fiche sélectionnée. La première prise peut durer plusieurs secondes et ralentir brièvement le jeu. Le studio crée une copie temporaire hors champ et tente de lui appliquer les pièces enregistrées. L’image est une reconstitution. Elle peut différer de la voiture en jeu pour la peinture, la plaque, les dégâts ou tout détail absent de la fiche.

- **PHOTO EN COURS…** — L’aperçu du catalogue reste visible pendant la préparation.
- **VÉHICULE ENREGISTRÉ** — La photo est prête. Elle remplace l’image du catalogue dans le même cadre. Cette légende ne change pas la propriété du véhicule dans le jeu.
- **PHOTO INDISPONIBLE · CATALOGUE** — La prise a échoué ou le moteur ne permet pas de la réaliser. Les autres actions de la fiche restent disponibles. Dans `mods/ViceHook.log`, cherche `[GarageLibre] studio` puis `mirror ready`, `start`, `copy ready`, `saved` ou `fallback`.

Le cache `mods/GarageLibre/photos/` contient les images `.csp` par identifiant interne. Les favoris et la liste normale partagent le cache. Le mod vérifie le modèle et la liste des pièces avant chaque réutilisation. Une photo périmée est recalculée à la prochaine sélection. Pour refaire toutes les photos, jeu fermé, déplace uniquement le sous-dossier `photos` hors du dossier du mod. Les coffres et la collection sont indépendants de ces fichiers.

## Aperçu et passage à l’atelier

**Suspect Native (1.0.6)** — Si le lanceur fournit `SUSPECT_NATIVE_GAME_DIR`, Car Slots vérifie que le dossier contient `data/ttdb/ui/ttdb_ui.ttpf` et transmet le chemin à ViceHook pour cette session de jeu. Les réglages existants `VICEHOOK_GAME_DIR`, `LARP_GAME_DIR` et `[vicerpf] game` dans `ViceHook.ini` gardent la priorité. Aucune variable Windows permanente ni aucun fichier de configuration ne sont modifiés.

Pour vérifier les aperçus, relance entièrement le jeu et sélectionne une voiture comme la Schafter S. Dans `mods/ViceHook.log`, cherche *dossier du jeu transmis à ViceHook* au démarrage, puis *previews: opened the game's UI texture store* à la première demande d’image.

**Depuis la 1.0.1**, Car Slots intègre les noms de 327 modèles, leurs catégories et les correspondances des aperçus dans `GarageLibre.asi`. Les anciennes fiches fonctionnent immédiatement. Kerosene et son fichier `vehicles.txt` ne sont plus utilisés. Les variantes d’un même modèle partagent son nom et son image.

En mode catalogue, sélectionne une fiche pour voir l’aperçu à droite. ViceHook charge l’image depuis les données du jeu. Sa peinture et ses accessoires peuvent différer de ceux de ta voiture. Sur le build 1.0.2.1 testé, 279 modèles ont une image de catalogue correspondante. Certains véhicules spéciaux, trains et remorques en sont dépourvus. Si le chargement échoue, Car Slots demande une vignette de secours quand ViceHook propose `thumbGet` et que vicerpf est disponible. Si les deux méthodes échouent, tu peux toujours appeler le véhicule. Pour un modèle absent du catalogue, la fiche affiche son identifiant hexadécimal.

Pour une voiture marquée *Sorti* que tu conduis, Car Slots tente de passer automatiquement le seul avertissement de perte d’argent lié à l’absence d’immatriculation. L’écran *Véhicule non enregistré* peut rester visible un instant. Avec une manette détectée et la version 0.33.0 de ViceHook (release `822d85ec`), le mod attend au moins 80 ms après la détection du texte puis simule un unique appui de 120 ms sur A. Cette fonction interne de ViceHook est vérifiée au démarrage. Si elle est indisponible ou si aucune manette n’est détectée, le mod utilise la commande native du jeu, qui peut être ignorée à l’atelier. Si tu appuies sur A ou B, si une autre confirmation apparaît ou si le délai est dépassé, il te laisse la main. Cette fonction est indépendante de l’option de retrait des véhicules vendus. Les confirmations de réparation, d’achat et de vente restent manuelles. Les voitures absentes de Car Slots conservent le comportement du jeu. Ce raccourci ne crée aucune immatriculation dans GTA VI.

Après un achat, **reprends le volant et roule quelques secondes à l’extérieur**. Attends la notification *Modifications enregistrées* avant de quitter la partie. Le mod compare les identifiants des pièces toutes les 0,6 seconde. Il attend au moins deux secondes de stabilité et un déplacement. Il ignore les changements d’ordre, les traceurs connus et les pièces de série supplémentaires déjà présentes à la livraison.

Le suivi commence à l’enregistrement de la voiture, à la fin de sa livraison ou quand elle est retrouvée après un chargement. Il suit l’exemplaire exact, pendant cette session. Si tu enregistres la même voiture dans deux fiches, seule la dernière se met à jour. La détection repose sur les pièces lues par ViceHook. Elle peut aussi enregistrer des modifications effectuées hors magasin. Un changement de plaque seule ne déclenche pas forcément de mise à jour.

Si l’atelier a recréé la voiture ou si tu ne vois aucune notification après un changement, arrête-toi au volant et choisis **Remplacer par le véhicule actuel** sur la bonne fiche. Utilise aussi cette commande si le rangement est annulé faute de pièces vérifiables. Une lecture vide, tronquée ou anormalement réduite peut empêcher la mise à jour automatique d’une fiche existante.

## Coffre et propriété

**Car Slots sauvegarde les sacs de butin reconnus par emplacement.** La restauration lors d’une nouvelle livraison est expérimentale. Utilise une partie de test et commence avec des objets de faible valeur. La collection et les coffres sont partagés entre Jason, Lucia et toutes les sauvegardes de cette installation. Charger une ancienne partie ne ramène pas les coffres à une date antérieure.

### Sauvegarde et restauration des sacs

- **Après un dépôt, un retrait ou une vente**, laisse la voiture sortie et attends environ deux secondes après la fin de l’interaction. Car Slots attend deux lectures identiques du coffre. Ouvrir la fiche ou ranger le véhicule déclenche aussi une lecture immédiate. Le mod enregistre les changements de quantité et un coffre vidé.
- **Après un chargement de partie ou un redémarrage**, approche-toi de la voiture si le jeu l’a conservée sur sa place. Si elle était rangée, utilise *Appeler le véhicule*. Laisse le temps au jeu de créer le coffre. Le mod vérifie le modèle, l’inventaire et les places disponibles. Il recrée chaque sac à sa place puis y dépose les objets. Il relit chaque ajout avant de poursuivre. Attends *Sacs restaurés. Vérifie le coffre.* avant de retirer le sac.
- **Si la restauration reste en attente**, approche-toi, ouvre le coffre et vérifie son contenu. Referme-le et attends quelques secondes. Car Slots ne force pas la fusion avec un autre chargement. En cas de résultat incertain, il suspend les ajouts pour cet exemplaire et conserve le fichier. Vérifie le coffre avant toute nouvelle opération.
- **Limites** — Trois types de sacs, seize types de butin, jusqu’à 99 unités de chaque type par sac. Les armes, les consommables aléatoires et les autres objets non reconnus ne sont pas recréés. Un sac non pris en charge empêche la sauvegarde partielle du coffre. Récupère le butin avant de remplacer ou de libérer une fiche, car cela réinitialise le coffre associé.

Les données sont dans `mods\GarageLibre\coffre-1.glc` pour la fiche d’identifiant interne 1. Cet identifiant reste fixe quand tu déplaces le véhicule. Il peut donc différer de la position affichée. Laisse les noms des fichiers inchangés. Le fichier contient le numéro, le modèle et les types, quantités et places des sacs et objets. Les références temporaires restent en mémoire. Une version précédente peut se trouver dans `coffre-1.glc.bak`. Il n’y a pas de retour automatique à cette copie, pour éviter de faire réapparaître du butin vendu. Pour sauvegarder tes données, copie tout le dossier `mods\GarageLibre` jeu fermé.

### Conservation pendant la session

**Alerte au rechargement** — Quand un exemplaire rangé disparaît, Car Slots compare le coffre relevé au rangement avec le fichier `.glc` de sa fiche. Si le modèle, les places, les sacs et les quantités correspondent, la fiche redevient disponible sans notification. Le journal indique *coffre vérifié sur disque*. Au prochain appel, le mod restaure les sacs comme d’habitude.

Si GTA VI n’a pas encore créé l’inventaire de la voiture, Car Slots le vérifie à la sélection puis à la confirmation. En l’absence de chargement observé ou sauvegardé, il garde la voiture à l’écart sans alerte de perte au rechargement. Si un sac apparaît entre les deux contrôles, le rangement est annulé.

Si la lecture est incertaine, que le contenu est incompatible ou que le fichier manque, est illisible ou a changé, une alerte indique le numéro de l’emplacement. Dans `ViceHook.log`, cherche *coffre non garanti*. La fiche et les éventuels fichiers de coffre sont conservés.

Lorsqu’un objet est détecté dans le coffre, le mod garde l’exemplaire immobilisé, invisible et sans collision, puis le déplace à la prochaine demande. Cette précaution peut aussi s’appliquer à une voiture dont l’inventaire est illisible. Si le moteur refuse la mise de côté, Car Slots annule le rangement. Si le jeu détruit le véhicule pendant son rangement, le mod perd le lien. Les objets importants restent plus sûrs dans un véhicule personnel enregistré par GTA VI.

Si le jeu réactive l’affichage ou les collisions d’un véhicule rangé, Car Slots tente de le masquer à nouveau sans le déplacer ni recréer son coffre. La voiture doit être restée sur place, vide et toujours sous le contrôle du mod. Si un coffre a été relevé au rangement, le mod vérifie aussi qu’il est identique. Après trois tentatives en dix secondes ou si un contrôle échoue, le mod rend la voiture accessible et demande de vérifier le coffre.

Pour une voiture ordinaire sans statut temporaire, Car Slots retire le véhicule si le coffre est reconnu et vide. L’appel suivant génère une copie et le jeu peut y placer des objets aléatoires.

- **Équipement** — Sors du véhicule et attends deux secondes à l’arrière. Sur une voiture compatible, cherche l’option *Équipement* (*Loadout*) pour changer d’armes ou de tenue. Sur les motos, essaie les armes. Le mod vérifie les fonctions du jeu avant l’activation et ne modifie pas les caractéristiques communes à tout un modèle. Les véhicules sans coffre utilisable, certains utilitaires et les modèles atypiques peuvent ne proposer aucune interaction.
- **Véhicule personnel du jeu** — Car Slots vérifie le lien du véhicule avec l’inventaire d’un personnage et les icônes de véhicule personnel ou temporaire. Lorsqu’il détecte une voiture personnelle, la fiche affiche *Enregistré par le jeu · Protégé*. Pour cet exemplaire, Car Slots laisse le coffre au jeu et refuse le déplacement et le rangement. Tu peux libérer la fiche sans supprimer la voiture. Les autres véhicules ne reçoivent aucune immatriculation officielle de Car Slots. Le scanner, la revente et les garages du scénario gardent leurs règles.
- **Sacs de butin** — L’accès à l’équipement et le dépôt d’un sac utilisent des interactions distinctes. Vérifie le retrait du sac et la vente chez le revendeur. Car Slots n’emprunte aucun coffre de Jason ou de Lucia.

### Relevé du coffre

Ouvrir la fiche d’un véhicule sorti déclenche une lecture de son inventaire. Car Slots exige que le jeu confirme le lien avec cet exemplaire précis. Lorsqu’il peut lire les objets, il écrit un relevé dans `mods\GarageLibre\coffre-1.txt` pour la fiche d’identifiant interne 1. Le fichier indique le modèle, les identifiants de type, les quantités et la hiérarchie. La profondeur 0 correspond aux conteneurs racines. La dernière section permet de comparer la lecture précédente du même exemplaire si elle existe. Le fichier peut être ancien si le véhicule a changé ou si la lecture a échoué. Vérifie le modèle et les lignes *coffre* dans `mods\ViceHook.log`.

**Le relevé .txt sert au diagnostic.** Car Slots ne l’importe pas automatiquement. Un fichier .glc illisible, modifié pendant la restauration ou associé à une autre voiture bloque la synchronisation. Dans le journal, cherche *coffre persistant #1* pour le premier emplacement, puis *sauvegarde vérifiée*, *restauration prévue*, *restauration vérifiée* ou la raison du refus. Le numéro indiqué après *coffre persistant* désigne la fiche, indépendamment du numéro de l’exemplaire sorti.

## Installation

**Depuis la 1.1.0** — Jeu fermé, sauvegarde le dossier de données et remplace uniquement `GarageLibre.asi`. Le format de ta collection reste identique.

**Mise à jour depuis une version 1.0.x ou antérieure** — Jeu fermé, copie le dossier complet `mods\GarageLibre` à part avant de remplacer l’ASI. La 1.3.0 lit les 100 anciennes fiches dans leur ordre initial. La première écriture de la collection, y compris un changement de favori, enregistre `vehicules.gl` au nouveau format. Pour revenir à l’ancienne version, rétablis ensemble son ASI et la copie du dossier. Tu retrouveras l’état de la collection au moment de la copie.

1. Ferme le jeu. Pour les premiers essais, garde une sauvegarde de jeu séparée et utilise une voiture ordinaire en mode libre.
2. Copie uniquement `GarageLibre.asi` dans le dossier `mods` qui contient déjà `ViceHook.dll`, à côté de `Kerosene.asi` si tu l’utilises. Choisis l’installation que tu lances, par exemple `Vodka-continued\mods`, `Vodka\mods` ou `Suspect\Suspect\mods`. L’ASI se trouve dans `dist` après compilation ou à la racine du ZIP prêt à tester.
3. Vérifie que le chargement des mods natifs et ViceHook restent activés dans ton lanceur. Lance une partie et ouvre le téléphone une fois en jeu. Si tu avais déjà le téléphone ouvert, ferme-le puis rouvre-le.

Conserve ta DLL ViceHook actuelle. Pour les noms et les aperçus du catalogue, il suffit d’installer `GarageLibre.asi` avec ViceHook. Si Kerosene est déjà installé, tu peux le garder.

## Vérifications conseillées

Active **Application immersive** depuis le téléphone. Vérifie le cadrage des dix lignes, les photos de deux véhicules, le passage aux favoris, le changement de page, puis le retour à l’accueil. Rouvre depuis l’icône, vérifie que le choix est mémorisé et compare avec le raccourci **Fin**.

Pour la 1.3.0, garde une copie de `mods\GarageLibre` et utilise une voiture de faible valeur sur une partie de test.

1. Gare-la chez toi, laisse-la deux secondes à l’arrêt et recharge ta partie. Vérifie le statut *Sorti* près de la place, puis range la voiture. Un seul exemplaire doit apparaître au prochain appel. Recharge ensuite la même sauvegarde, approche-toi de la voiture sans en demander une autre et ouvre la liste. Pour une voiture unique et un coffre vide, vérifie le retour du statut *Sorti* et l’absence d’alerte de coffre.
2. Entre dans l’atelier avec cette voiture en bon état et relâche les commandes. L’avertissement doit passer seul. Refais le test avec une voiture absente de Car Slots et non enregistrée par le jeu. Cette fois, l’écran doit attendre ton choix. Les achats et les réparations doivent toujours attendre ta confirmation.
3. Active *Retirer les véhicules vendus*. Chez Pay ’n’ Spray, choisis *Vendre*, lis l’avertissement et annule. Vérifie que la fiche est intacte. Recommence et confirme, puis vérifie le paiement et la libération de la fiche.
4. Répète chez un revendeur avec une autre voiture et un coffre vide. Vérifie que l’avertissement apparaît dès l’entrée et que la vente libère la fiche même si le véhicule reste visible. Désactive ensuite l’option et vérifie qu’une vente conserve la fiche.

Pour tester le statut temporaire, conduis une voiture de Car Slots sans l’attribuer à un garage. Descends, range-la puis rappelle-la immédiatement. Vérifie son numéro et l’absence de doublon. Refais l’essai avec un sac dans le coffre. Sur une voiture personnelle enregistrée par le jeu, ouvre seulement la fiche et vérifie que la protection reste affichée.

Pour tester deux exemplaires du même modèle, appelle les deux voitures. Dépose un sac dans la seconde, range-la et prends le volant de la première. Attends une vingtaine de secondes. Vérifie que la seconde est toujours rangée, puis appelle-la à pied et contrôle son numéro et le contenu du coffre.

Pour vérifier les coffres, commence avec une berline ordinaire.

1. Enregistre la voiture, dépose un sac dans son coffre et note les quantités. Ouvre la fiche, vérifie la confirmation de sauvegarde sur disque puis range la voiture. Fais-la revenir pendant la même session et vérifie les quantités.
2. Range la voiture et recharge ta partie. Avant de l’appeler, vérifie que son nom indique un sac et que la colonne de droite est vide. Si le coffre a été sauvegardé sur disque, vérifie que l’ancien message *Vehicle unavailable. Record kept.* n’apparaît plus au chargement. Appelle le même emplacement, attends la restauration et vérifie le contenu. Répète après un redémarrage complet. Essaie aussi deux voitures du même modèle sur deux fiches différentes.
3. Retire ou vends le contenu d’un sac, attends la mise à jour du coffre et rouvre la fiche. Après un nouvel appel dans une autre session, vérifie que les objets retirés ne reviennent pas. En cas d’écart, garde le journal et les fichiers .glc, .glc.bak et .txt de la fiche concernée.
4. Sur une voiture déjà enregistrée par le jeu et suivie par Car Slots, vérifie le statut protégé et l’absence de déplacement.

Teste d’abord Car Slots dès la première ouverture du téléphone, sans passer par une autre application. Ferme le téléphone alors que Car Slots est sélectionné, rouvre-le et vérifie que les autres icônes fonctionnent normalement.

Pour vérifier les commandes, ouvre Car Slots depuis le téléphone et appuie sur **X** pour ouvrir puis refermer les options. Vérifie que les notifications restent fermées. Quitte Car Slots et vérifie que **X** ouvre à nouveau les notifications du téléphone. Sur une fiche vide, vérifie les deux choix *Annuler* et *Payer et enregistrer*, puis compare le tarif en espèces et sur BuckMe.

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
| Basculer entre tous les véhicules et les favoris | F | Y |
| Modifier une option | ← / → | Croix gauche / droite |
| Choisir une ligne ou une action | ↑ / ↓ | Croix haut / bas |
| Changer de page | ← / → | Croix gauche / droite |
| Valider | Entrée | A |
| Revenir ou fermer | Retour arrière | B |

Ferme le menu Kerosene et la console ViceHook avant d’utiliser Car Slots. En cas de conflit de commandes sur le téléphone, ferme-le et utilise **Fin** à pied.

## Ce qui est conservé

La fiche contient la clé du modèle sur 64 bits et les identifiants des pièces que ViceHook a pu lire. Hors rangement avec coffre, l’appel crée un **nouvel exemplaire** et tente de remettre les pièces enregistrées. Le bilan de livraison exclut les traceurs.

Le bilan des pièces compte les identifiants retrouvés. Même si tous sont présents, des pièces d’usine supplémentaires ou une variante différente peuvent modifier le résultat. Plaque personnalisée, objets hors des sacs reconnus, carburant, dégâts, numéro de série, statut de propriété et historique du véhicule ne sont pas sauvegardés par le mod. Les règles du jeu continuent à déterminer si une copie peut entrer dans un garage. Le contrôle des obstacles est indicatif. Privilégie voitures et motos, loin du trafic, des intérieurs, des ponts et des missions.

## Fichiers et diagnostic

- **Stockage** — `mods\GarageLibre\vehicules.gl` apparaît au premier enregistrement. Chaque dossier de mods a sa propre liste. Le mod ne lit ni ne modifie les fichiers de sauvegarde de GTA VI. Le jeu peut sauvegarder les conséquences de tes actions.
- **Secours** — À partir de la deuxième écriture, `vehicules.gl.bak` contient la version précédente. Si le fichier principal est illisible, le mod passe en lecture seule et tente d’utiliser cette copie. Jeu fermé, garde à part les deux fichiers avant de **copier** une version valide sous le nom `vehicules.gl`. Ne modifie pas le contenu à la main.
- **Journal** — Dans `mods\ViceHook.log`, recherche `[GarageLibre]` et `Car Slots v1.3.0` puis `catalogue intégré=327`. Les lignes *statut #* indiquent la référence du véhicule, son marqueur, son lien d’inventaire et ses icônes. Cherche ensuite *rangement temporaire* et *déplacement* pour comparer les numéros. Pour le stationnement, cherche *stationnement enregistré*, *stationnement recherche*, puis *stationnement retrouvé*, *stationnement détecté en lecture seule*, *stationnement libéré par le jeu* ou *stationnement ignoré*. En cas de réapparition, les lignes *rangement maintenu* et *rangement avec coffre interrompu* précisent la fiche, la référence, la visibilité, les collisions et, en cas d’annulation, la cause. En magasin, relève les lignes *atelier texte véhicule non enregistré*, *atelier continuer manette A*, *pad press over*, *atelier continuer natif* ou *atelier continuer annulé*, *atelier dialogue*, *atelier sélection*, *vente suivi*, *vente contact*, *vente confirmation ouverte* et *vente confirmée*. Pour un paiement, cherche *BuckMe disponible*, *BuckMe emplacement*, *BuckMe confirmé* ou *BuckMe suspendu*. Pour vérifier un rangement, compare les numéros et références des lignes *véhicule enregistré sorti*, *copie*, *rappel*, *réapparition* et *second rappel confirmé*. Pour une voiture qui reste en l’air, relève les lignes *placement distance*, *réveil physique*, *impulsion de descente* ou *en attente du sol*. Pour les autres fonctions, relève les lignes *atelier #*, *aperçu indisponible*, *placement refusé*, *rappel refusé*, *Rangement annulé*, *traceur* et les éventuelles lignes `spawnVehicle`. Les tests hors jeu simulent les fonctions du jeu. L’affichage, le passage en magasin et les réactions du jeu restent à vérifier en partie.
- **Retrait** — Jeu fermé, retire `GarageLibre.asi` du dossier des mods. Tu peux conserver le dossier `GarageLibre` pour retrouver tes emplacements plus tard.

## Développement

Dans le projet source, lance `build.cmd` avec Visual Studio 2022 ou Build Tools, C++ x64 et un SDK Windows 10 ou 11. `build.cmd test` recompile puis charge l’ASI dans un simulateur qui vérifie les événements, les menus, les fichiers et les appels de livraison. **Ne copie rien de `.build\sim` dans le jeu.** La DLL de ce dossier est une doublure réservée aux tests.

Références techniques

- [Real Garages VI de korpsicle](https://github.com/korpsicle/real-garages-vi), [recherches sur les coffres](https://github.com/korpsicle/real-garages-vi/blob/ef48274cb3e1dba2288c7ef6d0a94d4ed13cc03c/docs/research/trunk-stash.md) et [activation du menu d’équipement](https://github.com/korpsicle/real-garages-vi/blob/ef48274cb3e1dba2288c7ef6d0a94d4ed13cc03c/plugin/rgvi_loadout.cpp). Adaptation sous licence MIT, voir `LICENSE-Real-Garages-VI.txt`. Ni Real Garages VI ni VISE ne sont nécessaires.
- [Catalogue ragetools/vi-natives](https://github.com/ragetools/vi-natives/tree/main/natives/INVENTORY) pour les appels de lecture des inventaires de la version Xbox Series 1.0.2.1. La détection des berlines utilise aussi les catégories du catalogue intégré, le test du type 0 et la présence d’un agencement de coffre.
- [Retrait BuckMe de VISE par Mikamari](https://github.com/letilav0/VISE/pull/403), [code adapté](https://github.com/letilav0/VISE/blob/55d46f99bba3b9fd47bdf99e0f54cf17b2fecd41/core/src/cash.cpp) et [structures](https://github.com/letilav0/VISE/blob/55d46f99bba3b9fd47bdf99e0f54cf17b2fecd41/core/include/vise/cash.hpp). Licence dans `LICENSE-VISE.txt`. [API des comptes de ViceHook](https://github.com/0x000NULL/vicehook/blob/cbb1ffc13505b13a19630be9bc5f096bd3e6343a/sdk/inc/main.h).

- [Langues prises en charge par Rockstar](https://store.rockstargames.com/game/buy-gta-vi?drm=PlayStation) et [évolutions du SDK ViceHook](https://github.com/0x000NULL/vicehook/blob/main/CHANGELOG.md) pour le portefeuille et les textures de téléphone.
- [Tarifs d’enregistrement](https://gtadojo.com/vehicles/prices), [relevés de scan](https://meowdb.com/gta6/vehicles), [catalogue GTA Base](https://www.gtabase.com/gta-6/vehicles/) et [scans de la Hustler](https://leonidainsights.com/en/world/vehicles/vapid-32-hustler/). Les montants sont rapprochés des identifiants locaux du jeu dans `src/fees.hpp`.

- [Chargement des mods Vodka](https://github.com/skuza-oss/vodka#mods)
- [SDK ViceHook fourni avec Kerosene 0.13.1-alpha](https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/sdk/vicehook), sous licence MIT. Les noms et signatures du GTA VI NativeDB de ScriptHook VI sont sous licence CC BY 4.0. Les mentions d’origine sont fournies avec le SDK et le paquet.
- [Événements du téléphone relevés par ViceHook](https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/docs/compat/larp-20261219-l2-phone-read.txt) et [code de référence](https://github.com/0x000NULL/vicehook/blob/a91d04538361aacdb3ab553ce732d128ee76a3dd/src/flow.cpp). La gestion de la fermeture et la légende suivent l’[exemple PhoneApp de ViceHook](https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/examples/phone-app/src/plugin.cpp).
- [Kerosene](https://github.com/ACDevkit/Kerosene/tree/732dd890f33b16819bf4bd81edee52bba9d55f87/src) pour les clés de modèle, la suppression d’une entité et les [identifiants de traceurs](https://github.com/ACDevkit/Kerosene/blob/732dd890f33b16819bf4bd81edee52bba9d55f87/src/trackers.cpp). Le tableau dans `src/catalog.hpp` reprend les noms et les catégories de `vehicles.txt` de [Kerosene 0.15.0-alpha](https://github.com/ACDevkit/Kerosene) sous licence MIT, avec les crédits ViceViewerVI / OpenVI-CE. Voir `LICENSE-Kerosene.txt`. Les images du jeu restent sur l’installation du joueur.
- [ViceGaragePics de ViceGarage](https://github.com/vicegarage/ViceGaragePics/tree/393870c943b8a8020c39c5199b17ecb860d028e4), licence MIT. Adaptation de la caméra secondaire, du studio, de l’éclairage et du détourage pour les fiches Car Slots. Voir LICENSE-ViceGaragePics.txt dans la distribution.
- [Aperçus Kerosene 0.14.2-alpha](https://github.com/ACDevkit/Kerosene/blob/v0.14.2-alpha/src/vpreview.cpp) pour les noms des images et leurs exceptions. [SDK ViceHook](https://github.com/0x000NULL/vicehook/blob/ee5d52a/sdk/inc/main.h) pour les images, les vignettes et les pièces.
- [Coffres de Save Garage](https://github.com/NotHGM/save-garage#trunks) pour la structure des coffres des voitures enregistrées dans la sauvegarde du jeu.
- [Transactions d’inventaire de ViceHook](https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/src/spawn.cpp#L685-L741) d’Ethan Aldrich, sous licence MIT. Adaptation pour cibler le coffre du véhicule dans le jeu 1.0.2.1. Voir la licence de ViceHook fournie.
- [Gestion des commandes de manette par ViceHook](https://github.com/0x000NULL/vicehook/blob/822d85ec/src/input.cpp) et [commande pad de la console](https://github.com/0x000NULL/vicehook/blob/822d85ec/src/console.cpp) sous licence MIT.
- [Gestion des dialogues de ViceHook](https://github.com/0x000NULL/vicehook/blob/6ae555e29313f30c34d3688b5dc26e7fbcd0ff2e/src/pause.cpp) sous licence MIT, [catalogue vi-natives](https://github.com/ragetools/vi-natives) pour les événements des magasins et [Save Garage](https://github.com/NotHGM/save-garage) pour les compteurs de revente documentés dans `engine/fencing.py`.
- [Essais d’enregistrement en mode histoire, Menyoo DX12](https://github.com/joeplenty/menyoo-dx12/issues/63) pour les limites du statut de propriété appliqué à une entité.
