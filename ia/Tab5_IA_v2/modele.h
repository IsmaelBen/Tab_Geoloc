// modele.h – réseau de neurones généré par analyse_reseau.py le 04/12/2026 20:02
// Entrées : det2, rssi2
// Couches : [2, 8, 8, 3] | activation : relu | précision estimée : 84.6 %
// Niveaux : 0 = LOIN (>= 2.5 m), 1 = PROCHE, 2 = TRES PROCHE (< 1.2 m)
#pragma once

const int N_ENTREES = 2;
const int N_COUCHES = 3;   // nombre de calculs (couches cachées + sortie)
const int TAILLES[4] = {2, 8, 8, 3};
const bool ACTIVATION_RELU = true;   // sinon tanh
const bool UTILISE_ZONE = false;   // balise ZONE dans les entrées du réseau ?
const bool UTILISE_HEURE = false;
const bool UTILISE_TEMPERATURE = false;
const float SEUIL_TRES_PROCHE_M = 1.25f, SEUIL_PROCHE_M = 2.50f;
// zone : dans le couloir si la balise ZONE est à moins de 4.0 m (distance max mesurée)
// entrée = RSSI médian mesuré à 4.0 m ; sortie = 5 % des mesures à 4.0 m (évite les allers-retours)
const float DISTANCE_ZONE_M = 4.00f;
const float SEUIL_ZONE_ENTREE = -50.6f, SEUIL_ZONE_SORTIE = -53.7f;
// normalisation : x_norm = (x - MOYENNE) / ECART
const float MOYENNE[2] = {1.00000000e+00f, -4.38646735e+01f};
const float ECART[2] = {1.00000000e+00f, 6.27965811e+00f};
// couche 1 : 2 -> 8  (poids rangés [entrée][sortie])
const float POIDS_C0[16] = {2.01041206e-13f, 3.97168151e-12f, -8.45858234e-13f, 1.45273149e-13f, 5.24150989e-13f, 1.39147442e-12f, 8.80726541e-13f, 4.91687160e-11f, 1.18230340e+00f, 2.49009675e-01f, 1.02827755e+00f, 2.08562073e-01f, -6.79012313e-01f, 1.49492005e+00f, -2.14109507e+00f, -1.17133233e+00f};
const float BIAIS_C0[8] = {-8.95176188e-01f, 4.68587209e-01f, 6.68408741e-01f, 8.88212866e-01f, 7.40268946e-01f, 3.30692123e-01f, 6.10941586e-01f, 1.43906725e+00f};
// couche 2 : 8 -> 8  (poids rangés [entrée][sortie])
const float POIDS_C1[64] = {3.19482315e-12f, -9.64771008e-13f, -5.51631416e-01f, 3.02346264e+00f, -5.54391836e-01f, -8.79127830e-01f, 9.17177657e-01f, 4.22326247e-12f, -1.75193121e-01f, -4.74428702e-02f, -6.98513668e-01f, -6.50528759e-02f, 4.44872788e-01f, 1.73093314e-01f, 2.00776178e-01f, -2.79245084e-13f, -1.15073677e-01f, -3.88834238e-02f, 1.25204637e-01f, 1.49106802e-02f, 9.79971606e-01f, -2.29772663e-01f, 9.79950193e-02f, -7.38696297e-12f, -4.99564380e-01f, -2.95629666e-01f, -3.04833850e-02f, -1.42837311e-01f, 8.93604096e-01f, 9.21085101e-02f, -6.90436503e-01f, 7.08768872e-12f, -1.50611662e-01f, -4.29656838e-01f, -1.57341173e-01f, -5.54299828e-01f, -4.02818220e-01f, 2.95428783e-01f, -4.86524082e-01f, -8.22417333e-12f, -9.07360412e-03f, -9.13761729e-02f, 2.76071295e-01f, 7.54969665e-02f, 1.40381138e+00f, -5.18993408e-01f, 1.30331018e+00f, 2.71568986e-08f, 2.40643319e-01f, -3.79620408e-03f, 3.25486505e-12f, -2.35577810e-01f, -1.42537320e+00f, 9.78102169e-01f, -2.22121438e-01f, 2.67331759e-12f, -5.42158620e-01f, -2.37229071e-01f, -1.34903434e-01f, -4.11067660e-01f, -4.19926953e-01f, 4.38149886e-01f, -1.33917905e+00f, 4.19822839e-12f};
const float BIAIS_C1[8] = {-1.84895096e-01f, 3.95867994e-01f, -3.38972670e-01f, -4.89030327e-02f, -2.29933546e-01f, 5.59753365e-01f, -6.91081479e-01f, -3.88009755e-01f};
// couche 3 : 8 -> 3  (poids rangés [entrée][sortie])
const float POIDS_C2[24] = {2.87637365e-01f, -8.29074757e-01f, 3.19851817e-01f, -6.15322172e-01f, 1.41959938e-01f, -4.48792934e-01f, 2.43919178e-01f, 5.72266586e-01f, -2.68761723e-01f, -1.22083249e-01f, -7.06763751e-01f, 8.92990503e-01f, -1.62600199e+00f, 8.72768739e-01f, 6.73286940e-01f, 5.98198277e-01f, 3.00377059e-01f, -5.85420805e-01f, -1.49200909e-01f, -1.40373131e+00f, 1.75469009e+00f, 4.71647669e-13f, -2.89010671e-11f, -1.02188373e-13f};
const float BIAIS_C2[3] = {9.01452772e-01f, 3.10039224e-01f, -2.01410715e-03f};
const float* const POIDS[3] = {POIDS_C0, POIDS_C1, POIDS_C2};
const float* const BIAIS[3] = {BIAIS_C0, BIAIS_C1, BIAIS_C2};
