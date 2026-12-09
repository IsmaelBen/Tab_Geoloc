// TAB-Geoloc : test MQTT du Tab5 (etape 3 de la supervision)
// Envoie un faux etat toutes les 2 s au serveur Mosquitto du PC.
// Carte Arduino : M5Tab5. Bibliotheques : M5Unified, M5GFX, PubSubClient (Nick O'Leary).

#include <M5Unified.h>
#include <WiFi.h>
#include <PubSubClient.h>

// ======== A REMPLIR AVANT DE TELEVERSER ========
#define ID_USAGER "01"                    // "01" pour le Tab5 n1, "02" pour le Tab5 n2
const char* WIFI_SSID = "NOM_DU_PARTAGE"; // nom du partage de connexion du telephone
const char* WIFI_PASS = "MOT_DE_PASSE";
const char* MQTT_HOST = "192.168.XX.XX";  // IPv4 du PC (ipconfig, carte Wi-Fi)
const uint16_t MQTT_PORT = 1883;
// ================================================

#define TOPIC_ETAT "tabgeoloc/usager/" ID_USAGER "/etat"
#define TOPIC_CMD  "tabgeoloc/usager/" ID_USAGER "/commande"
#define MSG_HORS_LIGNE "{\"usager\":\"" ID_USAGER "\",\"etat\":\"hors_ligne\"}"

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

unsigned long dernierEnvoi = 0;
unsigned long dernierEssaiMqtt = 0;
unsigned long dernierEssaiWifi = 0;
uint32_t compteur = 0;
String derniereCommande = "-";

void afficher() {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextSize(3);
  M5.Display.setCursor(20, 20);
  M5.Display.println("TAB-Geoloc  Usager " ID_USAGER);
  M5.Display.println();
  M5.Display.print("Wi-Fi : ");
  M5.Display.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("non connecte"));
  M5.Display.print("Code Wi-Fi : ");
  M5.Display.println((int)WiFi.status());
  M5.Display.print("MQTT  : ");
  M5.Display.println(mqtt.connected() ? "connecte" : "non connecte");
  M5.Display.print("Envoyes : ");
  M5.Display.println(compteur);
  M5.Display.print("Commande : ");
  M5.Display.println(derniereCommande);
}

// Appelee quand le serveur envoie un ordre sur .../commande
void surMessage(char* topic, byte* payload, unsigned int longueur) {
  String msg;
  for (unsigned int i = 0; i < longueur; i++) msg += (char)payload[i];
  derniereCommande = msg;
  Serial.print("Commande recue : ");
  Serial.println(msg);
  if (msg == "sonner") {
    M5.Speaker.tone(1500, 400);
  }
  afficher();
}

// Diagnostic : affiche les reseaux Wi-Fi que le Tab5 voit (nom exact entre crochets).
void scannerReseaux() {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextSize(3);
  M5.Display.setCursor(20, 20);
  M5.Display.println("Recherche des reseaux Wi-Fi...");
  int n = WiFi.scanNetworks();
  Serial.printf("Scan : %d reseaux (negatif = erreur)\n", n);
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setCursor(20, 20);
  M5.Display.printf("Reseaux vus : %d\n", n);
  for (int i = 0; i < n && i < 10; i++) {
    Serial.printf("%d: [%s] %d dBm\n", i, WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i));
    M5.Display.printf("[%s] %d dBm\n", WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i));
  }
  delay(10000);  // le temps de lire ou de photographier l'ecran
}

void connecterWifi() {
  Serial.print("Connexion a [");
  Serial.print(WIFI_SSID);
  Serial.println("]");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long debut = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - debut < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  // Codes : 3 = connecte, 1 = reseau introuvable, 4 = echec (mot de passe ?), 6 = deconnecte
  Serial.printf("Code Wi-Fi : %d\n", (int)WiFi.status());
}

void connecterMqtt() {
  // Le "testament" : si le Tab5 disparait, le serveur publie lui-meme "hors_ligne".
  bool ok = mqtt.connect("tab5_" ID_USAGER, TOPIC_ETAT, 0, true, MSG_HORS_LIGNE);
  if (ok) {
    mqtt.subscribe(TOPIC_CMD);
    mqtt.publish(TOPIC_ETAT, "{\"usager\":\"" ID_USAGER "\",\"etat\":\"en_ligne\"}", true);
    Serial.println("MQTT connecte");
  } else {
    Serial.print("MQTT echec, code ");
    Serial.println(mqtt.state());
  }
  afficher();
}

void envoyerEtat() {
  char buf[200];
  snprintf(buf, sizeof(buf),
           "{\"usager\":\"%s\",\"zone\":1,\"etat\":\"test\",\"n\":%lu,\"wifi_rssi\":%d}",
           ID_USAGER, (unsigned long)compteur, WiFi.RSSI());
  mqtt.publish(TOPIC_ETAT, buf, true);
  Serial.println(buf);
  compteur++;
  afficher();
}

void setup() {
  M5.begin();
  Serial.begin(115200);
  M5.Speaker.setVolume(200);

  // Reglage propre au Tab5 : le Wi-Fi passe par la puce ESP32-C6 (liaison SDIO).
#ifdef BOARD_SDIO_ESP_HOSTED_CLK
  WiFi.setPins(BOARD_SDIO_ESP_HOSTED_CLK, BOARD_SDIO_ESP_HOSTED_CMD,
               BOARD_SDIO_ESP_HOSTED_D0, BOARD_SDIO_ESP_HOSTED_D1,
               BOARD_SDIO_ESP_HOSTED_D2, BOARD_SDIO_ESP_HOSTED_D3,
               BOARD_SDIO_ESP_HOSTED_RESET);
#else
  WiFi.setPins(12, 13, 11, 10, 9, 8, 15);  // CLK, CMD, D0, D1, D2, D3, RESET
#endif
  WiFi.mode(WIFI_STA);

  scannerReseaux();
  afficher();
  connecterWifi();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(1024);  // pour les futurs messages plus longs
  mqtt.setCallback(surMessage);
  afficher();
}

void loop() {
  M5.update();

  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - dernierEssaiWifi > 5000) {
      dernierEssaiWifi = millis();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
  } else if (!mqtt.connected()) {
    if (millis() - dernierEssaiMqtt > 3000) {
      dernierEssaiMqtt = millis();
      connecterMqtt();
    }
  } else {
    mqtt.loop();
    if (millis() - dernierEnvoi > 2000) {
      dernierEnvoi = millis();
      envoyerEtat();
    }
  }
}
