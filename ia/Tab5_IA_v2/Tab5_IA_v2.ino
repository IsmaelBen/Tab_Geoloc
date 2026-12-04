/*
  TAB-Géoloc – Tab5 : NIVEAU DE DANGER PAR RÉSEAU DE NEURONES  –  RENDU FINAL (interface sobre)
  -------------------------------------------------------------------------------------------
  Carte        : "M5Tab5" (paquet M5Stack 3.3.x)   Bibliothèques : M5Unified, M5GFX
  Même dossier : modele.h (réseau entraîné + seuils de zone) et voix.h (phrases)

  Balise OBSTACLE (det + RSSI) -> réseau de neurones -> moyenne sur 1 s -> niveau de danger.
  Balise ZONE     (det + RSSI) -> dans le couloir si elle est à moins de 4 m (seuils tirés des mesures).
  Présentation épurée :
    - un anneau dont la couleur et le remplissage montrent la proximité
    - un seul mot au centre : LOIN / PROCHE / OBSTACLE
  Son :
    LOIN        -> silence
    PROCHE      -> bip lent
    TRES PROCHE -> bip rapide + voix « Obstacle ! » (au plus toutes les 6 s)
  Zone (couloir), pas de bip :
    entrée -> « Vous êtes dans le couloir. »     sortie -> « Vous n'êtes plus dans le couloir. »
  Toucher l'écran = couper / remettre le son.
*/
#include <M5Unified.h>
#include <WiFi.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "modele.h"
#include "voix.h"

// ============================================================ RÉGLAGES (identiques à Tab5_Collecte)
const uint8_t UUID_TABGEO[16] = {0x7A, 0xB0, 0x6E, 0x01, 0x5E, 0xE5, 0x40, 0x26,
                                 0x9A, 0x1B, 0x15, 0x7E, 0x5E, 0xE5, 0x20, 0x26};
const int NB_BALISES = 2;
const uint8_t TYPE[NB_BALISES] = {1, 2};          // balise 1 = ZONE, balise 2 = OBSTACLE
const uint8_t NUM[NB_BALISES]  = {1, 1};
const uint32_t FENETRE_DETECTION_MS = 1000;
const float RSSI_ABSENT = -100.0f;
const uint32_t PERIODE_MS = 200;
const uint32_t PERTE_MS = 5000;                   // "Signal perdu" après 5 s sans aucune balise
const int N_VOTE = 5;                             // moyenne des probabilités sur 5 décisions (1 s)
const uint32_t PAUSE_VOIX_MS = 4000;
const uint32_t REPETE_MEME_MS = 6000;
const int CANAL_VOIX = 0, CANAL_BIP = 1;
const int CONFIRMATION_ZONE = 10;                 // 10 x 200 ms = 2 s dans le même état avant d'annoncer

const char* NOM_NIVEAU[3] = {"LOIN", "PROCHE", "TRES PROCHE"};
const uint16_t COULEUR_NIVEAU[3] = {TFT_GREEN, TFT_ORANGE, TFT_RED};

// ============================================================ BLUETOOTH (même code que Tab5_Collecte)
portMUX_TYPE verrou = portMUX_INITIALIZER_UNLOCKED;
const int TAILLE_FILE = 16;
int16_t  file_rssi[NB_BALISES][TAILLE_FILE];
uint8_t  nb_file[NB_BALISES];
uint32_t vu_ms[NB_BALISES];

class EcouteBalises : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice dev) override {
    if (!dev.haveManufacturerData()) return;
    String m = dev.getManufacturerData();
    if (m.length() != 25) return;
    const uint8_t* d = (const uint8_t*)m.c_str();
    if (d[0] != 0x4C || d[1] != 0x00 || d[2] != 0x02 || d[3] != 0x15) return;
    if (memcmp(d + 4, UUID_TABGEO, 16) != 0) return;
    for (int i = 0; i < NB_BALISES; i++) {
      if (TYPE[i] == d[21] && NUM[i] == d[23]) {
        portENTER_CRITICAL(&verrou);
        if (nb_file[i] < TAILLE_FILE) file_rssi[i][nb_file[i]++] = dev.getRSSI();
        vu_ms[i] = millis();
        portEXIT_CRITICAL(&verrou);
      }
    }
  }
};

// ============================================================ FILTRAGE DU RSSI (même code que Tab5_Collecte)
const int N_MED = 5;
float brut[NB_BALISES][N_MED];
int nb_brut[NB_BALISES], idx_brut[NB_BALISES];
float lisse[NB_BALISES];

float mediane(const float* v, int n) {
  float t[N_MED];
  for (int i = 0; i < n; i++) t[i] = v[i];
  for (int i = 1; i < n; i++) {
    float x = t[i]; int j = i - 1;
    while (j >= 0 && t[j] > x) { t[j + 1] = t[j]; j--; }
    t[j + 1] = x;
  }
  return t[n / 2];
}

void ajouter_mesure(int i, int r) {
  if (r >= 0 || r < -100) return;
  brut[i][idx_brut[i]] = r;
  idx_brut[i] = (idx_brut[i] + 1) % N_MED;
  if (nb_brut[i] < N_MED) nb_brut[i]++;
  float med = mediane(brut[i], nb_brut[i]);
  lisse[i] = isnan(lisse[i]) ? med : 0.7f * lisse[i] + 0.3f * med;
}

void lire_balises() {
  for (int i = 0; i < NB_BALISES; i++) {
    int16_t copie[TAILLE_FILE];
    uint8_t n;
    portENTER_CRITICAL(&verrou);
    n = nb_file[i];
    memcpy(copie, file_rssi[i], n * sizeof(int16_t));
    nb_file[i] = 0;
    portEXIT_CRITICAL(&verrou);
    for (int k = 0; k < n; k++) ajouter_mesure(i, copie[k]);
  }
}

bool detectee(int i) {
  uint32_t vu;
  portENTER_CRITICAL(&verrou);
  vu = vu_ms[i];
  portEXIT_CRITICAL(&verrou);
  bool ok = vu && (millis() - vu < FENETRE_DETECTION_MS) && !isnan(lisse[i]);
  if (!ok && vu && millis() - vu > 3000) { nb_brut[i] = idx_brut[i] = 0; lisse[i] = NAN; }
  return ok;
}

// ============================================================ HEURE ET TEMPÉRATURE (même code que Tab5_Collecte)
void regler_rtc_si_besoin() {
  if (!M5.Rtc.isEnabled()) return;
  auto dt = M5.Rtc.getDateTime();
  if (dt.date.year >= 2025) return;
  const char* mois = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char m[4] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
  m5::rtc_datetime_t t;
  t.date.year = atoi(__DATE__ + 7);
  t.date.month = (strstr(mois, m) - mois) / 3 + 1;
  t.date.date = atoi(__DATE__ + 4);
  t.time.hours = atoi(__TIME__);
  t.time.minutes = atoi(__TIME__ + 3);
  t.time.seconds = atoi(__TIME__ + 6);
  M5.Rtc.setDateTime(t);
}

float heure_decimale() {
  if (M5.Rtc.isEnabled()) {
    auto t = M5.Rtc.getTime();
    return t.hours + t.minutes / 60.0f + t.seconds / 3600.0f;
  }
  return fmodf(atoi(__TIME__) + atoi(__TIME__ + 3) / 60.0f + millis() / 3600000.0f, 24.0f);
}

float temperature() {
  float t = NAN;
  if (M5.Imu.isEnabled()) M5.Imu.getTemp(&t);
  return t;
}

// ============================================================ RÉSEAU DE NEURONES
// Même calcul que scikit-learn : normalisation, puis pour chaque couche  sortie = activation(entrée x W + B),
// et à la fin "softmax" pour obtenir 3 probabilités dont la somme vaut 1.
const int MAX_NEURONES = 64;

void predire(const float* x, float* proba) {
  float a[MAX_NEURONES], b[MAX_NEURONES];
  for (int i = 0; i < N_ENTREES; i++) a[i] = (x[i] - MOYENNE[i]) / ECART[i];
  for (int c = 0; c < N_COUCHES; c++) {
    int n_in = TAILLES[c], n_out = TAILLES[c + 1];
    for (int j = 0; j < n_out; j++) {
      float s = BIAIS[c][j];
      for (int i = 0; i < n_in; i++) s += a[i] * POIDS[c][i * n_out + j];
      if (c < N_COUCHES - 1) s = ACTIVATION_RELU ? max(0.0f, s) : tanhf(s);   // couches cachées
      b[j] = s;
    }
    for (int j = 0; j < n_out; j++) a[j] = b[j];
  }
  int n = TAILLES[N_COUCHES];               // softmax
  float m = a[0];
  for (int j = 1; j < n; j++) m = max(m, a[j]);
  float somme = 0;
  for (int j = 0; j < n; j++) { proba[j] = expf(a[j] - m); somme += proba[j]; }
  for (int j = 0; j < n; j++) proba[j] /= somme;
}

// construit les entrées dans le MÊME ordre que dans analyse_reseau.py
int construire_entrees(float* x, const float* det, const float* rssi) {
  int n = 0;
  if (UTILISE_ZONE) { x[n++] = det[0]; x[n++] = rssi[0]; }   // balise ZONE (plus utilisée par le réseau)
  x[n++] = det[1]; x[n++] = rssi[1];                          // balise OBSTACLE
  if (UTILISE_HEURE) {
    float h = heure_decimale();
    x[n++] = sinf(2 * PI * h / 24); x[n++] = cosf(2 * PI * h / 24);
  }
  if (UTILISE_TEMPERATURE) {
    float t = temperature();
    x[n] = isnan(t) ? MOYENNE[n] : t;   // si pas de capteur : valeur moyenne (neutre)
    n++;
  }
  return n;
}

// ============================================================ SON
bool son = true;
uint32_t dernier_bip = 0, derniere_voix = 0, derniere_meme = 0;
int phrase_precedente = -1;


bool voix_en_cours() { return M5.Speaker.isPlaying(CANAL_VOIX); }

bool jouer(const uint8_t* wav, size_t taille, int id, bool forcer) {
  if (!son || voix_en_cours()) return false;
  uint32_t t = millis();
  if (!forcer && t - derniere_voix < PAUSE_VOIX_MS) return false;
  if (!forcer && id == phrase_precedente && t - derniere_meme < REPETE_MEME_MS) return false;
  M5.Speaker.playWav(wav, taille, 1, CANAL_VOIX, true);
  derniere_voix = t;
  if (id != phrase_precedente || t - derniere_meme >= REPETE_MEME_MS) derniere_meme = t;
  phrase_precedente = id;
  return true;
}

void bip_niveau(int niveau) {
  if (!son || niveau == 0 || voix_en_cours()) return;
  uint32_t intervalle = (niveau == 2) ? 180 : 700;
  if (millis() - dernier_bip < intervalle) return;
  dernier_bip = millis();
  M5.Speaker.setChannelVolume(CANAL_BIP, niveau == 2 ? 230 : 120);
  M5.Speaker.tone(niveau == 2 ? 1800 : 900, 70, CANAL_BIP);
}

// ============================================================ ÉCRAN
M5Canvas ecran(&M5.Display);
int W, H;
float det_v[NB_BALISES], rssi_v[NB_BALISES], proba_moy[3] = {1, 0, 0};
int niveau = 0;
bool perdu = false;
bool dans_zone = false;
int zone_demo = -1;       // capture : "ZONE 1" = affiché dans le couloir, "ZONE -1" = normal

// --- palette sobre (fond sombre, une seule couleur forte selon le niveau)
#define RGB(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
const uint16_t FOND = RGB(14, 17, 22), PISTE = RGB(32, 38, 46), TEXTE = RGB(232, 236, 241), DOUX = RGB(125, 135, 148);
const uint16_t TEINTE[3] = {RGB(79, 178, 134), RGB(233, 162, 59), RGB(229, 72, 77)};   // loin, proche, très proche
const uint16_t TEINTE_PERDU = RGB(91, 101, 115);
const uint16_t ZONE_FOND = RGB(20, 44, 78), ZONE_CLAIR = RGB(96, 164, 245);              // couleur du couloir (bleu)
const char* MOT[3] = {"LOIN", "PROCHE", "OBSTACLE"};
const char* DETAIL[3] = {"rien a moins de 2,5 m", "entre 1 et 2,5 m", "a moins de 1 m"};

// arc de l'anneau : angle 0 = en haut, sens des aiguilles d'une montre
void arc(int cx, int cy, int r0, int r1, float debut, float balayage, uint16_t c) {
  if (balayage <= 0) return;
  float a0 = debut - 90, a1 = debut - 90 + min(balayage, 359.9f);
  if (a0 < 0) { a0 += 360; a1 += 360; }
  if (a1 <= 360) ecran.fillArc(cx, cy, r0, r1, a0, a1, c);
  else { ecran.fillArc(cx, cy, r0, r1, a0, 360, c); ecran.fillArc(cx, cy, r0, r1, 0, a1 - 360, c); }
}

// texte centré, agrandi au maximum sans dépasser la largeur donnée
void texte_ajuste(const char* t, int x, int y, int largeur_max, float taille_max, uint16_t c) {
  ecran.setFont(&fonts::FreeSansBold24pt7b);
  ecran.setTextSize(1.0f);
  float taille = min(taille_max, (float)largeur_max / max(1, (int)ecran.textWidth(t)));
  ecran.setTextSize(taille);
  ecran.setTextColor(c);
  ecran.setTextDatum(middle_center);
  ecran.drawString(t, x, y);
  ecran.setTextSize(1.0f);
}

void dessiner() {
  const int cx = W / 2, cy = 600, R_EXT = 250, R_INT = 224;
  ecran.fillScreen(FOND);

  // en-tête discret
  ecran.setFont(&fonts::FreeSans12pt7b);
  ecran.setTextDatum(middle_center);
  ecran.setTextColor(DOUX);
  ecran.drawString("T A B - G E O L O C", cx, 90);
  bool zone_affichee = (zone_demo >= 0) ? (zone_demo == 1) : dans_zone;
  if (zone_affichee) {                             // grand bandeau bleu quand on est dans le couloir
    const int lz = W - 100, hz = 190, yz = 130, rz = 28;
    ecran.fillRoundRect(cx - lz / 2, yz, lz, hz, rz, ZONE_CLAIR);                // bord bleu
    ecran.fillRoundRect(cx - lz / 2 + 4, yz + 4, lz - 8, hz - 8, rz - 4, ZONE_FOND);
    texte_ajuste("DANS LE COULOIR", cx, yz + 78, lz - 80, 1.5f, TEXTE);
    ecran.setFont(&fonts::FreeSans12pt7b);
    ecran.setTextDatum(middle_center);
    ecran.setTextColor(ZONE_CLAIR);
    ecran.drawString("zone reperee  -  balise a moins de 4 m", cx, yz + 148);
  }

  // anneau : piste grise + arc coloré proportionnel à la proximité
  float proximite = constrain(0.5f * proba_moy[1] + proba_moy[2], 0.0f, 1.0f);
  uint16_t c = perdu ? TEINTE_PERDU : TEINTE[niveau];
  ecran.fillArc(cx, cy, R_INT, R_EXT, 0, 360, PISTE);
  if (!perdu) arc(cx, cy, R_INT, R_EXT, 0, 18 + 342 * proximite, c);

  // le mot au centre
  if (perdu) {
    texte_ajuste("SIGNAL", cx, cy - 40, 340, 1.5f, TEXTE);
    texte_ajuste("PERDU", cx, cy + 40, 340, 1.5f, TEXTE);
  } else {
    texte_ajuste(MOT[niveau], cx, cy - 18, 360, 1.9f, niveau == 2 ? c : TEXTE);
    ecran.setFont(&fonts::FreeSans12pt7b);
    ecran.setTextColor(DOUX);
    ecran.setTextDatum(middle_center);
    ecran.drawString(DETAIL[niveau], cx, cy + 62);
  }

  // repère des 3 niveaux sous l'anneau
  const int lb = 150, hb = 10, ecart_b = 24, x0 = cx - (3 * lb + 2 * ecart_b) / 2, yb = 940;
  ecran.setFont(&fonts::FreeSans9pt7b);
  ecran.setTextDatum(top_center);
  const char* NOMS[3] = {"LOIN", "PROCHE", "TRES PROCHE"};
  for (int k = 0; k < 3; k++) {
    int x = x0 + k * (lb + ecart_b);
    bool actif = !perdu && k == niveau;
    ecran.fillRoundRect(x, yb, lb, hb, hb / 2, actif ? TEINTE[k] : PISTE);
    ecran.setTextColor(actif ? TEXTE : DOUX);
    ecran.drawString(NOMS[k], x + lb / 2, yb + 22);
  }

  // pied de page : état des balises et du son
  ecran.drawFastHLine(60, H - 150, W - 120, PISTE);
  ecran.setFont(&fonts::FreeSans12pt7b);
  ecran.setTextDatum(middle_left);
  const char* BAL[2] = {"Zone", "Obstacle"};
  int x = 70;
  for (int i = 0; i < NB_BALISES; i++) {
    ecran.fillCircle(x + 8, H - 100, 8, det_v[i] > 0 ? TEINTE[0] : TEINTE_PERDU);
    ecran.setTextColor(det_v[i] > 0 ? TEXTE : DOUX);
    ecran.drawString(BAL[i], x + 26, H - 100);
    x += 26 + ecran.textWidth(BAL[i]) + 44;
  }
  ecran.setTextDatum(middle_right);
  ecran.setTextColor(son ? TEXTE : DOUX);
  ecran.drawString(son ? "Son actif" : "Son coupe", W - 70, H - 100);
  ecran.pushSprite(0, 0);
}

// ============================================================ CAPTURES D'ÉCRAN (pour la présentation)
// Le PC envoie "CAPTURE" : le Tab5 renvoie l'image de son écran par le câble USB.
// Le PC envoie "DEMO 0", "DEMO 1" ou "DEMO 2" : le niveau affiché est imposé (LOIN, PROCHE, TRES PROCHE),
// sans son, le temps de faire la capture. "DEMO -1" : retour au fonctionnement normal.
int niveau_demo = -1;

void envoyer_ecran() {
  const uint8_t* p = (const uint8_t*)ecran.getBuffer();
  size_t n = (size_t)W * H * 2, envoye = 0;
  Serial.printf("IMG %d %d\n", W, H);
  Serial.flush();
  while (envoye < n) envoye += Serial.write(p + envoye, min((size_t)4096, n - envoye));
  Serial.flush();
  Serial.println();
  Serial.println("FIN IMG");
}

void lire_commandes() {
  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n');
  c.trim();
  if (c == "CAPTURE") envoyer_ecran();
  else if (c == "QUI") Serial.println("# QUI Tab5_IA_v2");
  else if (c.startsWith("DEMO ")) niveau_demo = c.substring(5).toInt();
  else if (c.startsWith("ZONE ")) zone_demo = c.substring(5).toInt();
}

// ============================================================ SETUP / LOOP
BLEScan* scan;
float historique[N_VOTE][3];
int n_hist = 0, i_hist = 0;
uint32_t derniere_balise = 0;
bool deja_perdu = false;
int compte_zone = 0;      // nombre de mesures de suite qui disent le contraire de l'état actuel
int annonce_zone = 0;     // phrase à dire : 1 = entrée, 2 = sortie, 0 = rien

void setup() {
  M5.begin();
  Serial.begin(115200);
  if (M5.Display.width() > M5.Display.height()) M5.Display.setRotation(M5.Display.getRotation() ^ 1);
  W = M5.Display.width();
  H = M5.Display.height();
  ecran.setColorDepth(16);
  ecran.setPsram(true);
  ecran.createSprite(W, H);
  for (int i = 0; i < NB_BALISES; i++) { lisse[i] = NAN; nb_brut[i] = idx_brut[i] = 0; nb_file[i] = 0; vu_ms[i] = 0; }
  regler_rtc_si_besoin();
  M5.Speaker.setVolume(220);
  M5.Speaker.setChannelVolume(CANAL_VOIX, 255);

  WiFi.setPins(12, 13, 11, 10, 9, 8, 15);
  BLEDevice::init("");
  scan = BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new EcouteBalises(), true);
  scan->setActiveScan(false);
  scan->setInterval(100);
  scan->setWindow(99);
  scan->start(0, nullptr, false);
  Serial.println("temps_ms;det1;rssi1;det2;rssi2;p_loin;p_proche;p_tres_proche;niveau;couloir");
}

uint32_t dernier = 0, dernier_dessin = 0, dernier_controle = 0;

void loop() {
  M5.update();
  lire_commandes();
  lire_balises();

  if (millis() - dernier >= PERIODE_MS) {
    dernier = millis();
    for (int i = 0; i < NB_BALISES; i++) {
      bool d = detectee(i);
      det_v[i] = d ? 1 : 0;
      rssi_v[i] = d ? lisse[i] : RSSI_ABSENT;
    }
    // 1) réseau de neurones
    float x[16], p[3];
    construire_entrees(x, det_v, rssi_v);
    predire(x, p);
    // 2) moyenne sur les 5 dernières décisions
    for (int k = 0; k < 3; k++) historique[i_hist][k] = p[k];
    i_hist = (i_hist + 1) % N_VOTE;
    if (n_hist < N_VOTE) n_hist++;
    for (int k = 0; k < 3; k++) {
      proba_moy[k] = 0;
      for (int h = 0; h < n_hist; h++) proba_moy[k] += historique[h][k];
      proba_moy[k] /= n_hist;
    }
    int ancien = niveau;
    niveau = 0;
    for (int k = 1; k < 3; k++) if (proba_moy[k] > proba_moy[niveau]) niveau = k;

    // 3) balises perdues ?
    if (det_v[0] > 0 || det_v[1] > 0) { derniere_balise = millis(); deja_perdu = false; }
    perdu = derniere_balise && (millis() - derniere_balise > PERTE_MS);
    if (perdu) niveau = 0;
    if (niveau_demo >= 0 && niveau_demo <= 2) {     // capture : niveau imposé, probabilités typiques
      const float P[3][3] = {{0.92f, 0.07f, 0.01f}, {0.10f, 0.84f, 0.06f}, {0.01f, 0.09f, 0.90f}};
      niveau = niveau_demo; perdu = false;
      for (int k = 0; k < 3; k++) proba_moy[k] = P[niveau][k];
    }

    // 4) zone (couloir) : balise ZONE à moins de 4 m <=> RSSI au-dessus du RSSI mesuré à 4 m.
    //    Deux seuils (entrée / sortie) et 2 s de confirmation pour ne pas annoncer en boucle à la limite.
    bool mesure_dedans = dans_zone ? (rssi_v[0] >= SEUIL_ZONE_SORTIE) : (rssi_v[0] >= SEUIL_ZONE_ENTREE);
    if (mesure_dedans != dans_zone) compte_zone++; else compte_zone = 0;
    if (compte_zone >= CONFIRMATION_ZONE) {
      dans_zone = mesure_dedans;
      compte_zone = 0;
      annonce_zone = dans_zone ? 1 : 2;
      Serial.printf("# zone : %s\n", dans_zone ? "entree dans le couloir" : "sortie du couloir");
    }
    if (!son) annonce_zone = 0;                    // son coupé : pas d'annonce en retard

    // 5) voix : l'annonce du couloir passe en priorité (elle attend la fin d'une phrase en cours)
    if (niveau_demo >= 0) { /* pas de son pendant une capture */ }
    else if (annonce_zone == 1) { if (jouer(voix_couloir_entree, sizeof(voix_couloir_entree), 4, true)) annonce_zone = 0; }
    else if (annonce_zone == 2) { if (jouer(voix_couloir_sortie, sizeof(voix_couloir_sortie), 5, true)) annonce_zone = 0; }
    else if (perdu && !deja_perdu) { deja_perdu = true; jouer(voix_perdu, sizeof(voix_perdu), 3, true); }
    else if (!perdu && niveau == 2) jouer(voix_obstacle, sizeof(voix_obstacle), 2, false);   // « Obstacle ! »
    if (niveau != ancien) Serial.printf("# niveau : %s -> %s\n", NOM_NIVEAU[ancien], NOM_NIVEAU[niveau]);

    Serial.printf("%lu;%d;%.1f;%d;%.1f;%.3f;%.3f;%.3f;%s;%d\n", (unsigned long)millis(), (int)det_v[0], rssi_v[0],
                  (int)det_v[1], rssi_v[1], proba_moy[0], proba_moy[1], proba_moy[2], NOM_NIVEAU[niveau], (int)dans_zone);
  }

  bip_niveau((perdu || niveau_demo >= 0) ? 0 : niveau);   // le bip indique le niveau en continu

  if (M5.Touch.getCount() > 0 && M5.Touch.getDetail().wasPressed()) {
    son = !son;
    if (!son) M5.Speaker.stop();
    M5.Speaker.setChannelVolume(CANAL_BIP, 150);
    M5.Speaker.tone(son ? 1500 : 500, 80, CANAL_BIP);
  }

  if (millis() - dernier_dessin > 200) { dernier_dessin = millis(); dessiner(); }

  if (millis() - dernier_controle >= 5000) {
    dernier_controle = millis();
    if (!scan->isScanning()) scan->start(0, nullptr, false);
    scan->clearResults();
  }
}
