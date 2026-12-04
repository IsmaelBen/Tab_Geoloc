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
const float SEUIL_TRES_PROCHE_M = 1.25f, SEUIL_PROCHE_M = 2.50f;
// normalisation : x_norm = (x - MOYENNE) / ECART
const float MOYENNE[4] = {1f, -66.79216f, 1f, -43.86467f};
const float ECART[4] = {1f, 3.417987f, 1f, 6.279658f};
// couche 1 : 4 -> 4  (poids rangés [entrée][sortie])
const float W0[16] = {7.603774e-18f, -3.154474e-27f, 1.292623e-27f, 2.46914e-16f, -1.856835e-27f, 1.747194f, -0.08920834f, -0.6275801f, 9.064612e-25f, 3.610059e-28f, 1.421732e-26f, -8.39264e-19f, 1.384605e-26f, 2.896999f, -0.6753643f, -0.6709703f};
const float B0[4] = {-0.8310061f, 0.5929522f, 1.106004f, 2.057355f};
// couche 2 : 4 -> 3  (poids rangés [entrée][sortie])
const float W1[12] = {-1.143848e-23f, -2.676809e-26f, 4.242637e-15f, -1.615129f, 0.8116882f, 2.117991f, -0.2808589f, 1.138509f, -1.325925f, 1.128869f, -0.7771036f, -1.263285f};
const float B1[3] = {0.3250715f, 0.6953098f, -2.448687f};
const float* const POIDS[2] = {W0, W1};
const float* const BIAIS[2] = {B0, B1};
