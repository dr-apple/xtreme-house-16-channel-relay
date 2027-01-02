// relais16 - 16-Kanal-Relais-Modul (MCP23017 an I2C, Wemos D1 mini / ESP8266)
// Eigene Firmware mit Weboberfläche: Kanäle, WLAN, MQTT, Status und Update.
// MQTT-Discovery für Home Assistant (Topics und unique_ids wie bei der ESPHome-Version).

#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>
#include <flash_hal.h>
#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <ESP8266mDNS.h>
#include <host_name.h>
#include <ArduinoOTA.h>
#include <Updater.h>
#include <Ticker.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "ui.h"
#include <secure_io.h>

// Optional, nur lokal (nicht im Repo): Startwerte für WLAN und MQTT beim ersten Start.
#if __has_include("secrets.h")
#include "secrets.h"
#define SEED_SSID1 WIFI1_SSID
#define SEED_PASS1 WIFI1_PASS
#define SEED_SSID2 WIFI2_SSID
#define SEED_PASS2 WIFI2_PASS
#define SEED_MQTT_HOST MQTT_HOST
#define SEED_MQTT_USER MQTT_USER
#define SEED_MQTT_PASS MQTT_PASS
#else
#define SEED_SSID1 ""
#define SEED_PASS1 ""
#define SEED_SSID2 ""
#define SEED_PASS2 ""
#define SEED_MQTT_HOST ""
#define SEED_MQTT_USER ""
#define SEED_MQTT_PASS ""
#endif

#define BASE_DEFAULT "relais16"
#define FW_VERSION "0.1.50"
#define UPD_REPO "dr-apple/xtreme-house-16-channel-relay"
#define FW_USER_AGENT "relais16-firmware"
#include <github_update.h>
#include <web_update.h>
#include <power_reset.h>
#include <clock_keep.h>
#include <wifi_rescue.h>
#include <wifi_scan.h>
#include <device_ip.h>
#include <device_button.h>
#include <week_plan.h>
// MQTT-Kennung und Hostname: relais16 oder relais16-<gerätename>
static String gBase = BASE_DEFAULT;
static String gMainName = "";  // Gerätename (leer = 16 Kanal Relais), bildet die MQTT-Kennung
static String gMainRoom = "";  // Raum des Hauptgeräts in HA
static String displayName(const String &name) {
  return name;
}
static const uint8_t NUM_CH = 16;
static uint8_t mcpAddr = 0x20;  // per Brücken am Modul 0x20 bis 0x27, s. mcpFind
static bool mcpFound = false;
static bool mcpSwap = false;    // SDA und SCL am Modul vertauscht, s. mcpFind
static const uint32_t CFG_MAGIC = 0x52454C34;  // "REL4" - Kanalkonfig (Layout unverändert)
static const uint32_t NET_MAGIC = 0x4E455431;  // "NET1" - WLAN/MQTT
static const int NET_OFF = 320;                // Offset nach der Kanalkonfig
static const int IR_NET_OFF = 200;             // dort liegt das WLAN der IR Bridge, s. loadConfig
static const uint32_t AP_AFTER_MS = 30000;     // ohne WLAN nach 30 s Setup-Netz öffnen
static const char *AP_SSID = "Relais16-Setup";

enum : uint8_t { TYPE_AUS = 0, TYPE_SCHALTER = 1, TYPE_ROLLLADEN = 2 };

struct Gewerk { const char *name; const char *icon; const char *devclass; };
// Reihenfolge = gespeicherter Index. Neue Gewerke nur hinten anhängen.
static const Gewerk GEWERKE[] = {
    {"Licht", "mdi:lightbulb", ""},
    {"Heizlüfter", "mdi:heat-wave", ""},
    {"Elektrische Heizung", "mdi:radiator", ""},
    {"Ventilator", "mdi:fan", ""},
    {"Steckdose", "mdi:power-socket-de", "outlet"},
    {"Pumpe", "mdi:pump", ""},
    {"Rollladen", "mdi:window-shutter", "shutter"},
    {"Frei", "mdi:toggle-switch", ""},
    {"Garagentor", "mdi:garage", "garage"},
    {"Ventil", "mdi:valve", ""},
    {"Sirene", "mdi:alarm-light", ""},
    {"Lautsprecher", "mdi:speaker", ""},
    {"Subwoofer", "mdi:speaker-wireless", ""},
    {"Summer", "mdi:doorbell", ""},
    {"Türöffner", "mdi:door-open", ""},
    {"Leinwand", "mdi:projector-screen", "shade"},
    {"Zeitschalter", "mdi:timer-outline", ""},
};
static const uint8_t NUM_GEW = sizeof(GEWERKE) / sizeof(GEWERKE[0]);
static const uint8_t G_VENTIL = 9;  // schließt spätestens nach der maximalen Öffnungszeit von selbst
static const uint8_t G_SUMMER = 13;
static const uint8_t G_ZEIT = 16;  // Zeitschalter: schaltet nach der Laufzeit selbst ab

struct ChCfg {
  char name[13];        // auf 12 Byte gekürzt, für ältere Versionen. Es gilt longName
  uint8_t gewerk;
  uint8_t type;
  uint8_t laufzeit;     // veraltet (Sekunden), nur für die Übernahme nach LzCfg
  uint8_t laufzeit_zu;  // veraltet (Sekunden), s. o.
};
struct Cfg {
  uint32_t magic;
  ChCfg ch[NUM_CH];
};
static Cfg cfg;

struct NetCfg {
  uint32_t magic;
  char ssid1[33];
  char pass1[65];
  char ssid2[33];
  char pass2[65];
  char mqttHost[65];
  uint16_t mqttPort;
  char mqttUser[33];
  char mqttPass[65];
};
static NetCfg net;

// Raum pro Kanal (= Gerät), für Home Assistant (suggested_area)
struct RoomCfgOld { uint32_t magic; char room[NUM_CH][17]; };  // bis 0.1.46, höchstens 16 Byte
struct RoomCfg { uint32_t magic; char room[NUM_CH][33]; };     // 24 Zeichen, Umlaute brauchen je 2 Byte
static RoomCfg dev;
static const int DEV_OFF = 700;    // alter Platz, wird weiter mitgeschrieben
static const int ROOM_OFF = 1400;  // neuer Platz hinter den Ventilzeiten
static const uint32_t ROOM_MAGIC = 0x524F4D31;  // "ROM1"
static const uint32_t DEV_MAGIC = 0x44455632;  // "DEV2"

// Kanalnamen in voller Länge, eigener Bereich hinter den Räumen
struct ChNameCfg { uint32_t magic; char name[NUM_CH][33]; };  // 24 Zeichen, Umlaute brauchen je 2 Byte
static ChNameCfg longName;
static const int CHNAME_OFF = 2048;
static const int EEPROM_SIZE = CHNAME_OFF + sizeof(ChNameCfg);
static const uint32_t CHNAME_MAGIC = 0x434E4D31;  // "CNM1"

// Laufzeiten in Millisekunden je Kanal (Auf bzw. Impuls/Abschaltzeit, Zu). Eigener EEPROM-Bereich.
static const int LZ_OFF = 1100;
static const uint32_t LZ_MAGIC = 0x4C5A3031;  // "LZ01"
static const uint32_t LZ_MIN_MS = 100;
static const uint32_t LZ_MAX_MS = 3600000UL;
struct LzCfg {
  uint32_t magic;
  uint32_t on[NUM_CH];  // Auf bzw. Impuls- oder Abschaltzeit
  uint32_t zu[NUM_CH];  // Zu (nur Rollladen)
};
static LzCfg lzc;

static uint32_t clampLz(long v) {
  if (v < (long)LZ_MIN_MS) return LZ_MIN_MS;
  if (v > (long)LZ_MAX_MS) return LZ_MAX_MS;
  return (uint32_t)v;
}

static void saveLz() {
  lzc.magic = LZ_MAGIC;
  EEPROM.put(LZ_OFF, lzc);
  EEPROM.commit();
}

// Zeitschaltuhr, dahinter die maximale Öffnungszeit der Ventile. Beides eigene EEPROM-Bereiche.
static const int PLAN_OFF = 1240;
static const int VENT_OFF = 1352;
static const uint32_t VENT_MAGIC = 0x564E5431;  // "VNT1"
static const uint16_t VENT_MAX_MIN = 1440, VENT_DEFAULT_MIN = 30;
struct VentCfg {
  uint32_t magic;
  uint16_t min[NUM_CH];  // Minuten
};
static VentCfg vent;
static_assert(LZ_OFF + sizeof(LzCfg) <= PLAN_OFF && PLAN_OFF + sizeof(XhPlan) <= VENT_OFF && VENT_OFF + sizeof(VentCfg) <= ROOM_OFF && ROOM_OFF + sizeof(RoomCfg) <= CHNAME_OFF && EEPROM_SIZE <= 4096, "EEPROM-Aufteilung");
static XhPlan plan, planNew;
static bool planNewPending = false, dirtyPlan = false;
static XhPlanClock planClock;

static uint16_t clampVent(long v) { return v < 1 ? 1 : v > VENT_MAX_MIN ? VENT_MAX_MIN : v; }

static void saveVent() {
  EEPROM.put(VENT_OFF, vent);
  EEPROM.commit();
}

ESP8266WiFiMulti wifiMulti;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
AsyncWebServer server(80);

static bool apOn = false;
static uint32_t wifiLostSince = 0;
static uint32_t lastWifiTry = 0;
static bool restartPending = false;
static uint32_t restartAt = 0;

// ---------------------------------------------------------------- MCP23017
static uint8_t olat[2] = {0, 0};

static void mcpWrite(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(mcpAddr);
  Wire.write(reg);
  Wire.write(v);
  Wire.endTransmission();
}

// Adresse des Relais-Bausteins suchen. Direkt nach dem Einschalten antwortet er manchmal noch nicht
static void mcpFind() {
  for (uint8_t n = 0; n < 5 && !mcpFound; n++) {
    if (n) delay(50);
    // Üblich ist SDA an GPIO4 und SCL an GPIO5, es gibt aber auch Module mit vertauschten Leitungen
    for (uint8_t w = 0; w < 2 && !mcpFound; w++) {
#ifdef I2C_TEST_SWAP
      mcpSwap = !w;  // Testbuild: mit der falschen Anordnung anfangen
#else
      mcpSwap = w;
#endif
      Wire.begin(mcpSwap ? 5 : 4, mcpSwap ? 4 : 5);  // SDA, SCL
      for (uint8_t a = 0x20; a <= 0x27 && !mcpFound; a++) {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() != 0) continue;
        mcpAddr = a;
        mcpFound = true;
      }
    }
  }
}

static void mcpInit() {
  mcpFind();
  olat[0] = olat[1] = 0;
  mcpWrite(0x14, 0);  // OLATA: alle aus, bevor die Pins Ausgang werden
  mcpWrite(0x15, 0);  // OLATB
  mcpWrite(0x00, 0);  // IODIRA: alles Ausgang
  mcpWrite(0x01, 0);  // IODIRB
}

// Kanal i (0..15) -> Pin: Kanal 1..8 = Pins 0..7, Kanal 9..16 = Pins 15..8 (verdrahtet so)
static uint8_t pinOf(uint8_t i) { return i < 8 ? i : 23 - i; }

static void relaySet(uint8_t i, bool on) {
  const uint8_t p = pinOf(i);
  const uint8_t bank = p >> 3, bit = p & 7;
  if (on) olat[bank] |= (1 << bit);
  else olat[bank] &= ~(1 << bit);
  mcpWrite(0x14 + bank, olat[bank]);
}

static bool relayOn(uint8_t i) {
  const uint8_t p = pinOf(i);
  return (olat[p >> 3] >> (p & 7)) & 1;
}

// ---------------------------------------------------------------- Gewerk-Logik
static bool occupied(uint8_t i);

static bool isRollladen(uint8_t i) {
  return cfg.ch[i].type == TYPE_ROLLLADEN && i + 1 < NUM_CH && !occupied(i);
}
static bool occupied(uint8_t i) { return i > 0 && isRollladen(i - 1); }
// Zeitgesteuert: Summer und Zeitschalter schalten nach der Laufzeit selbst ab
static bool isTimed(uint8_t i) {
  return cfg.ch[i].type == TYPE_SCHALTER && (cfg.ch[i].gewerk == G_SUMMER || cfg.ch[i].gewerk == G_ZEIT) && !occupied(i);
}
static bool hasLaufzeit(uint8_t i) { return isRollladen(i) || isTimed(i); }
static bool isSwitchLike(uint8_t i) {
  return cfg.ch[i].type == TYPE_SCHALTER && !occupied(i);
}

static bool isValve(uint8_t i) { return isSwitchLike(i) && cfg.ch[i].gewerk == G_VENTIL; }

static const char *compType(uint8_t g) {
  if (g >= NUM_GEW) return "switch";
  if (g == 0) return "light";
  if (g == 3) return "fan";
  if (g == 9) return "valve";
  if (g == 10) return "siren";
  if (g == 13 || g == 14) return "lock";
  return "switch";
}

static String chId(uint8_t i) {
  char b[8];
  snprintf(b, sizeof(b), "ch%02u", i + 1);
  return String(b);
}
static String rlId(uint8_t i) {
  char b[8];
  snprintf(b, sizeof(b), "rl%02u", i + 1);
  return String(b);
}

// ---------------------------------------------------------------- Rollladen
static float posv[NUM_CH];      // 0 = zu, 100 = offen, -1 unbekannt
static bool moving[NUM_CH];
static bool moveOpen[NUM_CH];
static uint32_t moveStart[NUM_CH];
static float moveFrom[NUM_CH];
static uint32_t sumUntil[NUM_CH];  // Summer-Impuls: Ende in millis()

static uint32_t runtimeMs(uint8_t i, bool open) { return open ? lzc.on[i] : lzc.zu[i]; }

static void publishCover(uint8_t i);

// Aktuelle Position: während der Fahrt aus der verstrichenen Zeit berechnet, sonst der gespeicherte Wert
static float livePos(uint8_t i) {
  if (!moving[i]) return posv[i];
  const float frac = (float)(millis() - moveStart[i]) / (float)runtimeMs(i, moveOpen[i]);
  const float p = moveOpen[i] ? moveFrom[i] + frac * 100.0f : moveFrom[i] - frac * 100.0f;
  return p < 0 ? 0 : (p > 100 ? 100 : p);
}

static uint32_t lastLivePub[NUM_CH];

static void coverStop(uint8_t i, bool updatePos) {
  if (moving[i] && updatePos) {
    const float el = (float)(millis() - moveStart[i]);
    const float frac = el / (float)runtimeMs(i, moveOpen[i]);
    float p = moveOpen[i] ? moveFrom[i] + frac * 100.0f : moveFrom[i] - frac * 100.0f;
    // Endlage gilt erst nach voller Laufzeit (coverTick), sonst ließe sich der Rest nicht mehr nachfahren
    posv[i] = p < 1 ? 1 : (p > 99 ? 99 : p);
  }
  relaySet(i, false);
  relaySet(i + 1, false);
  moving[i] = false;
  publishCover(i);
}

static void coverMove(uint8_t i, bool open) {
  if (!isRollladen(i)) return;
  if (!moving[i] && (open ? posv[i] >= 99.5f : (posv[i] >= 0 && posv[i] <= 0.5f))) {
    publishCover(i);  // schon in der Endlage: Relais nicht noch einmal anziehen
    return;
  }
  if (moving[i]) coverStop(i, true);
  moveFrom[i] = posv[i] < 0 ? (open ? 0.0f : 100.0f) : posv[i];
  moveOpen[i] = open;
  moveStart[i] = millis();
  moving[i] = true;
  relaySet(i + 1, false);  // erst den Gegenlauf aus
  relaySet(i, open);
  if (!open) relaySet(i + 1, true);
  publishCover(i);
}

static void coverTick() {
  for (uint8_t i = 0; i < NUM_CH; i++) {
    if (!moving[i]) continue;
    if (millis() - lastLivePub[i] >= 1000) {  // Position während der Fahrt jede Sekunde senden
      lastLivePub[i] = millis();
      publishCover(i);
    }
    // Während der Meldung kann die Weboberfläche die Fahrt schon gestoppt haben
    if (moving[i] && millis() - moveStart[i] >= runtimeMs(i, moveOpen[i])) {
      posv[i] = moveOpen[i] ? 100 : 0;
      coverStop(i, false);
    }
  }
}

// ---------------------------------------------------------------- Ventile
// Läuft über einen Ticker und nicht über loop(): ein hängender MQTT-Server oder die WLAN-Suche halten loop() mehrere
// Sekunden auf, das Ventil muss trotzdem pünktlich schließen. Die Zeit zählt ab dem Öffnen, ein weiteres
// "Auf" verlängert sie nicht. Uhrzeit, WLAN und Home Assistant werden dafür nicht gebraucht.
static Ticker valveTicker;
static uint32_t valveSince[NUM_CH];
static uint16_t valveOpen = 0;  // Bit je Kanal: Öffnung wird überwacht
static uint16_t valvePub = 0;   // von selbst geschlossen, loop() meldet es

static uint32_t valveLimitMs(uint8_t i) { return vent.min[i] * 60000UL; }

static void valveGuard() {
  for (uint8_t i = 0; i < NUM_CH; i++) {
    const uint16_t bit = 1 << i;
    if (!relayOn(i)) {
      valveOpen &= ~bit;
    } else if (isValve(i)) {
      if (!(valveOpen & bit)) {
        valveOpen |= bit;
        valveSince[i] = millis();
      } else if (millis() - valveSince[i] >= valveLimitMs(i)) {
        relaySet(i, false);
        valveOpen &= ~bit;
        valvePub |= bit;
      }
    } else if (valveOpen & bit) {  // Kanal bei offenem Ventil umgestellt
      valveOpen &= ~bit;
      if (moving[i] || (i && moving[i - 1])) continue;
      relaySet(i, false);
      valvePub |= bit;
    }
  }
  // Ausgänge regelmäßig neu schreiben: ein gestörter I2C-Befehl darf kein Ventil offen lassen
  static uint8_t n = 0;
  if (++n % 4) return;
  mcpWrite(0x14, olat[0]);
  mcpWrite(0x15, olat[1]);
}

// ---------------------------------------------------------------- Positionen merken
// Protokoll in zwei eigenen Flash-Sektoren (Anfang des sonst ungenutzten Dateisystem-Bereichs) statt EEPROM:
// verteilt die Schreibzugriffe und gefährdet bei Stromausfall nicht die Konfiguration. Bewusst ohne LittleFS,
// dessen Arbeitsspeicher fehlt sonst der TLS-Verbindung der Update-Prüfung.
// Während der Fahrt steht "unbekannt" im Protokoll, damit nach einem Stromausfall mitten in der Fahrt
// keine falsche Position geladen wird.
struct PosRec {
  uint32_t magic;
  uint32_t seq;
  uint8_t pos[NUM_CH];
  uint32_t check;
  uint32_t reserved;
};
static_assert(sizeof(PosRec) == 32, "PosRec muss 32 Byte haben");
static const uint32_t POS_MAGIC = 0x504F5331;  // "POS1"
static const uint8_t POS_UNKNOWN = 255;
static const uint32_t POS_SECTOR = 4096;
static const uint16_t POS_PER_SECTOR = POS_SECTOR / sizeof(PosRec);
static const uint16_t POS_SLOTS = 2 * POS_PER_SECTOR;
static uint8_t posSaved[NUM_CH];
static uint32_t posSeq = 0;
static uint16_t posNext = 0;  // nächster zu beschreibender Platz

static uint32_t posAddr(uint16_t slot) { return FS_PHYS_ADDR + (uint32_t)slot * sizeof(PosRec); }

static uint32_t posCheck(const PosRec &r) {
  uint32_t h = 2166136261u;  // FNV-1a über seq und Positionen
  for (uint8_t k = 0; k < 4; k++) h = (h ^ ((r.seq >> (8 * k)) & 0xFF)) * 16777619u;
  for (uint8_t i = 0; i < NUM_CH; i++) h = (h ^ r.pos[i]) * 16777619u;
  return h;
}

static bool posRead(uint16_t slot, PosRec &r) {
  return ESP.flashRead(posAddr(slot), (uint32_t *)&r, sizeof(r));
}

static void loadPositions() {
  memset(posSaved, POS_UNKNOWN, sizeof(posSaved));
  PosRec r;
  for (uint16_t s = 0; s < POS_SLOTS; s++) {
    if (!posRead(s, r) || r.magic != POS_MAGIC || r.check != posCheck(r) || r.seq <= posSeq) continue;
    posSeq = r.seq;
    posNext = (s + 1) % POS_SLOTS;
    memcpy(posSaved, r.pos, NUM_CH);
  }
  for (uint8_t i = 0; i < NUM_CH; i++)
    if (isRollladen(i) && posSaved[i] <= 100) posv[i] = posSaved[i];
}

// Nur aus loop() aufrufen. Schreibt nur, wenn sich etwas geändert hat (Beginn und Ende einer Fahrt).
static void __attribute__((noinline)) savePositions() {
  PosRec r;
  memset(&r, 0xFF, sizeof(r));
  for (uint8_t i = 0; i < NUM_CH; i++)
    r.pos[i] = (isRollladen(i) && !moving[i] && posv[i] >= 0) ? (uint8_t)(posv[i] + 0.5f) : POS_UNKNOWN;
  if (!memcmp(r.pos, posSaved, NUM_CH)) return;
  memcpy(posSaved, r.pos, NUM_CH);
  r.magic = POS_MAGIC;
  r.seq = ++posSeq;
  r.check = posCheck(r);
  // Bei einem abgebrochenen Schreibvorgang ist der Platz unbrauchbar, dann den nächsten nehmen.
  // Beim Wechsel wird nur der ältere Sektor gelöscht, der neueste Eintrag liegt immer im anderen.
  for (uint8_t attempt = 0; attempt < 4; attempt++) {
    const uint16_t s = posNext;
    posNext = (posNext + 1) % POS_SLOTS;
    if (s % POS_PER_SECTOR == 0 && !ESP.flashEraseSector(posAddr(s) / POS_SECTOR)) continue;
    PosRec back;
    if (!ESP.flashWrite(posAddr(s), (uint32_t *)&r, sizeof(r))) continue;
    if (posRead(s, back) && !memcmp(&back, &r, sizeof(r))) return;
  }
  Serial.println(F("Positionen speichern fehlgeschlagen"));
}

// ---------------------------------------------------------------- MQTT-Ausgabe
static String availTopic() { return gBase + "/availability"; }

static void pub(const String &topic, const String &payload, bool retain = true) {
  // Jede Discovery-Nachricht bekommt das Verfügbarkeits-Topic, sonst zeigt HA bei einem Ausfall den alten Stand
  if (topic.startsWith("homeassistant/") && topic.endsWith("/config") && payload.startsWith("{")) {
    const String p = "{\"availability_topic\":\"" + availTopic() + "\"," + payload.substring(1);
    if (!mqtt.publish(topic.c_str(), p.c_str(), retain)) Serial.printf("MQTT zu lang: %s (%u)\n", topic.c_str(), p.length());
    return;
  }
  mqtt.publish(topic.c_str(), payload.c_str(), retain);
}

// MQTT-Ausgaben direkt aus einem Web-Handler lassen das Gerät unter Last neu starten. Die Relais schalten dort
// trotzdem sofort (Stopp und Ventil zu dürfen nicht auf loop() warten), nur die Meldung holt loop() nach.
static bool inWeb = false;
static uint16_t webPub = 0;  // Bit je Kanal: Zustand melden

// Schaltbefehle während der Update-Prüfung ließen das Gerät neu starten: die Prüfung braucht fast den ganzen
// Speicher. Ein Befehl bricht sie deshalb ab, updateTick() holt sie nach, wenn 10 s nichts geschaltet wurde.
static Ticker checkTicker;
static uint32_t lastWebAt = -10000UL;
static volatile bool webSeen = false;

static void webCommand() {
  lastWebAt = millis();
  webSeen = true;
}
static void checkGuard() {  // loop() steht während der Prüfung, daher über einen Ticker
  if (!webSeen) return;
  webSeen = false;
  updAbort();
}

static void publishSwitch(uint8_t i) {
  if (inWeb) {
    webPub |= 1 << i;
    return;
  }
  if (!isSwitchLike(i)) return;
  const bool on = relayOn(i);
  pub(String(gBase) + "/" + chId(i) + "/state", on ? "ON" : "OFF");
}

static void publishCover(uint8_t i) {
  if (inWeb) {
    webPub |= 1 << i;
    return;
  }
  if (!isRollladen(i)) return;
  const String base = String(gBase) + "/" + rlId(i);
  String st;
  if (moving[i]) st = moveOpen[i] ? "opening" : "closing";
  else if (posv[i] >= 99.5f) st = "open";
  else if (posv[i] <= 0.5f) st = "closed";
  else st = "stopped";
  // Position zuerst: HA entscheidet bei "stopped" nach der zuletzt gemeldeten Position, ob der Rollladen
  // offen oder zu ist. Käme sie danach, stünde nach einem frühen Stopp "geschlossen" bei 12 %
  const float lp = livePos(i);
  if (lp >= 0) pub(base + "/position", String((int)(lp + 0.5f)));
  pub(base + "/state", st);
}

static void publishLaufzeit(uint8_t i) {
  if (!hasLaufzeit(i)) return;
  const String base = String(gBase) + "/" + rlId(i);
  pub(base + "/laufzeit/state", String(lzc.on[i]));
  if (isRollladen(i)) pub(base + "/laufzeit_zu/state", String(lzc.zu[i]));
}

static void publishVent(uint8_t i) {
  if (isValve(i)) pub(gBase + "/" + chId(i) + "/max/state", String(vent.min[i]));
}

// ---------------------------------------------------------------- Discovery
// Ein HA-Gerät je Kanal (Rollladen = Auf-Kanal), Name = Kanalname, Bereich = Raum des Kanals
static String devJson(uint8_t i, const String &ident) {
  String s = String("\"device\":{\"identifiers\":[\"") + gBase + "_" + ident +
             "\"],\"name\":\"" + displayName(String(longName.name[i])) +
             "\",\"model\":\"16-Kanal Relais\",\"manufacturer\":\"xtreme house\"";
  // Bereich: Raum des Kanals, sonst der Ort des Geräts
  const String area = dev.room[i][0] ? String(dev.room[i]) : gMainRoom;
  if (area.length()) s += ",\"suggested_area\":\"" + area + "\"";
  return s + "}";
}

static void clearTopic(const String &t) { mqtt.publish(t.c_str(), "", true); }

static void publishDiscovery(uint8_t i) {
  const String id = chId(i);
  const String rid = rlId(i);
  const char *comp = compType(cfg.ch[i].gewerk);
  const String uid = String(gBase) + "_" + id;

  // Alle Typen außer dem aktuellen leeren (Entitätstyp wechseln)
  static const char *types[] = {"switch", "light", "fan", "siren", "valve", "lock"};
  for (const char *t : types) {
    if (String(t) != comp || !isSwitchLike(i))
      clearTopic("homeassistant/" + String(t) + "/" + uid + "/config");
  }
  if (isSwitchLike(i)) {
    // name null: die Entität heißt wie ihr Gerät, sonst steht der Name in Home Assistant doppelt da
    String p = "{\"name\":null,\"unique_id\":\"" + uid + "\",\"command_topic\":\"" + gBase + "/" + id +
               "/set\",\"state_topic\":\"" + gBase + "/" + id + "/state\",\"icon\":\"" + GEWERKE[cfg.ch[i].gewerk].icon + "\",";
    if (String(comp) == "valve")
      p += "\"payload_open\":\"ON\",\"payload_close\":\"OFF\",\"state_open\":\"ON\",\"state_closed\":\"OFF\",";
    else if (String(comp) == "lock")
      p += "\"payload_unlock\":\"ON\",\"payload_lock\":\"OFF\",\"state_unlocked\":\"ON\",\"state_locked\":\"OFF\",";
    else
      p += "\"payload_on\":\"ON\",\"payload_off\":\"OFF\",";
    // Ohne Vorlage schickt HA der Sirene JSON ({"state":"ON"}) statt ON/OFF. Ton, Dauer und Lautstärke kann das Relais nicht
    if (String(comp) == "siren")
      p += "\"command_template\":\"{{ value }}\",\"support_duration\":false,\"support_volume_set\":false,";
    if (cfg.ch[i].gewerk == 4) p += "\"device_class\":\"outlet\",";
    p += devJson(i, id) + "}";
    pub("homeassistant/" + String(comp) + "/" + uid + "/config", p);
  }

  // Rollladen: Cover
  const String covTopic = "homeassistant/cover/" + String(gBase) + "_" + rid + "/config";
  if (isRollladen(i)) {
    String p = "{\"name\":null,\"unique_id\":\"" + String(gBase) + "_" + rid + "\",\"command_topic\":\"" + gBase + "/" + rid +
               "/set\",\"state_topic\":\"" + gBase + "/" + rid + "/state\",\"position_topic\":\"" + gBase + "/" + rid +
               "/position\",\"payload_open\":\"OPEN\",\"payload_close\":\"CLOSE\",\"payload_stop\":\"STOP\",\"icon\":\"" +
               GEWERKE[cfg.ch[i].gewerk].icon + "\"";
    if (GEWERKE[cfg.ch[i].gewerk].devclass[0]) p += String(",\"device_class\":\"") + GEWERKE[cfg.ch[i].gewerk].devclass + "\"";
    p += "," + devJson(i, rid) + "}";
    pub(covTopic, p);
  } else {
    clearTopic(covTopic);
  }

  // Laufzeit-Zahlen (Config-Entitäten)
  const String lzAuf = "homeassistant/number/" + String(gBase) + "_" + rid + "_laufzeit/config";
  const String lzZu = "homeassistant/number/" + String(gBase) + "_" + rid + "_laufzeit_zu/config";
  if (hasLaufzeit(i)) {
    const String label = isTimed(i) ? "Laufzeit" : "Laufzeit Auf";
    pub(lzAuf, "{\"name\":\"" + label + "\",\"unique_id\":\"" + String(gBase) + "_" + rid + "_laufzeit\",\"command_topic\":\"" +
                   gBase + "/" + rid + "/laufzeit/set\",\"state_topic\":\"" + gBase + "/" + rid +
                   "/laufzeit/state\",\"min\":100,\"max\":3600000,\"step\":1,\"unit_of_measurement\":\"ms\",\"mode\":\"box\",\"entity_category\":\"config\"," +
                   devJson(i, rid) + "}");
  } else {
    clearTopic(lzAuf);
  }
  const String vt = "homeassistant/number/" + uid + "_max/config";
  if (isValve(i)) {
    pub(vt, "{\"name\":\"Maximale Öffnungszeit\",\"unique_id\":\"" + uid + "_max\",\"icon\":\"mdi:timer-lock-outline\",\"command_topic\":\"" +
                gBase + "/" + id + "/max/set\",\"state_topic\":\"" + gBase + "/" + id + "/max/state\",\"min\":1,\"max\":" + VENT_MAX_MIN +
                ",\"step\":1,\"unit_of_measurement\":\"min\",\"mode\":\"box\",\"entity_category\":\"config\"," + devJson(i, id) + "}");
  } else {
    clearTopic(vt);
  }
  if (isRollladen(i)) {
    pub(lzZu, "{\"name\":\"Laufzeit Zu\",\"unique_id\":\"" + String(gBase) + "_" + rid +
                  "_laufzeit_zu\",\"command_topic\":\"" + gBase + "/" + rid + "/laufzeit_zu/set\",\"state_topic\":\"" + gBase +
                  "/" + rid + "/laufzeit_zu/state\",\"min\":100,\"max\":3600000,\"step\":1,\"unit_of_measurement\":\"ms\",\"mode\":\"box\",\"entity_category\":\"config\"," +
                  devJson(i, rid) + "}");
  } else {
    clearTopic(lzZu);
  }
}

static void publishFwDiscovery();

static void publishAll() {
  publishFwDiscovery();
  for (uint8_t i = 0; i < NUM_CH; i++) {
    publishDiscovery(i);
    publishSwitch(i);
    publishCover(i);
    publishLaufzeit(i);
    publishVent(i);
  }
  dirtyPlan = true;
}

// ---------------------------------------------------------------- Befehle
static void switchCmd(uint8_t i, const String &p) {
  if (p == "OFF") valveOpen &= ~(1 << i);
  else if (p == "ON" && isValve(i) && !relayOn(i)) {
    valveOpen |= 1 << i;
    valveSince[i] = millis();
  }
  if (isTimed(i)) {
    if (p == "ON") {
      relaySet(i, true);
      sumUntil[i] = millis() + runtimeMs(i, true);
    } else if (p == "OFF") {
      sumUntil[i] = 0;
      relaySet(i, false);
    }
  } else if (p == "ON") {
    relaySet(i, true);
  } else if (p == "OFF") {
    relaySet(i, false);
  }
  publishSwitch(i);
}

static void setLaufzeit(uint8_t i, bool open, const String &p) {
  const uint32_t v = clampLz(p.toInt());
  if (open) lzc.on[i] = v;
  else lzc.zu[i] = v;
  saveLz();
  publishLaufzeit(i);
}

// ---------------------------------------------------------------- Zeitschaltuhr
static String cleanName(const String &in, size_t maxBytes = 24);
// Passt die Schaltzeit zum jetzigen Gewerk? Sonst bleibt sie gespeichert und wird übersprungen
static bool planFits(const XhSlot &s) {
  const uint8_t i = s.ch - 1;
  if (isRollladen(i)) return s.act == XP_OPEN || s.act == XP_CLOSE;
  return isSwitchLike(i) && s.act <= XP_ON;
}
static String planWhat(const XhSlot &s) {
  static const char *const T[] = {" Aus", " An", " Auf", " Zu"};
  return cleanName(longName.name[s.ch - 1], 32) + (s.act <= XP_CLOSE ? T[s.act] : "");
}
// Was sich planen lässt, für Weboberfläche und Home Assistant
static String planInfo() {
  String s;
  s.reserve(900);
  s = "\"max\":" + String(XH_PLAN_MAX) + ",\"ch\":[";
  bool first = true;
  for (uint8_t i = 0; i < NUM_CH; i++) {
    if (!isRollladen(i) && !isSwitchLike(i)) continue;
    s += String(first ? "" : ",") + "{\"c\":" + (i + 1) + ",\"n\":\"" + cleanName(longName.name[i], 32) + "\",\"a\":" + (isRollladen(i) ? "[\"open\",\"close\"]}" : "[\"on\",\"off\"]}");
    first = false;
  }
  return s + "]";
}
static void setPlan(const XhPlan &p) {
  dirtyPlan = true;  // auch ohne Änderung melden, Home Assistant wartet auf die Bestätigung
  if (!memcmp(&plan, &p, sizeof(plan))) return;
  plan = p;
  EEPROM.put(PLAN_OFF, plan);
  EEPROM.commit();
}
static void planFire(const XhSlot &s) {
  if (!planFits(s)) return;
  const uint8_t i = s.ch - 1;
  if (s.act <= XP_ON) switchCmd(i, s.act == XP_ON ? "ON" : "OFF");
  else coverMove(i, s.act == XP_OPEN);
}
static void planTick() {
  static uint32_t at = 0;
  static String shown;
  if (planNewPending) {
    planNewPending = false;
    setPlan(planNew);
  }
  const bool dirty = dirtyPlan && mqtt.connected();
  if (!dirty && millis() - at < 1000) return;
  at = millis();
  const time_t now = time(nullptr);
  planClock.tick(plan, now, planFire);
  if (!mqtt.connected()) return;
  if (dirty) {
    dirtyPlan = false;
    pub(gBase + "/plan/info", "{" + planInfo() + "}");
    pub(gBase + "/plan/state", xhPlanJson(plan));
    pub(gBase + "/plan_on/state", plan.on ? "ON" : "OFF");
  }
  const String next = xhPlanNextText(plan, now, planFits, planWhat);
  if (!dirty && next == shown) return;
  shown = next;
  pub(gBase + "/plan_next/state", next);
}

static const char TZ_LOCAL[] = "CET-1CEST,M3.5.0,M10.5.0/3";
static void timeTick() {
  xhClockKeep(planClock.last);
  static bool started = false;
  if (started || WiFi.status() != WL_CONNECTED) return;
  started = true;
  static String gw;  // configTime merkt sich nur den Zeiger
  gw = WiFi.gatewayIP().toString();
  configTime(TZ_LOCAL, gw.c_str(), "pool.ntp.org");  // zuerst der Router
}

static void scheduleRestart();
static void onMessage(char *topic, byte *payload, unsigned int len) {
  String t(topic);
  if (t == xhRebootTopic(gBase)) {
    scheduleRestart();
    return;
  }
  if (!t.endsWith("/set")) return;  // eigene Meldungen kommen über das Abo zurück
  String p;
  p.reserve(len);
  for (unsigned int k = 0; k < len; k++) p += (char)payload[k];
  const String pre = String(gBase) + "/";
  if (!t.startsWith(pre)) return;
  const String rest = t.substring(pre.length());
  if (rest == "plan/set") {
    XhPlan np = plan;
    DynamicJsonDocument d(3072);
    if (!deserializeJson(d, p.begin()) && xhPlanParse(d.as<JsonObjectConst>(), np, NUM_CH)) setPlan(np);
    else dirtyPlan = true;  // abgelehnt: den gültigen Stand noch einmal melden
    return;
  }
  if (rest == "plan_on/set") {
    if (p != "ON" && p != "OFF") return;
    XhPlan np = plan;
    np.on = p == "ON";
    setPlan(np);
    return;
  }
  if (rest.length() < 4) return;
  const String kind = rest.substring(0, 2);
  const int idx = rest.substring(2, 4).toInt();
  if (idx < 1 || idx > NUM_CH) return;
  const uint8_t i = idx - 1;
  if (kind == "ch" && rest.endsWith("/max/set")) {
    if (!isValve(i)) return;
    if (p.toInt() > 0) vent.min[i] = clampVent(p.toInt());
    saveVent();
    publishVent(i);
  } else if (kind == "ch" && rest.endsWith("/set")) {
    if (isSwitchLike(i)) switchCmd(i, p);
  } else if (kind == "rl") {
    const String cmd = rest.substring(4);  // genau vergleichen: auch die Laufzeit-Befehle enden auf "/set"
    if (cmd == "/set" && isRollladen(i)) {
      if (p == "OPEN") coverMove(i, true);
      else if (p == "CLOSE") coverMove(i, false);
      else if (p == "STOP") coverStop(i, true);
    } else if (cmd == "/laufzeit/set" && hasLaufzeit(i)) {
      if (p.toInt() > 0) setLaufzeit(i, true, p);
    } else if (cmd == "/laufzeit_zu/set" && isRollladen(i)) {
      if (p.toInt() > 0) setLaufzeit(i, false, p);
    }
  }
}

// ---------------------------------------------------------------- Speicher
static void loadDefaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = CFG_MAGIC;
  for (uint8_t i = 0; i < NUM_CH; i++) {
    snprintf(cfg.ch[i].name, sizeof(cfg.ch[i].name), "Kanal %u", i + 1);
    cfg.ch[i].type = TYPE_AUS;
    cfg.ch[i].laufzeit = 5;
    cfg.ch[i].laufzeit_zu = 5;
  }
}

static void copyStr(char *dst, size_t n, const String &s) {
  memset(dst, 0, n);
  size_t l = s.length();
  if (l > n - 1) {  // Umlaute nicht in der Mitte durchschneiden, Home Assistant verwirft sonst die Nachricht
    l = n - 1;
    while (l && ((uint8_t)s[l] & 0xC0) == 0x80) l--;
  }
  memcpy(dst, s.c_str(), l);
}

// Der gekürzte Name passt nicht zum langen: erster Start mit 0.1.49, oder eine ältere bzw. fremde Firmware hat
// ihn geändert. Dann gilt der gekürzte
static void loadLongNames() {
  EEPROM.get(CHNAME_OFF, longName);
  const bool ok = longName.magic == CHNAME_MAGIC;
  longName.magic = CHNAME_MAGIC;
  for (uint8_t i = 0; i < NUM_CH; i++) {
    longName.name[i][32] = 0;
    char cut[13];
    copyStr(cut, sizeof(cut), String(longName.name[i]));
    if (!ok || strcmp(cut, cfg.ch[i].name) != 0) copyStr(longName.name[i], sizeof(longName.name[i]), String(cfg.ch[i].name));
  }
}

// Laufzeiten laden. Beim ersten Start mit 0.1.17 werden die Sekunden aus der alten Kanalkonfig übernommen.
static void loadLz() {
  EEPROM.get(LZ_OFF, lzc);
  if (lzc.magic == LZ_MAGIC) return;
  lzc.magic = LZ_MAGIC;
  for (uint8_t i = 0; i < NUM_CH; i++) {
    const uint8_t a = cfg.ch[i].laufzeit, z = cfg.ch[i].laufzeit_zu;
    lzc.on[i] = clampLz((long)(a < 1 ? 5 : a) * 1000L);
    lzc.zu[i] = clampLz((long)(z < 1 ? 5 : z) * 1000L);
  }
  saveLz();
}

static void loadConfig() {
  EEPROM.get(0, cfg);
  if (cfg.magic != CFG_MAGIC) loadDefaults();
  // Lief vorher eine andere Firmware, kann ein Teil der Kanäle überschrieben sein: Die IR Bridge legt ihr WLAN ab
  // Byte 200 ab, mitten in den Kanälen. Dann stimmt keiner mehr sicher, und ein Relais darf nicht von Resten schalten
  uint32_t foreign;
  EEPROM.get(IR_NET_OFF, foreign);
  if (foreign == NET_MAGIC) loadDefaults();
  // Ein unbekannter Typ oder ein unbekanntes Gewerk führte beim Anmelden in Home Assistant zum Absturz
  for (uint8_t i = 0; i < NUM_CH; i++) {
    ChCfg &c = cfg.ch[i];
    c.name[12] = 0;
    if (c.type <= TYPE_ROLLLADEN && c.gewerk < NUM_GEW) continue;
    memset(&c, 0, sizeof(c));
    snprintf(c.name, sizeof(c.name), "Kanal %u", i + 1);
    c.laufzeit = c.laufzeit_zu = 5;
  }
  loadLongNames();
  loadLz();
  EEPROM.get(PLAN_OFF, plan);
  xhPlanCheck(plan, NUM_CH);
  EEPROM.get(VENT_OFF, vent);
  const bool ventOk = vent.magic == VENT_MAGIC;
  vent.magic = VENT_MAGIC;
  for (uint8_t i = 0; i < NUM_CH; i++)
    if (!ventOk || vent.min[i] < 1 || vent.min[i] > VENT_MAX_MIN) vent.min[i] = VENT_DEFAULT_MIN;
}

static void saveConfig() {
  cfg.magic = CFG_MAGIC;
  EEPROM.put(0, cfg);
  EEPROM.put(CHNAME_OFF, longName);
  EEPROM.commit();
}

static void loadNet() {
  EEPROM.get(NET_OFF, net);
#ifdef FORCE_RESEED
  net.magic = 0;  // Diagnose-Build: Netz-Einstellungen aus secrets.h neu setzen
#endif
  if (net.magic != NET_MAGIC) {
    memset(&net, 0, sizeof(net));
    net.magic = NET_MAGIC;
    copyStr(net.ssid1, sizeof(net.ssid1), SEED_SSID1);
    copyStr(net.pass1, sizeof(net.pass1), SEED_PASS1);
    copyStr(net.ssid2, sizeof(net.ssid2), SEED_SSID2);
    copyStr(net.pass2, sizeof(net.pass2), SEED_PASS2);
    copyStr(net.mqttHost, sizeof(net.mqttHost), SEED_MQTT_HOST);
    copyStr(net.mqttUser, sizeof(net.mqttUser), SEED_MQTT_USER);
    copyStr(net.mqttPass, sizeof(net.mqttPass), SEED_MQTT_PASS);
    net.mqttPort = 1883;
  }
  if (net.mqttPort == 0) net.mqttPort = 1883;
}

static void loadDev() {
  EEPROM.get(ROOM_OFF, dev);
  if (dev.magic != ROOM_MAGIC) {
    // Erste Umstellung: Räume vom alten Platz übernehmen
    memset(&dev, 0, sizeof(dev));
    dev.magic = ROOM_MAGIC;
    RoomCfgOld old;
    EEPROM.get(DEV_OFF, old);
    if (old.magic == DEV_MAGIC)
      for (uint8_t i = 0; i < NUM_CH; i++) {
        old.room[i][16] = 0;
        copyStr(dev.room[i], sizeof(dev.room[i]), String(old.room[i]));
      }
  }
  for (uint8_t i = 0; i < NUM_CH; i++) dev.room[i][32] = 0;
}

static void saveDev() {
  dev.magic = ROOM_MAGIC;
  EEPROM.put(ROOM_OFF, dev);
  RoomCfgOld old;  // gekürzt für ältere Versionen
  old.magic = DEV_MAGIC;
  for (uint8_t i = 0; i < NUM_CH; i++) copyStr(old.room[i], sizeof(old.room[i]), String(dev.room[i]));
  EEPROM.put(DEV_OFF, old);
  EEPROM.commit();
}

static void saveNet() {
  net.magic = NET_MAGIC;
  EEPROM.put(NET_OFF, net);
  EEPROM.commit();
}

// ---------------------------------------------------------------- WLAN / Setup-Netz
static void wifiTick() {
  if (WiFi.status() == WL_CONNECTED) {
    wifiLostSince = 0;
    if (apOn) {
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      apOn = false;
    }
    return;
  }
  if (!wifiLostSince) wifiLostSince = millis();
  const bool none = !net.ssid1[0] && !net.ssid2[0];
  if (!apOn && (none || millis() - wifiLostSince > AP_AFTER_MS)) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID);  // offen, nur solange kein WLAN verbunden ist
    apOn = true;
    Serial.println("Setup-Netz offen");
  }
  if (!none && !xhWifiScanBusy() && millis() - lastWifiTry > 10000) {
    lastWifiTry = millis();
    wifiMulti.run();
  }
}

// ---------------------------------------------------------------- MQTT-Verbindung
static uint32_t lastMqttTry = 0;

static void mqttConnectIfNeeded() {
  if (mqtt.connected()) return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastMqttTry < 5000) return;
  lastMqttTry = millis();
  if (!net.mqttHost[0]) return;
  const String cid = String(gBase) + "-" + String(ESP.getChipId(), HEX);
  const char *user = net.mqttUser[0] ? net.mqttUser : nullptr;
  const char *pass = net.mqttPass[0] ? net.mqttPass : nullptr;
  // Letzter Wille: der Broker meldet "offline", sobald das Modul wegbleibt
  if (!mqtt.connect(cid.c_str(), user, pass, availTopic().c_str(), 0, true, "offline")) {
    Serial.printf("MQTT Fehler %d\n", mqtt.state());
    return;
  }
  Serial.println("MQTT verbunden");
  mqtt.subscribe((String(gBase) + "/#").c_str());
  publishAll();
  pub(availTopic(), "online");  // zuletzt, damit HA die Zustände schon kennt
}

// ---------------------------------------------------------------- Web-API
static void scheduleRestart() {
  restartPending = true;
  restartAt = millis() + 1500;
}

template <typename T>
static String jsonStr(const T &doc) {
  String s;
  serializeJson(doc, s);
  return s;
}

// Die TLS-Verbindung der Update-Prüfung braucht fast den ganzen freien Speicher. Große JSON-Antworten
// währenddessen führten zum Absturz, deshalb kurz ablehnen (die Weboberfläche fragt von selbst erneut).
static bool busyChecking(AsyncWebServerRequest *req) {
  if (updState != "checking") return false;
  req->send(503, "application/json", "{\"ok\":false,\"busy\":true}");
  return true;
}

static void sendState(AsyncWebServerRequest *req) {
  if (busyChecking(req)) return;
  DynamicJsonDocument d(6144);
  JsonObject sys = d.createNestedObject("sys");
  sys["v"] = FW_VERSION;
  sys["up"] = millis() / 1000;
  sys["heap"] = ESP.getFreeHeap();
  sys["sta"] = WiFi.status() == WL_CONNECTED;
  sys["ip"] = WiFi.localIP().toString();
  sys["ssid"] = WiFi.SSID();
  sys["rssi"] = WiFi.RSSI();
  sys["ap"] = apOn;
  sys["mqtt"] = mqtt.connected();
  sys["reset"] = ESP.getResetReason();
  sys["i2c"] = mcpFound ? mcpAddr : 0;  // 0 = Relais-Baustein nicht gefunden
  sys["i2cSwap"] = mcpFound && mcpSwap;
  JsonArray ch = d.createNestedArray("ch");
  for (uint8_t i = 0; i < NUM_CH; i++) {
    JsonObject o = ch.createNestedObject();
    o["n"] = longName.name[i];
    o["t"] = cfg.ch[i].type;
    o["g"] = cfg.ch[i].gewerk;
    o["occ"] = occupied(i);
    o["rl"] = isRollladen(i);
    o["sum"] = isTimed(i);
    o["sw"] = isSwitchLike(i);
    o["on"] = relayOn(i);
    o["pos"] = (int)livePos(i);
    if (isValve(i) && relayOn(i) && (valveOpen >> i & 1)) {  // Sekunden bis zum Schließen
      const uint32_t el = millis() - valveSince[i], lim = valveLimitMs(i);
      o["left"] = el < lim ? (lim - el + 999) / 1000 : 0;
    }
    o["mv"] = moving[i] ? (moveOpen[i] ? "o" : "c") : "";
  }
  req->send(200, "application/json", jsonStr(d));
}

static void sendConfig(AsyncWebServerRequest *req) {
  if (busyChecking(req)) return;
  DynamicJsonDocument d(6144);
  d["id"] = gBase;
  d["name"] = gMainName;
  d["groom"] = gMainRoom;
  JsonArray ch = d.createNestedArray("ch");
  for (uint8_t i = 0; i < NUM_CH; i++) {
    JsonObject o = ch.createNestedObject();
    o["t"] = cfg.ch[i].type;
    o["n"] = longName.name[i];
    o["g"] = cfg.ch[i].gewerk;
    o["lz"] = lzc.on[i];
    o["lzz"] = lzc.zu[i];
    o["vm"] = vent.min[i];
    o["r"] = dev.room[i];
  }
  JsonObject nw = d.createNestedObject("net");
  nw["ssid1"] = net.ssid1;
  nw["ssid2"] = net.ssid2;
  nw["host"] = net.mqttHost;
  nw["port"] = net.mqttPort;
  nw["user"] = net.mqttUser;
  nw["hasPass1"] = net.pass1[0] != 0;
  nw["hasPass2"] = net.pass2[0] != 0;
  nw["hasMqttPass"] = net.mqttPass[0] != 0;
  req->send(200, "application/json", jsonStr(d));
}

// Body-Puffer für POST mit JSON. Die Bibliothek gibt _tempObject mit free() frei, daher malloc/free.
static void bodyCollect(AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
  if (total == 0 || total > 6144) return;
  if (index == 0) {
    if (req->_tempObject) free(req->_tempObject);
    req->_tempObject = malloc(total + 1);
  }
  if (!req->_tempObject) return;
  memcpy((uint8_t *)req->_tempObject + index, data, len);
  if (index + len >= total) ((char *)req->_tempObject)[total] = 0;
}

static String takeBody(AsyncWebServerRequest *req) {
  String s = req->_tempObject ? String((char *)req->_tempObject) : String();
  if (req->_tempObject) free(req->_tempObject);
  req->_tempObject = nullptr;
  return s;
}

static bool publishAllPending = false;

// Raum je Kanal aus den Kanalobjekten ("r"); fehlt das Feld, bleibt der Raum unverändert
static void applyRoomsJson(JsonArrayConst ch) {
  for (uint8_t i = 0; i < NUM_CH && i < ch.size(); i++) {
    JsonObjectConst o = ch[i].as<JsonObjectConst>();
    if (o.isNull() || !o["r"].is<const char *>()) continue;
    copyStr(dev.room[i], sizeof(dev.room[i]), String(o["r"].as<const char *>()));
  }
}

static void applyChannelsJson(JsonArrayConst ch, bool seconds) {
  for (uint8_t i = 0; i < NUM_CH && i < ch.size(); i++) {
    JsonObjectConst o = ch[i].as<JsonObjectConst>();
    if (o.isNull()) continue;
    ChCfg &c = cfg.ch[i];
    if (o.containsKey("t")) c.type = o["t"].as<int>() % 3;
    if (o.containsKey("n") && o["n"].is<const char *>()) {
      copyStr(longName.name[i], sizeof(longName.name[i]), String(o["n"].as<const char *>()));
      copyStr(c.name, sizeof(c.name), String(longName.name[i]));
    }
    if (o.containsKey("g")) {
      int g = o["g"].as<int>();
      c.gewerk = (g >= 0 && g < NUM_GEW) ? g : 0;
    }
    // lz/lzz in Millisekunden; ältere Exporte (Format 1) in Sekunden
    if (o.containsKey("lz")) lzc.on[i] = clampLz(seconds ? o["lz"].as<long>() * 1000L : o["lz"].as<long>());
    if (o["vm"].is<int>()) vent.min[i] = clampVent(o["vm"].as<int>());
    if (o.containsKey("lzz")) lzc.zu[i] = clampLz(seconds ? o["lzz"].as<long>() * 1000L : o["lzz"].as<long>());
  }
}

// ---------------------------------------------------------------- Gerätename / MQTT-Kennung
struct NameCfg {
  uint32_t magic;
  char ort[24];     // nicht mehr benutzt, bleibt für die Speicherstruktur
  uint8_t longId;   // 1 = MQTT-Kennung aus dem ganzen Namen. War früher immer 0 (Ende von ort)
  char gname[25];   // Gerätename des Hauptgeräts
  char groom[25];   // Raum des Hauptgeräts
};
static const int NAME_OFF = 980;  // EEPROM bis 2048 Byte erweitert
static const uint32_t NAME_MAGIC = 0x4E414D31;  // "NAM1"
static bool renamePending = false;
// Bis 0.1.42 hatte die Kennung höchstens 16 Zeichen vom Namen. Vorhandene Geräte behalten sie, damit in
// Home Assistant nichts neu entsteht. Erst ein neuer Name bekommt die volle Länge
static bool gLongId = false;
static const size_t SLUG_OLD = 16, SLUG_MAX = 48;

static String cleanName(const String &in, size_t maxBytes) {
  String o;
  for (size_t i = 0; i < in.length() && o.length() < 64; i++) {
    const char c = in[i];
    if (c == '"' || c == '\\' || (uint8_t)c < 32) continue;
    o += c;
  }
  char cut[33];  // kürzt ohne halbe Umlaute
  o.trim();
  copyStr(cut, min(maxBytes + 1, sizeof(cut)), o);
  o = cut;
  o.trim();
  return o;
}

// "Küche Ost" -> "kueche-ost", nur Kleinbuchstaben, Ziffern und Bindestrich
static String slugName(const String &in, size_t maxLen) {
  String s;
  bool dash = false;
  for (size_t i = 0; i < in.length() && s.length() < maxLen; i++) {
    const uint8_t c = in[i];
    if (c == 0xC3 && i + 1 < in.length()) {  // UTF-8 Umlaute
      const uint8_t d = in[++i];
      const char *r = nullptr;
      if (d == 0xA4 || d == 0x84) r = "ae";
      else if (d == 0xB6 || d == 0x96) r = "oe";
      else if (d == 0xBC || d == 0x9C) r = "ue";
      else if (d == 0x9F) r = "ss";
      if (r) { s += r; dash = false; }
      else if (!dash && s.length()) { s += '-'; dash = true; }
      continue;
    }
    if (c >= 'A' && c <= 'Z') { s += (char)(c + 32); dash = false; }
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { s += (char)c; dash = false; }
    else if (!dash && s.length()) { s += '-'; dash = true; }
  }
  while (s.length() && s[s.length() - 1] == '-') s.remove(s.length() - 1);
  return s;
}

static String baseFor(const String &name) {
  const String slug = slugName(name, gLongId ? SLUG_MAX : SLUG_OLD);
  return slug.length() ? String(BASE_DEFAULT) + "-" + slug : String(BASE_DEFAULT);
}

// Nicht beschriebene EEPROM-Bytes sind 0xFF: als leer werten
static String eepStr(const char *src, size_t n) {
  String s;
  for (size_t i = 0; i < n - 1 && src[i] && (uint8_t)src[i] != 0xFF; i++) s += src[i];
  return s;
}

static void loadName() {
  NameCfg n;
  EEPROM.get(NAME_OFF, n);
  gLongId = n.magic == NAME_MAGIC && n.longId == 1;
  if (n.magic == NAME_MAGIC) {
    gMainName = eepStr(n.gname, sizeof(n.gname));
    gMainRoom = eepStr(n.groom, sizeof(n.groom));
  } else {
    gMainName = "";
    gMainRoom = "";
  }
  gBase = baseFor(gMainName);
}

static void saveName(const String &mname, const String &mroom) {
  NameCfg n;
  memset(&n, 0, sizeof(n));
  n.magic = NAME_MAGIC;
  n.longId = gLongId ? 1 : 0;
  copyStr(n.gname, sizeof(n.gname), mname);
  copyStr(n.groom, sizeof(n.groom), mroom);
  EEPROM.put(NAME_OFF, n);
  EEPROM.commit();
}

static String mainTitle() {
  return gMainName.length() ? gMainName : String("16 Kanal Relais");
}

// Alte Discovery-Einträge leeren, damit in HA keine Geister-Entitäten übrig bleiben
static void clearDiscovery(const String &base) {
  static const char *comps[] = {"light", "switch", "fan", "valve", "siren", "lock"};
  for (uint8_t i = 0; i < NUM_CH; i++) {
    for (const char *c : comps) clearTopic("homeassistant/" + String(c) + "/" + base + "_" + chId(i) + "/config");
    const String rid = rlId(i);
    clearTopic("homeassistant/cover/" + base + "_" + rid + "/config");
    clearTopic("homeassistant/number/" + base + "_" + chId(i) + "_max/config");
    clearTopic("homeassistant/number/" + base + "_" + rid + "_laufzeit/config");
    clearTopic("homeassistant/number/" + base + "_" + rid + "_laufzeit_zu/config");
  }
  clearTopic("homeassistant/update/" + base + "_fw/config");
  clearTopic(xhIpDiscoveryTopic(base));
  clearTopic(xhRebootDiscoveryTopic(base));
  for (uint8_t i = 0; i < NUM_CH; i++) {
    for (const char *t : {"/state", "/max/state"}) clearTopic(base + "/" + chId(i) + t);
    for (const char *t : {"/state", "/laufzeit/state", "/laufzeit_zu/state"}) clearTopic(base + "/" + rlId(i) + t);
  }
  clearTopic(base + "/fw/state");
  clearTopic(base + "/availability");
  clearTopic("homeassistant/switch/" + base + "_plan/config");
  clearTopic("homeassistant/sensor/" + base + "_plan_next/config");
  for (const char *t : {"/plan/info", "/plan/state", "/plan_on/state", "/plan_next/state"}) clearTopic(base + t);
}

// Firmware-Stand für HA: installierte und neueste Version aus der GitHub-Prüfung
static void publishFwState() {
  const String latest = updLatest.length() ? updLatest : String(FW_VERSION);
  String p = String("{\"installed_version\":\"") + FW_VERSION + "\",\"latest_version\":\"" + latest +
             "\",\"release_url\":\"https://github.com/" UPD_REPO "/releases\",\"ip\":\"" +
             WiFi.localIP().toString() + "\"}";
  pub(gBase + "/fw/state", p);
}

static String mainArea() {
  return gMainRoom;
}

static void publishFwDiscovery() {
  String p = String("{\"name\":\"Firmware\",\"unique_id\":\"") + gBase + "_fw\",\"state_topic\":\"" + gBase +
             // "ip" im Status ist nur für den IP-Sensor, die Update-Entität lehnt unbekannte Felder ab
             "/fw/state\",\"value_template\":\"{{ dict(value_json.items()|rejectattr(0,'eq','ip'))|tojson }}\",\"entity_category\":\"config\",\"device_class\":\"firmware\",\"device\":{\"identifiers\":[\"" +
             gBase + "\"],\"name\":\"" + mainTitle() +
             "\",\"model\":\"16-Kanal Relais\",\"manufacturer\":\"xtreme house\",\"sw_version\":\"" FW_VERSION "\"" +
             (mainArea().length() ? String(",\"suggested_area\":\"") + mainArea() + "\"" : String("")) + "}}";
  pub("homeassistant/update/" + gBase + "_fw/config", p);
  // IP-Adresse als Diagnose-Sensor, aus demselben Firmware-Status
  pub(xhIpDiscoveryTopic(gBase), xhIpDiscoveryPayload(gBase, mainTitle(), "16-Kanal Relais", mainArea()));
  pub(xhRebootDiscoveryTopic(gBase), xhRebootDiscoveryPayload(gBase, mainTitle(), "16-Kanal Relais", mainArea(), FW_VERSION));
  const String devRef = ",\"device\":{\"identifiers\":[\"" + gBase + "\"]}}";
  pub("homeassistant/switch/" + gBase + "_plan/config",
      "{\"name\":\"Zeitschaltuhr\",\"unique_id\":\"" + gBase + "_plan\",\"icon\":\"mdi:calendar-clock\",\"entity_category\":\"config\",\"command_topic\":\"" +
          gBase + "/plan_on/set\",\"state_topic\":\"" + gBase + "/plan_on/state\"" + devRef);
  pub("homeassistant/sensor/" + gBase + "_plan_next/config",
      "{\"name\":\"Nächste Schaltung\",\"unique_id\":\"" + gBase + "_plan_next\",\"icon\":\"mdi:clock-outline\",\"entity_category\":\"diagnostic\",\"state_topic\":\"" +
          gBase + "/plan_next/state\"" + devRef);
  publishFwState();
}

// Zeitschaltuhr: next = [Schaltzeit, Tage ab heute], wd = heutiger Wochentag (0 = Montag)
static void sendPlan(AsyncWebServerRequest *req) {
  if (busyChecking(req)) return;
  const time_t now = time(nullptr);
  String s = xhPlanJson(plan);
  s.remove(s.length() - 1);
  s += "," + planInfo();
  if (now > 1700000000) {
    const int32_t lm = xhLocalMinute(now);
    uint8_t days = 0;
    const int i = xhPlanNext(plan, lm, days, planFits);
    s += ",\"time\":" + String((uint32_t)now) + ",\"wd\":" + String(xhWeekday(lm));
    if (i >= 0) s += ",\"next\":[" + String(i) + "," + String(days) + "]";
  }
  req->send(200, "application/json", s + "}");
}

// Speichern und Melden übernimmt loop()
static void applyPlan(AsyncWebServerRequest *req) {
  String body = takeBody(req);
  if (busyChecking(req)) return;
  DynamicJsonDocument d(3072);
  XhPlan p = planNewPending ? planNew : plan;
  if (deserializeJson(d, body.begin()) || !xhPlanParse(d.as<JsonObjectConst>(), p, NUM_CH)) {
    req->send(400, "application/json", "{\"ok\":false,\"err\":\"plan\"}");
    return;
  }
  planNew = p;
  planNewPending = true;
  req->send(200, "application/json", "{\"ok\":true}");
}

static void applyConfig(AsyncWebServerRequest *req) {
  const String body = takeBody(req);
  if (busyChecking(req)) return;
  DynamicJsonDocument d(4096);
  if (deserializeJson(d, body)) {
    req->send(400, "application/json", "{\"ok\":false}");
    return;
  }
  applyChannelsJson(d["ch"].as<JsonArray>(), false);
  saveLz();
  saveVent();
  applyRoomsJson(d["ch"].as<JsonArray>());
  saveDev();
  saveConfig();
  // Nicht hier veröffentlichen: MQTT-Ausgaben in der HTTP-Callback-Umgebung lösen einen Watchdog-Reset aus.
  if (d["name"].is<const char *>() || d["groom"].is<const char *>()) {
    const String nm = d["name"].is<const char *>() ? cleanName(String(d["name"].as<const char *>())) : gMainName;
    const String rm = d["groom"].is<const char *>() ? cleanName(String(d["groom"].as<const char *>())) : gMainRoom;
    if (nm != gMainName || rm != gMainRoom) {
      if (slugName(nm, SLUG_MAX) != slugName(gMainName, SLUG_MAX)) gLongId = true;
      const bool slugChanged = baseFor(nm) != gBase;  // nur dann neue MQTT-Kennung
      gMainName = nm;
      gMainRoom = rm;
      if (slugChanged) renamePending = true;
      else saveName(gMainName, gMainRoom);
    }
  }
  publishAllPending = true;
  if (renamePending) req->send(200, "application/json", "{\"ok\":true,\"restart\":true}");
  else req->send(200, "application/json", "{\"ok\":true}");
}

static void applyNetJson(JsonObjectConst d) {
  // Neues WLAN ohne Passwort: altes Passwort nicht übernehmen
  if (d.containsKey("ssid1")) {
    const String s = d["ssid1"].as<String>();
    if (s != String(net.ssid1)) net.pass1[0] = 0;
    copyStr(net.ssid1, sizeof(net.ssid1), s);
  }
  if (d.containsKey("ssid2")) {
    const String s = d["ssid2"].as<String>();
    if (s != String(net.ssid2)) net.pass2[0] = 0;
    copyStr(net.ssid2, sizeof(net.ssid2), s);
  }
  if (d.containsKey("pass1") && String(d["pass1"].as<String>()).length()) copyStr(net.pass1, sizeof(net.pass1), d["pass1"].as<String>());
  if (d.containsKey("pass2") && String(d["pass2"].as<String>()).length()) copyStr(net.pass2, sizeof(net.pass2), d["pass2"].as<String>());
  if (d.containsKey("host")) copyStr(net.mqttHost, sizeof(net.mqttHost), d["host"].as<String>());
  if (d.containsKey("port")) {
    int p = d["port"].as<int>();
    net.mqttPort = (p < 1 || p > 65535) ? 1883 : p;
  }
  if (d.containsKey("user")) copyStr(net.mqttUser, sizeof(net.mqttUser), d["user"].as<String>());
  if (d.containsKey("mqttPass") && String(d["mqttPass"].as<String>()).length())
    copyStr(net.mqttPass, sizeof(net.mqttPass), d["mqttPass"].as<String>());
}

static void applyNetwork(AsyncWebServerRequest *req) {
  const String body = takeBody(req);
  if (busyChecking(req)) return;
  DynamicJsonDocument d(1024);
  if (deserializeJson(d, body)) {
    req->send(400, "application/json", "{\"ok\":false}");
    return;
  }
  const NetCfg before = net;
  applyNetJson(d.as<JsonObjectConst>());
  const bool changed = memcmp(&before, &net, sizeof(NetCfg)) != 0;
  saveNet();
  req->send(200, "application/json", "{\"ok\":true}");
  if (changed) scheduleRestart();
}

static bool parseIntParam(AsyncWebServerRequest *req, const char *name, int &out) {
  if (!req->hasParam(name)) return false;
  out = req->getParam(name)->value().toInt();
  return true;
}

// ---------------------------------------------------------------- Export / Import
static String configPlainJson(bool secrets) {
  DynamicJsonDocument d(6144);
  JsonArray ch = d.createNestedArray("ch");
  for (uint8_t i = 0; i < NUM_CH; i++) {
    JsonObject o = ch.createNestedObject();
    o["t"] = cfg.ch[i].type;
    o["n"] = longName.name[i];
    o["g"] = cfg.ch[i].gewerk;
    o["lz"] = lzc.on[i];
    o["lzz"] = lzc.zu[i];
    o["vm"] = vent.min[i];
    o["r"] = dev.room[i];
  }
  if (secrets) {
    JsonObject nw = d.createNestedObject("net");
    nw["ssid1"] = net.ssid1;
    nw["pass1"] = net.pass1;
    nw["ssid2"] = net.ssid2;
    nw["pass2"] = net.pass2;
    nw["host"] = net.mqttHost;
    nw["port"] = net.mqttPort;
    nw["user"] = net.mqttUser;
    nw["mqttPass"] = net.mqttPass;
  }
  String s = jsonStr(d);
  s.remove(s.length() - 1);
  return s + ",\"plan\":" + xhPlanJson(plan) + "}";
}

// Body: {"secrets":bool,"pass":"..."}. Antwort: Exportdatei als JSON.
static void applyExport(AsyncWebServerRequest *req) {
  const String body = takeBody(req);
  if (busyChecking(req)) return;
  DynamicJsonDocument in(512);
  if (deserializeJson(in, body)) {
    req->send(400, "application/json", "{\"ok\":false,\"err\":\"body\"}");
    return;
  }
  const bool secrets = in["secrets"] | false;
  const String pass = in["pass"] | "";
  const String plain = configPlainJson(secrets);
  if (!secrets) {
    req->send(200, "application/json", "{\"format\":\"relais16-config\",\"version\":2,\"encrypted\":false,\"config\":" + plain + "}");
    return;
  }
  if (pass.length() < 8) {
    req->send(400, "application/json", "{\"ok\":false,\"err\":\"pass\"}");
    return;
  }
  String s, iv, dt, mc;
  if (!sealConfig(pass, (const uint8_t *)plain.c_str(), plain.length(), s, iv, dt, mc)) {
    req->send(500, "application/json", "{\"ok\":false,\"err\":\"crypto\"}");
    return;
  }
  String out = "{\"format\":\"relais16-config\",\"version\":2,\"encrypted\":true,\"kdf\":\"PBKDF2-HMAC-SHA256\",\"iter\":";
  out += String(KDF_ITER) + ",\"salt\":\"" + s + "\",\"iv\":\"" + iv + "\",\"data\":\"" + dt + "\",\"mac\":\"" + mc + "\"}";
  req->send(200, "application/json", out);
}

// Body: Exportdatei (verschlüsselt oder nicht) plus optional "pass".
static void applyImport(AsyncWebServerRequest *req) {
  String body = takeBody(req);
  if (busyChecking(req)) return;
  // Die Texte bleiben im Body bzw. in buf stehen, das spart die Hälfte des Arbeitsspeichers
  DynamicJsonDocument d(body.indexOf("\"encrypted\":true") >= 0 ? 1024 : 5632);
  if (deserializeJson(d, body.begin()) || String(d["format"] | "") != "relais16-config") {
    req->send(400, "application/json", "{\"ok\":false,\"err\":\"format\"}");
    return;
  }
  DynamicJsonDocument pd(0);
  std::unique_ptr<uint8_t, decltype(&free)> plainBuf(nullptr, free);
  JsonObjectConst root;
  if (d["encrypted"] | false) {
    const String pass = d["pass"] | "";
    const size_t cap = 3600;
    uint8_t *buf = (uint8_t *)malloc(cap);
    size_t len = 0;
    const bool ok = buf && openConfig(pass, d["salt"] | "", d["iv"] | "", d["data"] | "", d["mac"] | "", buf, cap, len);
    if (!ok) {
      if (buf) free(buf);
      req->send(403, "application/json", "{\"ok\":false,\"err\":\"pass\"}");
      return;
    }
    plainBuf.reset(buf);
    pd = DynamicJsonDocument(5632);
    if (deserializeJson(pd, (char *)buf, len)) {
      req->send(400, "application/json", "{\"ok\":false,\"err\":\"data\"}");
      return;
    }
    root = pd.as<JsonObjectConst>();
  } else {
    root = d["config"].as<JsonObjectConst>();
  }
  if (root.isNull()) {
    req->send(400, "application/json", "{\"ok\":false,\"err\":\"data\"}");
    return;
  }
  if (root.containsKey("plan")) {
    XhPlan p = plan;
    if (!xhPlanParse(root["plan"].as<JsonObjectConst>(), p, NUM_CH)) {
      req->send(400, "application/json", "{\"ok\":false,\"err\":\"data\"}");
      return;
    }
    planNew = p;
    planNewPending = true;
  }
  applyChannelsJson(root["ch"].as<JsonArrayConst>(), (d["version"] | 1) < 2);
  saveLz();
  saveVent();
  applyRoomsJson(root["ch"].as<JsonArrayConst>());
  saveDev();
  saveConfig();
  bool restart = false;
  if (root.containsKey("net")) {
    const NetCfg before = net;
    applyNetJson(root["net"].as<JsonObjectConst>());
    restart = memcmp(&before, &net, sizeof(NetCfg)) != 0;
    saveNet();
  }
  publishAllPending = true;
  req->send(200, "application/json", restart ? "{\"ok\":true,\"restart\":true}" : "{\"ok\":true,\"restart\":false}");
  if (restart) scheduleRestart();
}

static void setupWeb() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) { xhSendUi(req, UI_PARTS, UI_PARTS_N); });

  // Alte Adressen weiterleiten
  server.on("/relais", HTTP_GET, [](AsyncWebServerRequest *req) { req->redirect("/#relais"); });
  server.on("/konfig", HTTP_GET, [](AsyncWebServerRequest *req) { req->redirect("/#konfig"); });
  server.on("/laufzeit", HTTP_GET, [](AsyncWebServerRequest *req) { req->redirect("/#konfig"); });

  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest *req) {
    req->send(200, "application/json", "{\"ok\":true}");
    scheduleRestart();
  });
  server.on("/api/config", HTTP_GET, sendConfig);
  server.on("/api/wifi", HTTP_GET, [](AsyncWebServerRequest *req) {
    if (busyChecking(req)) return;
    xhWifiScanSend(req);
  });
  server.on("/api/plan", HTTP_GET, sendPlan);
  server.on("/api/plan", HTTP_POST, applyPlan, nullptr, bodyCollect);
  server.on("/api/config", HTTP_POST, applyConfig, nullptr, bodyCollect);
  server.on("/api/network", HTTP_POST, applyNetwork, nullptr, bodyCollect);
  server.on("/api/export", HTTP_POST, applyExport, nullptr, bodyCollect);
  server.on("/api/import", HTTP_POST, applyImport, nullptr, bodyCollect);

  server.on("/api/relay", HTTP_POST, [](AsyncWebServerRequest *req) {
    int ch = 0, v = 0;
    if (parseIntParam(req, "ch", ch) && parseIntParam(req, "v", v) && ch >= 1 && ch <= NUM_CH && isSwitchLike(ch - 1)) {
      webCommand();
      inWeb = true;
      switchCmd(ch - 1, v ? "ON" : "OFF");
      inWeb = false;
      req->send(200, "application/json", "{\"ok\":true}");
    } else {
      req->send(400, "application/json", "{\"ok\":false}");
    }
  });

  server.on("/api/cover", HTTP_POST, [](AsyncWebServerRequest *req) {
    int ch = 0;
    if (parseIntParam(req, "ch", ch) && req->hasParam("a") && ch >= 1 && ch <= NUM_CH && isRollladen(ch - 1)) {
      const String a = req->getParam("a")->value();
      webCommand();
      inWeb = true;
      if (a == "open") coverMove(ch - 1, true);
      else if (a == "close") coverMove(ch - 1, false);
      else if (a == "stop") coverStop(ch - 1, true);
      inWeb = false;
      req->send(200, "application/json", "{\"ok\":true}");
    } else {
      req->send(400, "application/json", "{\"ok\":false}");
    }
  });

  // GitHub-Update: Prüfung und Installation laufen in loop()
  server.on(
      "/api/update/check", HTTP_POST, [](AsyncWebServerRequest *req) {
      updCheckReq = true;
      req->send(200, "application/json", "{\"ok\":true}");
    });

  server.on("/api/update/info", HTTP_GET, [](AsyncWebServerRequest *req) {
    String s = String("{\"cur\":\"") + FW_VERSION + "\",\"latest\":\"" + updLatest +
               "\",\"avail\":" + (updAvail ? "true" : "false") + ",\"st\":\"" + updState +
               "\",\"url\":\"" + updUrl + "\",\"err\":\"" + updErr + "\"}";
    req->send(200, "application/json", s);
  });

  // Firmware-Update: .bin hochladen, danach Neustart
  xhUpdateRoute(server, [](AsyncWebServerRequest *, bool) { return true; }, scheduleRestart);

  server.onNotFound([](AsyncWebServerRequest *req) { req->send(404, "text/plain", "Not found"); });
  server.begin();
}

// ---------------------------------------------------------------- Setup / Loop
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nrelais16 start, Version " FW_VERSION);
  EEPROM.begin(EEPROM_SIZE);
  loadConfig();
  xhClockRestore(TZ_LOCAL, planClock.last);  // läuft nach einem Neustart auch ohne WLAN weiter
  loadNet();
  loadDev();
  loadName();
#ifdef FORCE_RESEED
  saveNet();
#endif
  mcpInit();
  for (uint8_t i = 0; i < NUM_CH; i++) {
    posv[i] = -1;
    moving[i] = false;
    sumUntil[i] = 0;
  }
  valveTicker.attach_ms(250, valveGuard);
  checkTicker.attach_ms(20, checkGuard);
  loadPositions();
  // Fünfmal kurz Strom aus und ein: WLAN vergessen, danach öffnet das Gerät sein Setup-Netz.
  // Sektor 2 im sonst ungenutzten Dateisystem-Bereich, davor liegen die Positionen
  const bool wifiForgotten = xhPowerReset(FS_PHYS_ADDR + 2 * XH_RESET_SECTOR);
  if (wifiForgotten) {
    memset(net.ssid1, 0, sizeof(net.ssid1));
    memset(net.pass1, 0, sizeof(net.pass1));
    memset(net.ssid2, 0, sizeof(net.ssid2));
    memset(net.pass2, 0, sizeof(net.pass2));
    saveNet();
    xhPowerResetDone();
    Serial.println("WLAN-Daten gelöscht");
  }
  WiFi.mode(WIFI_STA);
  if (wifiForgotten) {  // auch Zugangsdaten, die der Chip selbst gespeichert hat
    WiFi.persistent(true);
    WiFi.disconnect();
    WiFi.persistent(false);
  }
  xhHostBegin(gMainName.c_str(), gBase.c_str());
  WiFi.setAutoReconnect(true);
  if (net.ssid1[0]) wifiMulti.addAP(net.ssid1, net.pass1);
  if (net.ssid2[0]) wifiMulti.addAP(net.ssid2, net.pass2);
  mqtt.setServer(net.mqttHost, net.mqttPort);
  mqtt.setBufferSize(1280);
  mqtt.setCallback(onMessage);
  ArduinoOTA.begin(false);  // den Namensdienst startet xhHostTick()
  setupWeb();
}

void loop() {
  xhPowerResetLoop();
  wifiTick();
  xhWifiScanTick(true);  // die Suche von wifiMulti blockiert, läuft hier also nie gleichzeitig
  xhHostTick(gMainName.c_str(), gBase.c_str());
  ArduinoOTA.handle();
  mqttConnectIfNeeded();
  mqtt.loop();
  coverTick();
  savePositions();
  timeTick();
  planTick();
  if (webPub) {
    const uint16_t done = webPub;
    webPub &= ~done;
    for (uint8_t i = 0; i < NUM_CH; i++) {
      if (!(done >> i & 1)) continue;
      publishSwitch(i);
      publishCover(i);
    }
  }
  if (valvePub) {
    const uint16_t done = valvePub;
    valvePub &= ~done;
    for (uint8_t i = 0; i < NUM_CH; i++)
      if (done >> i & 1) publishSwitch(i);
  }
  for (uint8_t i = 0; i < NUM_CH; i++) {
    if (sumUntil[i] && (int32_t)(millis() - sumUntil[i]) >= 0) {
      sumUntil[i] = 0;
      relaySet(i, false);
      publishSwitch(i);
    }
  }
  if (renamePending) {
    renamePending = false;
    if (mqtt.connected()) {
      clearDiscovery(gBase);  // solange der alte Name gilt
      mqtt.disconnect();      // sauber abmelden, sonst meldet der Broker die alte Kennung als "offline"
    }
    saveName(gMainName, gMainRoom);
    gBase = baseFor(gMainName);
    scheduleRestart();
    Serial.println("Gerätename geändert, Neustart");
  }
  {
    static uint32_t fwPubAt = 0;
    if (mqtt.connected() && millis() - fwPubAt > 60000) {
      fwPubAt = millis();
      publishFwState();
      pub(availTopic(), "online");
    }
  }
  if (publishAllPending && mqtt.connected()) {
    publishAllPending = false;
    publishAll();
  }
  // Die Prüfung blockiert loop() einige Sekunden: nicht während einer Fahrt oder eines Summer-Impulses
  bool timed = false;
  for (uint8_t i = 0; i < NUM_CH; i++) timed |= moving[i] || sumUntil[i];
  if (!timed && millis() - lastWebAt > 10000) updateTick();
  // Kein Weg zurück ins WLAN: neu starten, aber nur solange nichts eingeschaltet ist
  if (!restartPending && xhWifiRescue(net.ssid1[0] || net.ssid2[0], !timed && !olat[0] && !olat[1])) scheduleRestart();
  if (restartPending && (int32_t)(millis() - restartAt) >= 0) {
    // Laufende Fahrten sauber beenden, damit die erreichte Position erhalten bleibt
    for (uint8_t i = 0; i < NUM_CH; i++)
      if (moving[i]) coverStop(i, true);
    savePositions();
    ESP.restart();
  }
}
