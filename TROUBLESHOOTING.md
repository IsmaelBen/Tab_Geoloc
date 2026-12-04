# Guide de dépannage – TAB-Géoloc

Problèmes rencontrés pendant le projet et solutions qui ont marché.

## 1. Branchement et téléversement

| Symptôme | Cause probable | Solution |
|---|---|---|
| Le Tab5 n'apparaît pas dans Windows (aucun port COM) | Câble USB-C « charge seule » (pas de fils de données) | Changer de câble. Lancer `ia/diagnostic_usb.bat` : il liste les périphériques USB dans `diag_usb.txt`. Le Tab5 apparaît en **USB JTAG/serial (VID 303A, PID 1001)**, chez nous sur COM4. |
| « Tab5 introuvable. Ports vus : aucun » | Tab5 éteint ou débranché | Rebrancher en USB-C, allumer le Tab5, relancer le script. |
| « Port COM4 occupé » / échec du téléversement | Le moniteur série de l'Arduino IDE ou le script d'enregistrement utilise déjà le port | Fermer le moniteur série. Lancer `ia/arreter_enregistrement.bat` pour arrêter l'enregistrement en cours. |
| Erreur de compilation sur `ESP` | Nom de constante déjà utilisé par le cœur Arduino (objet `ESP`) | Renommer la constante (chez nous : `ECART_BTN`). |
| Erreurs de compilation dans `modele.h` (`1f`, `B0`, `B1`) | Ancien format d'export (nombre sans point décimal, noms déjà définis par Arduino) | Relancer `3_entrainer_reseau.bat` : l'export écrit maintenant `1.00000000e+00f` et `POIDS_C0` / `BIAIS_C0`. |
| Mauvaise carte choisie | Le Tab5 n'est pas un ESP32 classique | Carte **M5Tab5** (paquet M5Stack 3.3.x), FQBN `m5stack:esp32:m5stack_tab5:CDCOnBoot=cdc`, bibliothèques M5Unified et M5GFX. |

## 2. Bluetooth (balises)

| Symptôme | Cause probable | Solution |
|---|---|---|
| Le Tab5 ne voit aucune balise | Balise non alimentée ou programme absent | La LED de la balise doit clignoter (1 fois par seconde). Ouvrir le moniteur série de la balise à 115200 bauds : elle affiche « 1 trame toutes les 100 ms a +3 dBm ». |
| Le Bluetooth du Tab5 ne démarre pas | La radio est sur l'ESP32-C6, reliée au P4 | Garder `WiFi.setPins(12, 13, 11, 10, 9, 8, 15)` avant `BLEDevice::init()`. |
| « Signal perdu » annoncé | Aucune balise reçue pendant 5 s | Vérifier l'alimentation des balises et la distance (portée testée jusqu'à 4 m en intérieur, bien au-delà en pratique). |
| La valeur RSSI saute beaucoup | Réflexions (murs, meubles) et corps de l'usager entre le Tab5 et la balise | Normal en intérieur : le filtre (médiane de 5 + lissage) et la moyenne sur 1 s limitent les sauts. Tenir le Tab5 face à la balise, à hauteur du torse. |
| La balise OBSTACLE porte moins loin que prévu | Antenne externe mal vissée (SMA) ou câble U.FL déclipsé | Revisser l'antenne, reclipser le câble U.FL sur l'ESP-32U. |

## 3. Tab5 en fonctionnement

| Symptôme | Cause probable | Solution |
|---|---|---|
| Le Tab5 redémarre tout seul (surtout quand il bipe) | Chute de tension (brownout) : batterie faible ou port USB trop faible | Charger la batterie NP-F550 ou brancher sur un chargeur. Luminosité et volume réduits dans le programme de collecte. |
| Des mesures perdues pendant la collecte | Ancienne version : mesures envoyées seulement par USB | Les mesures sont maintenant gardées dans la mémoire du Tab5 (LittleFS) : on peut le débrancher pour mesurer, puis lancer `2_enregistrer_mesures.bat`. |
| Pas de son | Son coupé par un appui sur l'écran | Toucher l'écran une fois : « Son actif » réapparaît en bas à droite. |
| Le couloir n'est détecté qu'en étant très près de la balise ZONE | La balise ZONE a une antenne PCB (signal plus faible que la balise OBSTACLE qui a servi à mesurer) | Baisser de quelques dBm `SEUIL_ZONE_ENTREE` et `SEUIL_ZONE_SORTIE` dans `ia/Tab5_IA_v2/modele.h`, puis renvoyer le programme. |
| « Vous êtes dans le couloir » / « Vous n'êtes plus » répétés | Usager arrêté pile à la limite des 4 m | Deux seuils (entrée −50,6 dBm, sortie −53,7 dBm) et 2 s de confirmation évitent déjà ça ; écarter un peu plus les deux seuils si besoin. |

## 4. Réseau de neurones

| Symptôme | Cause probable | Solution |
|---|---|---|
| Le réseau indique TRÈS PROCHE loin de l'obstacle | Réseau entraîné avec une entrée qui ne bougeait pas pendant la collecte (balise ZONE) | C'est pour ça que le rendu final n'utilise que la balise OBSTACLE. Voir `ia/analyse_reseau.ipynb`, partie 4. |
| Précision très élevée avec l'heure ou la température | Les distances ont été mesurées dans l'ordre et le Tab5 refroidissait : le réseau apprend « tard = loin » | Ne pas utiliser ces paramètres (réglage `ENTREES_RETENUES` dans `analyse_reseau.py`). Pour les tester vraiment, mesurer les distances dans le désordre et à différents moments. |
| Résultats différents dans une autre salle | Démarche « ad hoc » : le réseau est propre à la salle mesurée | Refaire la collecte dans la nouvelle salle (`1_` puis `2_`), réentraîner (`3_`) et renvoyer (`5_`). |
