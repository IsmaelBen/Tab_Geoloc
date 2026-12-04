# TAB-Géoloc

Aide au déplacement pour personne aveugle, avec un **M5Stack Tab5** porté sur le torse et des **balises Bluetooth (BLE)** posées dans un bâtiment.
Le Tab5 écoute les balises, estime la proximité d'un obstacle et prévient l'usager par des **bips** et une **voix**.

Projet SEE5 – ISTY (démarche SysML) · Formateur : M. LATRACHE
Équipe : **Samy SERRAKH**, **Ismaël BENREZZOUG**, **Steffy ANNICK**

![Matériel](docs/photos/materiel_tab5_esp32.jpg)

## Avancement

| Étape | Contenu | État |
|---|---|---|
| 1. Fiche projet SysML | Exigences, cas d'utilisation, diagrammes de séquence, budget | Fait |
| 2. Spécifications radio | Spec Wi-Fi (liaison entre 2 Tab5) et spec BLE (balises → Tab5), avec notes de justification et schémas bloc | Fait |
| 3. Prototype Wi-Fi | 2 Tab5 en Wi-Fi : mesure du RSSI, interface « GPS rétro » | Fait |
| 4. Balises BLE | 2 ESP32 qui émettent une trame iBeacon (ZONE et OBSTACLE) | Fait |
| 5. Tab5 récepteur BLE | Bip « radar de recul », direction de l'obstacle (gyroscope), voix | Fait |
| 6. IA : niveau de danger | Collecte de mesures dans la salle, analyse et entraînement d'un réseau de neurones, décision sur le Tab5 | Fait (4/12) : 85,9 % de bonnes décisions |

## Organisation du dépôt

```
docs/            fiche projet SysML, spécifications radio, schémas, photos du matériel
prototypes/      premiers essais en Wi-Fi entre 2 Tab5 (test de liaison, interface GPS rétro)
balises/         programmes des 2 balises BLE (ESP32) : ZONE (Samy) et OBSTACLE (Steffy)
tab5_ble/        Tab5 récepteur BLE : bip radar + direction de l'obstacle + voix (Ismaël)
ia/              apprentissage du niveau de danger par réseau de neurones
```

## Architecture

![Schéma bloc BLE](docs/schemas/schema_bloc_ble.png)

- **Balises** : ESP32 (ESP-32 et ESP-32U avec antenne externe), trame iBeacon non connectable, +3 dBm, toutes les 100 ms.
- **Tab5** : écoute passive (il n'émet pas), filtre le RSSI (médiane + lissage), décide et prévient l'usager.

## Partie IA (étape 6)

Le réseau de neurones décide du **niveau de danger** : `LOIN`, `PROCHE` ou `TRES PROCHE`.

**Entrées (4 informations, 2 par balise) :** balise détectée (1/0) et RSSI filtré.
**Paramètres testés en plus :** l'heure (codée en sinus/cosinus) et la température.

**Démarche « ad hoc » (environnement connu) :** on mesure dans la salle réelle à des distances connues de la balise OBSTACLE (0,5 / 1 / 1,5 / 2 / 2,5 / 3 / 3,5 / 4 m, 3 enregistrements chacune), puis le programme `analyse_reseau.py` :
1. compare **50 configurations** (5 jeux d'entrées × 5 architectures × 2 activations) ;
2. évalue chaque réseau sur des **enregistrements jamais vus** (validation croisée par enregistrement) ;
3. garde le meilleur (le plus petit à précision égale) et l'exporte en C dans `ia/Tab5_IA_v2/modele.h` (le rendu 1 garde son ancien modèle à 4 infos).

Le calcul du réseau sur le Tab5 a été vérifié : mêmes probabilités qu'en Python (écart < 0,000002).

### Utilisation (Windows, double-clic dans `ia/`)

| Script | Rôle |
|---|---|
| `0_installer.bat` | installe les bibliothèques Python (une seule fois) |
| `1_envoyer_collecte_sur_Tab5.bat` | compile et envoie le programme de collecte sur le Tab5 |
| `2_enregistrer_mesures.bat` | récupère les mesures gardées dans la mémoire du Tab5 (on peut le débrancher pour mesurer) |
| `3_entrainer_reseau.bat` | compare les réseaux, entraîne le meilleur, crée `modele.h` et les graphiques |
| `4_envoyer_IA_rendu1_sur_Tab5.bat` | envoie le rendu 1 (version de test avec les probabilités) |
| `5_envoyer_IA_finale_sur_Tab5.bat` | envoie le rendu final (interface sobre + voix « Obstacle ! ») |
| `6_captures_ecran_Tab5.bat` | enregistre une image de l'écran du Tab5 (dossier `captures/`) |

Prérequis : Arduino IDE 2 avec le paquet de cartes M5Stack (3.3.x), les bibliothèques M5Unified et M5GFX, et Python 3.

### Résultats sur nos mesures (4 décembre 2026)

24 enregistrements de 15 s (8 distances × 3 tours) : 1 455 mesures. Niveaux : TRÈS PROCHE = 0,5 et 1 m, PROCHE = 1,5 et 2 m, LOIN = 2,5 à 4 m.

| Jeu d'entrées | Meilleure précision |
|---|---|
| Balise obstacle seule (det + RSSI) | 85,6 % — **réseau retenu (rendu final) : 2 → 8 → 8 → 3, relu, 123 paramètres, 84,6 %** |
| 4 infos (det + RSSI) | 85,9 % — réseau du rendu 1 : 4 → 4 → 3, relu, 35 paramètres |
| 4 infos + heure | 88,0 % |
| 4 infos + heure + température | 88,5 % |
| 4 infos + température | 80,8 % |

L'heure et la température semblent aider, mais c'est un **piège** : les distances ont été mesurées dans l'ordre (0,5 m → 4 m) et le Tab5 refroidissait pendant la collecte. Le réseau apprendrait « tard = loin » et « froid = loin », ce qui est faux en utilisation réelle. On garde donc les 4 infos seules.

**Pourquoi le rendu final n'utilise plus la balise ZONE dans le réseau :** pendant la collecte la balise ZONE ne bougeait pas, et le réseau à 4 infos s'est servi de son RSSI. Testé hors des valeurs apprises, il répondait « TRÈS PROCHE » dès qu'on s'approchait de la balise ZONE, et « LOIN » si elle n'était pas captée, même collé à l'obstacle. Comme la balise ZONE sert maintenant à repérer le couloir, le réseau ne garde que la balise OBSTACLE (−0,3 point seulement) ; les 2 infos de la balise ZONE servent à la détection de zone.

### Détection de la zone (couloir)

La balise ZONE est placée dans le couloir. On réutilise les mêmes mesures : on est **dans le couloir à moins de 4 m** de la balise (la plus grande distance mesurée).
- entrée si le RSSI de la balise ZONE dépasse le **RSSI médian mesuré à 4 m (−50,6 dBm)** ;
- sortie s'il passe sous **−53,7 dBm** (5 % des mesures à 4 m) : les deux seuils évitent les annonces en boucle à la limite ;
- le changement doit durer **2 s** avant d'être annoncé.

Pas de bip pour la zone, seulement la voix : « Vous êtes dans le couloir. » à l'entrée, « Vous n'êtes plus dans le couloir. » à la sortie. Les seuils sont recalculés par `analyse_reseau.py` et écrits dans `modele.h`.

![Comparaison des réseaux](ia/resultats_reels/comparaison.png)
![Matrice de confusion](ia/resultats_reels/matrice_confusion.png)

Le réseau ne confond jamais LOIN et TRÈS PROCHE : ses erreurs portent sur des niveaux voisins.

### Les interfaces du Tab5

| Prise de données | Rendu 1 (test) | Rendu final |
|---|---|---|
| ![Collecte](docs/captures_tab5/tab5_Tab5_Collecte_ecran.png) | ![Rendu 1](docs/captures_tab5/tab5_Tab5_IA_v1_proche.png) | ![Rendu final](docs/captures_tab5/tab5_Tab5_IA_v2_tres_proche.png) |

- **Rendu 1** : affiche le niveau et les probabilités du réseau, voix « Attention, obstacle proche » / « Danger ! Obstacle très proche ! ».
- **Rendu final** : écran épuré (anneau qui se remplit avec la proximité), bip qui s'accélère et voix « Obstacle ! » seulement en TRÈS PROCHE.

Toutes les captures (LOIN / PROCHE / TRÈS PROCHE pour chaque rendu) sont dans `docs/captures_tab5/`.

## Limites connues

- Le RSSI varie beaucoup en intérieur (réflexions sur les murs, corps de l'usager) : on travaille par niveaux plutôt qu'en mètres.
- Avec une seule antenne, la direction de l'obstacle demande que l'usager tourne sur lui-même. Une antenne patch directive sur la prise SMA du Tab5 améliorerait nettement la précision.
- Pour une précision au centimètre, il faudrait de l'UWB (Ultra Wide Band) : piste pour la suite.
