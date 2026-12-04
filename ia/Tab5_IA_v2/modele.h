// modele.h – réseau de neurones généré par analyse_reseau.py le 04/12/2026 18:52
// Entrées : det1, rssi1, det2, rssi2
// Couches : [4, 4, 3] | activation : relu | précision estimée : 85.9 %
// Niveaux : 0 = LOIN (>= 2.5 m), 1 = PROCHE, 2 = TRES PROCHE (< 1.2 m)
#pragma once

const int N_ENTREES = 4;
const int N_COUCHES = 2;   // nombre de calculs (couches cachées + sortie)
const int TAILLES[3] = {4, 4, 3};
const bool ACTIVATION_RELU = true;   // sinon tanh
const bool UTILISE_HEURE = false;
const bool UTILISE_TEMPERATURE = false;
const float SEUIL_TRES_PROCHE_M = 1.25000000e+00f, SEUIL_PROCHE_M = 2.50000000e+00f;
// normalisation : x_norm = (x - MOYENNE) / ECART
const float MOYENNE[4] = {1.00000000e+00f, -6.67921600e+01f, 1.00000000e+00f, -4.38646700e+01f};
const float ECART[4] = {1.00000000e+00f, 3.41798700e+00f, 1.00000000e+00f, 6.27965800e+00f};
// couche 1 : 4 -> 4  (poids rangés [entrée][sortie])
const float POIDS_C0[16] = {7.60377400e-18f, -3.15447400e-27f, 1.29262300e-27f, 2.46914000e-16f, -1.85683500e-27f, 1.74719400e+00f, -8.92083400e-02f, -6.27580100e-01f, 9.06461200e-25f, 3.61005900e-28f, 1.42173200e-26f, -8.39264000e-19f, 1.38460500e-26f, 2.89699900e+00f, -6.75364300e-01f, -6.70970300e-01f};
const float BIAIS_C0[4] = {-8.31006100e-01f, 5.92952200e-01f, 1.10600400e+00f, 2.05735500e+00f};
// couche 2 : 4 -> 3  (poids rangés [entrée][sortie])
const float POIDS_C1[12] = {-1.14384800e-23f, -2.67680900e-26f, 4.24263700e-15f, -1.61512900e+00f, 8.11688200e-01f, 2.11799100e+00f, -2.80858900e-01f, 1.13850900e+00f, -1.32592500e+00f, 1.12886900e+00f, -7.77103600e-01f, -1.26328500e+00f};
const float BIAIS_C1[3] = {3.25071500e-01f, 6.95309800e-01f, -2.44868700e+00f};
const float* const POIDS[2] = {POIDS_C0, POIDS_C1};
const float* const BIAIS[2] = {BIAIS_C0, BIAIS_C1};
