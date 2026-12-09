# TAB-Géoloc

Aide au déplacement pour personne aveugle, avec un **M5Stack Tab5** porté sur le torse et des **balises Bluetooth (BLE)** posées dans un bâtiment.
Le Tab5 écoute les balises, décide par **réseau de neurones** si un obstacle est LOIN, PROCHE ou TRÈS PROCHE, repère la **zone** où se trouve l'usager (un couloir pour nos essais) et le prévient par des **bips** et une **voix**.

Projet SEE5 – ISTY (démarche SysML) · Formateur : M. LATRACHE
Équipe : **Samy SERRAKH**, **Ismaël BENREZZOUG**, **Steffy ANNICK** (supervision web)

| Démo obstacle | Démo couloir |
|---|---|
| [![Démo obstacle](docs/videos/demo_obstacle_apercu.jpg)](docs/videos/demo_obstacle.mp4) | [![Démo couloir](docs/videos/demo_couloir_apercu.jpg)](docs/videos/demo_couloir.mp4) |
| on avance vers la balise OBSTACLE : LOIN → OBSTACLE, bip puis voix « Obstacle ! » | on passe près de la balise ZONE : « Vous êtes dans le couloir », puis on ressort |

## Sommaire

1. [Avancement](#avancement)
2. [Diagrammes d'architecture (hardware / software)](#diagrammes-darchitecture)
3. [Codes sources (un code par device)](#codes-sources)
4. [Script Python et notebook Jupyter](#script-python-et-notebook-jupyter)
5. [Spécifications radio](#spécifications-radio)
6. [Utilisation](#utilisation)
7. [Partie IA : niveau de danger](#partie-ia--niveau-de-danger)
8. [Détection de la zone (couloir)](#détection-de-la-zone-couloir)
9. [Interfaces du Tab5](#interfaces-du-tab5)
10. [Dépannage](#dépannage)
11. [Limites et suite](#limites-et-suite)
12. [Organisation du dépôt](#organisation-du-dépôt)

## Avancement

| Étape | Contenu | État |
|---|---|---|
| 1. Fiche projet SysML | Exigences, cas d'utilisation, diagrammes, budget (`docs/fiche_projet/`) | Fait |
| 2. Spécifications radio | Spec Wi-Fi (liaison entre 2 Tab5) et spec BLE (balises → Tab5), notes de justification, schémas bloc | Fait |
| 3. Prototype Wi-Fi | 2 Tab5 en Wi-Fi : mesure du RSSI, interface « GPS rétro » | Fait |
| 4. Balises BLE | 2 ESP32 qui émettent une trame iBeacon (ZONE et OBSTACLE) | Fait |
| 5. Tab5 récepteur BLE | Bip « radar de recul », direction de l'obstacle (gyroscope), voix | Fait |
| 6. IA : niveau de danger | Collecte de 1 455 mesures, comparaison de 50 réseaux, réseau embarqué sur le Tab5 | Fait (4/12) : 84,6 % de bonnes décisions |
| 7. Zone (couloir) | Entrée / sortie du couloir annoncée à la voix, bandeau à l'écran | Fait (4/12), testé en vidéo |

## Diagrammes d'architecture

### Hardware

![Architecture matérielle](docs/schemas/architecture_hardware.png)

Câblage : chaque balise est seulement alimentée en 5 V par USB (batterie externe ou PC). La balise OBSTACLE (ESP-32U) reçoit son antenne externe 2,4 GHz par un câble U.FL → SMA. Le Tab5 est relié au PC en USB-C pour le téléversement, la récupération des mesures et les captures d'écran ; en démonstration il tourne sur sa batterie.

### Software

![Architecture logicielle](docs/schemas/architecture_software.png)

Les sources des diagrammes sont dans `docs/schemas/hw.dot` et `sw.dot` (Graphviz).

## Codes sources

**Un code par device** (version utilisée pour la démonstration) :

| Device | Code | Rôle |
|---|---|---|
| ESP32 – balise ZONE | [`balises/Samy_Balise_ZONE/Samy_Balise_ZONE.ino`](balises/Samy_Balise_ZONE/Samy_Balise_ZONE.ino) | trame iBeacon, major = 1, +3 dBm, toutes les 100 ms |
| ESP32 – balise OBSTACLE | [`balises/Steffy_Balise_OBSTACLE/Steffy_Balise_OBSTACLE.ino`](balises/Steffy_Balise_OBSTACLE/Steffy_Balise_OBSTACLE.ino) | même trame, major = 2 |
| Tab5 | [`ia/Tab5_IA_v2/Tab5_IA_v2.ino`](ia/Tab5_IA_v2/Tab5_IA_v2.ino) (+ `modele.h`, `voix.h`) | réseau de neurones, détection du couloir, écran, bips et voix |

Autres programmes du Tab5, gardés pour suivre la démarche :

| Code | Rôle |
|---|---|
| `ia/Tab5_Collecte/Tab5_Collecte.ino` | prise de données (boutons de distance, mémoire LittleFS) |
| `ia/Tab5_IA_v1/Tab5_IA_v1.ino` | rendu 1 : niveau + probabilités du réseau à 4 infos |
| `tab5_ble/Ismael_Tab5/Ismael_Tab5.ino` | version sans IA : bip « radar », direction de l'obstacle au gyroscope |
| `prototypes/` | premiers essais Wi-Fi entre 2 Tab5 |

## Script Python et notebook Jupyter

- [`ia/analyse_reseau.py`](ia/analyse_reseau.py) : récupère les mesures du Tab5, compare les réseaux, exporte `modele.h` (poids + seuils du couloir), téléverse les programmes, fait les captures d'écran du Tab5.
- [`ia/analyse_reseau.ipynb`](ia/analyse_reseau.ipynb) : la même analyse expliquée pas à pas, avec ses résultats (RSSI selon la distance, comparaison des entrées, matrice de confusion, pourquoi la balise ZONE est retirée du réseau, seuils du couloir).
- Mesures brutes : [`ia/mesures/mesures_tab5.csv`](ia/mesures/mesures_tab5.csv) (session ; temps ; distance ; det1 ; rssi1 ; det2 ; rssi2 ; heure ; température).

## Spécifications radio

Documents complets (version 2.0, même mise en page que le rapport) dans [`docs/specs/`](docs/specs/) : spécification Word et Excel + notes de justification, pour la liaison BLE (système final) et la liaison Wi-Fi (premier prototype).

| Paramètre | Valeur |
|---|---|
| Bande | 2400 – 2483,5 MHz (BLE, annonces sur les canaux 37/38/39 : 2402, 2426, 2480 MHz) |
| Trame | iBeacon non connectable : UUID du projet, major = type (1 zone, 2 obstacle), minor = numéro |
| Puissance balise | +3 dBm conduit (PIRE ≈ +5 dBm), bien sous la limite de 20 dBm PIRE (ERC/REC 70-03 annexe 3) |
| Période d'annonce | 100 ms |
| Modulation | GFSK, 1 Mbit/s |
| Récepteur | Tab5 (ESP32-C6), scan passif, sensibilité −98 dBm |
| Normes | ETSI EN 300 328, EN 301 489-1/-17, EN 62368-1, EN 62479 (faible puissance, pas de mesure de DAS) |

## Utilisation

Windows, double-clic dans `ia/` :

| Script | Rôle |
|---|---|
| `0_installer.bat` | installe les bibliothèques Python (une seule fois) |
| `1_envoyer_collecte_sur_Tab5.bat` | compile et envoie le programme de collecte sur le Tab5 |
| `2_enregistrer_mesures.bat` | récupère les mesures gardées dans la mémoire du Tab5 |
| `3_entrainer_reseau.bat` | compare les réseaux, entraîne le meilleur, crée `modele.h` et les graphiques |
| `4_envoyer_IA_rendu1_sur_Tab5.bat` | envoie le rendu 1 (version de test avec les probabilités) |
| `5_envoyer_IA_finale_sur_Tab5.bat` | envoie le rendu final |
| `6_captures_ecran_Tab5.bat` | enregistre les images de l'écran du Tab5 (dossier `captures/`) |
| `diagnostic_usb.bat`, `arreter_enregistrement.bat` | aide au dépannage (voir [TROUBLESHOOTING.md](TROUBLESHOOTING.md)) |

Prérequis : Arduino IDE 2 avec le paquet de cartes M5Stack (3.3.x), les bibliothèques M5Unified et M5GFX, et Python 3. Les balises se programment depuis l'Arduino IDE (carte « ESP32 Dev Module »).

## Partie IA : niveau de danger

Le réseau de neurones décide du **niveau de danger** : `LOIN`, `PROCHE` ou `TRES PROCHE`.

> **Comment fonctionne notre IA, en 5 diapos** (collecte avec le Tab5, contenu du réseau, apprentissage, test, mise dans le Tab5) : [`docs/presentation/TAB-Geoloc_IA_Fonctionnement.pptx`](docs/presentation/TAB-Geoloc_IA_Fonctionnement.pptx)

**Entrées étudiées (4 informations, 2 par balise) :** balise détectée (1/0) et RSSI filtré. Le rendu final garde les 2 infos de la balise OBSTACLE pour le réseau ; les 2 infos de la balise ZONE servent à la détection du couloir.
**Paramètres testés en plus :** l'heure (codée en sinus/cosinus) et la température.

**Démarche « ad hoc » (environnement connu) :** on mesure dans la salle réelle à des distances connues de la balise OBSTACLE (0,5 / 1 / 1,5 / 2 / 2,5 / 3 / 3,5 / 4 m, 3 enregistrements chacune), puis le programme `analyse_reseau.py` :
1. compare **50 configurations** (5 jeux d'entrées × 5 architectures × 2 activations) ;
2. évalue chaque réseau sur des **enregistrements jamais vus** (validation croisée par enregistrement) ;
3. garde le meilleur (le plus petit à précision égale) et l'exporte en C dans `ia/Tab5_IA_v2/modele.h` (le rendu 1 garde son ancien modèle à 4 infos).

Le calcul du réseau en C sur le Tab5 a été vérifié sur le rendu 1 : mêmes probabilités qu'en Python (écart < 0,000002).

![Protocole de mesure](docs/photos/prise_de_mesures.jpg)

![RSSI selon la distance](docs/schemas/rssi_distance.png)

### Résultats sur nos mesures (4 décembre 2026)

24 enregistrements de 15 s (8 distances × 3 tours) : 1 455 mesures. Niveaux : TRÈS PROCHE = 0,5 et 1 m, PROCHE = 1,5 et 2 m, LOIN = 2,5 à 4 m.

| Jeu d'entrées | Meilleure précision |
|---|---|
| Balise obstacle seule (det + RSSI) | 85,6 % — **réseau retenu (rendu final) : 2 → 8 → 8 → 3, relu, 123 paramètres, 84,6 %** |
| 4 infos (det + RSSI) | 85,9 % — réseau du rendu 1 : 4 → 4 → 3, relu, 35 paramètres |
| 4 infos + heure | 88,0 % |
| 4 infos + heure + température | 88,5 % |
| 4 infos + température | 80,8 % |

L'heure et la température semblent aider, mais c'est un **piège** : les distances ont été mesurées dans l'ordre (0,5 m → 4 m) et le Tab5 refroidissait pendant la collecte. Le réseau apprendrait « tard = loin » et « froid = loin », ce qui est faux en utilisation réelle. On ne les garde donc pas.

**Pourquoi le rendu final n'utilise plus la balise ZONE dans le réseau :** pendant la collecte la balise ZONE ne bougeait pas, et le réseau à 4 infos s'est servi de son RSSI. Testé hors des valeurs apprises, il répondait « TRÈS PROCHE » dès qu'on s'approchait de la balise ZONE, et « LOIN » si elle n'était pas captée, même collé à l'obstacle. Comme la balise ZONE sert maintenant à repérer le couloir, le réseau ne garde que la balise OBSTACLE (−0,3 point seulement) ; les 2 infos de la balise ZONE servent à la détection de zone.

![Comparaison des réseaux](ia/resultats_reels/comparaison.png)
![Matrice de confusion](ia/resultats_reels/matrice_confusion.png)

Les erreurs du réseau portent surtout sur des niveaux voisins (PROCHE pris pour LOIN). 7 mesures TRÈS PROCHE sur 362 sont classées LOIN.

## Détection de la zone (couloir)

La balise ZONE est placée dans le couloir. On réutilise les mêmes mesures : on est **dans le couloir à moins de 4 m** de la balise (la plus grande distance mesurée).
- entrée si le RSSI de la balise ZONE dépasse le **RSSI médian mesuré à 4 m (−50,6 dBm)** ;
- sortie s'il passe sous **−53,7 dBm** (5 % des mesures à 4 m) : les deux seuils évitent les annonces en boucle à la limite ;
- le changement doit durer **2 s** avant d'être annoncé.

Pas de bip pour la zone, seulement la voix : « Vous êtes dans le couloir. » à l'entrée, « Vous n'êtes plus dans le couloir. » à la sortie, et un bandeau bleu « DANS LE COULOIR » à l'écran. Les seuils sont recalculés par `analyse_reseau.py` et écrits dans `modele.h`.

## Interfaces du Tab5

| Prise de données | Rendu 1 (test) | Rendu final | Rendu final – couloir |
|---|---|---|---|
| ![Collecte](docs/captures_tab5/tab5_Tab5_Collecte_ecran.png) | ![Rendu 1](docs/captures_tab5/tab5_Tab5_IA_v1_proche.png) | ![Rendu final](docs/captures_tab5/tab5_Tab5_IA_v2_tres_proche.png) | ![Couloir](docs/captures_tab5/tab5_Tab5_IA_v2_couloir.png) |

- **Rendu 1** : niveau et probabilités du réseau, voix « Attention, obstacle proche » / « Danger ! Obstacle très proche ! ».
- **Rendu final** : écran épuré (anneau qui se remplit avec la proximité), bip qui s'accélère et voix « Obstacle ! » seulement en TRÈS PROCHE ; bandeau et voix pour le couloir.

Toutes les captures sont dans `docs/captures_tab5/`, les photos des essais dans `docs/photos/`.

## Dépannage

Voir le guide [TROUBLESHOOTING.md](TROUBLESHOOTING.md) : branchement et téléversement, Bluetooth, redémarrages du Tab5, réglage des seuils, pièges du réseau de neurones.

## Limites et suite

- Le RSSI varie beaucoup en intérieur (réflexions sur les murs, corps de l'usager) : on travaille par niveaux plutôt qu'en mètres. À 2,5 m et à 4 m on mesure le même RSSI médian.
- Les seuils du couloir viennent de la balise OBSTACLE (antenne externe) ; la balise ZONE (antenne PCB) capte un peu moins bien : seuils à ajuster sur place.
- Le réseau est propre à la salle mesurée (démarche ad hoc) : il faut refaire la collecte dans un nouveau lieu.
- Pistes : mesurer les distances dans le désordre et à plusieurs heures pour tester vraiment l'heure et la température ; antenne directive pour la direction ; UWB pour une précision au centimètre.

## Organisation du dépôt

```
README.md            ce fichier (rapport : docs/rapport/, présentation : docs/presentation/)
TROUBLESHOOTING.md   guide de dépannage
docs/                fiche projet SysML, spécifications radio, schémas d'architecture, photos, captures, vidéos
balises/             codes des 2 balises BLE (ESP32) : ZONE et OBSTACLE
ia/                  codes du Tab5 (collecte, rendu 1, rendu final), script Python, notebook, mesures, résultats
tab5_ble/            Tab5 récepteur BLE sans IA (bip radar + direction + voix)
prototypes/          premiers essais en Wi-Fi entre 2 Tab5
```
