// Wetterstation – Firmware 3.5: Display ohne Flackern (Offscreen-Puffer, Übertragung nur bei Änderung, Helligkeit in
// kleinen Schritten), Update per WLAN (ArduinoOTA, nur nach Freigabe am Gerät, Rückfall auf die alte Firmware).
// Vorher 3.4: ENV III an Bus B (Wire1, zusammen mit dem SCD41), I²C-Scan beider Busse beim Start. 3.3: SCD41-Busfehler behoben (I2C_NUM_1 wird mit der Display-Helligkeit geteilt). 3.2: Betrieb ohne Taste. WLAN (Captive Portal, Zugangsdaten nur im NVS),
// JSON-Schnittstelle (nur lesend), eine Display-Seite mit CO₂-Ampel, automatische Helligkeit nach BH1750,
// WLAN-Rückfall (5 min ohne Verbindung → Portal 10 min → wieder verbinden, im Wechsel).
//
// Sensoren: Bus A = Wire  = Grove-Port (5 V), SDA G2, SCL G1: BH1750 0x23, SGP30 0x58.
//           Bus B = Wire1 = Stiftleiste (3V3), Standard SDA G38 / SCL G39: SHT30 0x44, QMP6988 0x70 (ENV III),
//                   SCD41 0x62. Die vertauschte Belegung wird als zweites probiert; Bus B gilt als gefunden, wenn
//                   0x62 oder 0x44 antwortet, die Belegung gilt dann für den ganzen Bus.
// Beim Start: I²C-Scan beider Busse (seriell und auf der Seite „Netz“), danach alle 30 s Wiederholversuch je Bus.
// WLAN: WiFiManager-Portal „Wetterstation-Setup“ mit zufälligem Passwort (nur auf dem Display), startet wenn
//       kein WLAN gespeichert ist oder die Taste beim Einschalten 5 s gehalten wird. Hostname/mDNS „wetterstation“.
// HTTP (nur lesend): GET /werte (JSON), GET /health. Keine Steuerfunktionen.
// OTA (seit 3.5): ArduinoOTA auf Port 3232, nur wenn beim Bauen WETTER_OTA_PASS gesetzt war (dann nur der MD5-Hash im
//      Binary, siehe ota_build.py). Standardmässig aus; Taste 3 s halten öffnet ein Update-Fenster für 5 min.
//      Neue Firmware gilt erst als gut, wenn sie 60 s läuft und im WLAN ist; sonst Rückfall auf die vorherige.
// Taste (ganzes Display): einfacher Klick blättert Hauptseite → Klima → Luft → Licht → Netz → Hauptseite,
//        nach 30 s ohne Klick zurück zur Hauptseite; Doppelklick dreht das Display um 90° im Uhrzeigersinn
//        (gespeichert); 3 s halten im Betrieb öffnet (bzw. schliesst) das Update-Fenster;
//        5 s halten beim Einschalten löscht das WLAN und öffnet das Portal.
// SGP30-Baseline: nach 12 h Laufzeit und dann stündlich im NVS gespeichert; beim Start geladen, wenn jünger als 7 Tage.

#include <M5Unified.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <time.h>
#include <SHT3X.h>
#include <QMP6988.h>
#include <BH1750.h>
#include <Adafruit_SGP30.h>
#include <SensirionI2cScd4x.h>
#include <SensirionErrors.h>
#include <math.h>
#include <esp_ota_ops.h>
#include <esp_rom_crc.h>
#ifdef WETTER_OTA_HASH                                                // von ota_build.py, nur wenn WETTER_OTA_PASS gesetzt war
#include <ArduinoOTA.h>
static const bool OTA_BUILT = true;
#else
static const bool OTA_BUILT = false;
#endif

// ── Konstanten ──────────────────────────────────────────────────────────────
static const char* FIRMWARE_VERSION = "3.5";
static const char* FIRMWARE_BUILD = __DATE__ " " __TIME__;           // zeigt, ob wirklich der neue Stand geflasht ist
static const char* HOSTNAME = "wetterstation";
static const char* SETUP_SSID = "Wetterstation-Setup";
static const int GROVE_SDA = 2, GROVE_SCL = 1;
static const int BUSB_SDA_DEFAULT = 38, BUSB_SCL_DEFAULT = 39;    // Bus B, bestätigt 2026-10-16
static const uint32_t I2C_FREQ = 100000;
static const uint8_t DISPLAY_ROTATION_DEFAULT = 1;                // Standard seit 3.1: 90° (3.0 hatte 2 = 180°, das war
                                                                  // um 90° zu weit; Doppelklick dreht weiter, im NVS gespeichert)
static const uint32_t READ_INTERVAL_MS = 5000;
static const uint32_t SGP_INTERVAL_MS = 1000;
static const uint32_t SGP_WARMUP_MS = 15000;
static const uint32_t RETRY_INTERVAL_MS = 30000;
static const uint8_t MAX_FAILS = 3;
static const uint8_t ADDR_SHT30 = 0x44, ADDR_QMP = 0x70, ADDR_BH = 0x23, ADDR_SGP = 0x58, ADDR_SCD = 0x62;
static const uint32_t BUTTON_HOLD_MS = 5000;                      // Taste beim Einschalten: WLAN-Reset
static const uint32_t WIFI_RECONNECT_MS = 30000;
static const uint32_t WIFI_FALLBACK_AFTER_MS = 5UL * 60UL * 1000UL;   // 5 min ohne Verbindung → Portal
static const uint32_t WIFI_FALLBACK_PORTAL_MS = 10UL * 60UL * 1000UL; // Portal 10 min offen, dann wieder verbinden
static const uint8_t BRIGHT_MIN = 6, BRIGHT_MAX = 255, BRIGHT_FIXED = 96;  // nie ganz aus; fest, wenn kein BH1750
static const float BRIGHT_LUX_MAX = 400.0f;                           // ab hier volle Helligkeit
static const float BRIGHT_STEP_REL = 0.12f;                           // höchstens 12 % (mind. 2 Stufen) je 5-s-Schritt
static const uint16_t OTA_PORT = 3232;
static const uint32_t OTA_HOLD_MS = 3000;                             // Taste so lange halten → Update-Fenster
static const uint32_t OTA_WINDOW_MS = 5UL * 60UL * 1000UL;            // Fenster 5 min offen
static const uint32_t OTA_VERIFY_MIN_MS = 60000;                      // neue Firmware gilt nach 60 s mit WLAN als gut
static const uint32_t OTA_VERIFY_MAX_MS = 10UL * 60UL * 1000UL;       // sonst nach 10 min zurück zur alten
static const uint32_t NOTICE_MS = 3000;
static const uint32_t BASELINE_FIRST_MS = 12UL * 3600UL * 1000UL; // 12 h
static const uint32_t BASELINE_EVERY_MS = 3600UL * 1000UL;        // danach stündlich
static const time_t BASELINE_MAX_AGE_S = 7 * 24 * 3600;           // 7 Tage
static const time_t TIME_VALID_AFTER = 1700000000;                // Zeit gilt als gesetzt, wenn > 2023-11

// ── Sensorstatus ────────────────────────────────────────────────────────────
struct Sensor {
  const char* name;
  const char* abbr;                                                   // Kurzform für die Statuszeile am Display
  bool present = false;
  uint8_t fails = 0;
  uint32_t lastOkMs = 0;
  Sensor(const char* n, const char* a) : name(n), abbr(a) {}
  bool ok() const { return present && fails < MAX_FAILS; }
  const char* status() const { return !present ? "fehlt" : (fails >= MAX_FAILS ? "fehler" : "ok"); }
  long ageS() const { return lastOkMs ? (long)((millis() - lastOkMs) / 1000) : -1; }
};
static Sensor sSht("SHT30", "SHT"), sQmp("QMP6988", "QMP"), sBh("BH1750", "BH"), sSgp("SGP30", "SGP"), sScd("SCD41", "SCD");

static SHT3X sht;
static QMP6988 qmp;
static BH1750 bh(ADDR_BH);
static Adafruit_SGP30 sgp;
static SensirionI2cScd4x scd;

struct Values {
  float temp = NAN, hum = NAN, press = NAN, lux = NAN;
  uint16_t co2 = 0; float scdTemp = NAN, scdHum = NAN;
  uint16_t tvoc = 0, eco2 = 0;
} v;

static int busBSda = -1, busBScl = -1;                               // gefundene Belegung von Bus B, -1 = noch nicht
static String scanA = "-", scanB = "-";                               // letzter I²C-Scan je Bus, für die Seite „Netz“
static uint32_t sgpStartedAt = 0;
static bool sgpBaselineLoaded = false, sgpBaselineDecided = false;
static uint32_t sgpLastSaveMs = 0;
static uint8_t displayRotation = DISPLAY_ROTATION_DEFAULT;
static float brightness = BRIGHT_FIXED;                               // gleitend
static int page = 0;                                                  // 0 = Hauptseite, 1–4 Detailseiten
static const int PAGES = 5;
static const uint32_t PAGE_TIMEOUT_MS = 30000;                        // zurück zur Hauptseite
static uint32_t lastClickAt = 0;

// ── Display-Puffer ──────────────────────────────────────────────────────────
// Alles wird in einen Offscreen-Puffer (128×128, 16 bit = 32 768 Byte) gezeichnet und in einem Rutsch per pushSprite
// über SPI (SPI3_HOST, G21/G15/G42/G14) übertragen; übertragen wird nur, wenn sich das Bild geändert hat (CRC32).
// Mit dem I²C-Ablauf (Bus B, setBacklight, I2C_NUM_1) hat das nichts zu tun.
static M5Canvas canvas(&M5.Display);
static bool canvasOk = false, canvasPsram = false, forcePush = true;
static uint32_t lastFrameCrc = 0;

// ── OTA ─────────────────────────────────────────────────────────────────────
static bool otaOpen = false, otaPendingVerify = false;
static uint32_t otaOpenedAt = 0;
static int otaProgress = -1;                                          // -1 = keine Übertragung
static String notice;                                                 // kurze Meldung (3 s) als eigener Bildschirm
static uint32_t noticeUntil = 0;

// ── Netz ────────────────────────────────────────────────────────────────────
static WiFiManager wm;
static WebServer server(80);
static Preferences prefs;
static char setupPassword[11] = "";
static bool portalActive = false, servicesStarted = false;
static bool fallbackPortal = false;                                    // Portal wegen Verbindungsverlust (zeitlich begrenzt)
static uint32_t lastReconnectTry = 0, disconnectedSince = 0, portalOpenedAt = 0;

// ── Hilfen ──────────────────────────────────────────────────────────────────
static bool probe(TwoWire& w, uint8_t addr) {
  w.beginTransmission(addr);
  return w.endTransmission() == 0;
}

static void mark(Sensor& s, bool good) {
  if (good) { s.fails = 0; s.lastOkMs = millis(); }
  else if (s.fails < 255) s.fails++;
}

static uint32_t absoluteHumidityMg(float tC, float rh) {
  const float ah = 216.7f * ((rh / 100.0f) * 6.112f * expf((17.62f * tC) / (243.12f + tC)) / (273.15f + tC));
  return (uint32_t)(1000.0f * ah);
}

static bool sgpWarm() { return sSgp.present && millis() - sgpStartedAt >= SGP_WARMUP_MS; }

/** Netzname: zuerst aus der gespeicherten Stationskonfiguration (immer vorhanden, sobald WLAN eingerichtet ist),
 *  sonst aus der Treiber-Info. WiFi.SSID() allein lieferte auf dem Gerät in 3.0 keinen brauchbaren Namen. */
static String wifiName() {
  wifi_config_t conf;
  if (esp_wifi_get_config(WIFI_IF_STA, &conf) == ESP_OK && conf.sta.ssid[0]) {
    char tmp[33];
    memcpy(tmp, conf.sta.ssid, 32);
    tmp[32] = '\0';
    return String(tmp);
  }
  String s = WiFi.SSID();
  return s.length() ? s : String("(unbekannt)");
}

// ── Display-Puffer: Hilfen ──────────────────────────────────────────────────
static lgfx::LovyanGFX& gfx() {
  if (canvasOk) return canvas;
  return M5.Display;                                // Rückfall ohne Puffer (nur wenn kein Speicher frei war)
}

static void initCanvas() {
  canvas.setColorDepth(16);
  if (psramFound()) {                               // im aktuellen Build ist PSRAM nicht aktiviert → internes RAM
    canvas.setPsram(true);
    canvasOk = canvas.createSprite(M5.Display.width(), M5.Display.height()) != nullptr;
    canvasPsram = canvasOk;
  }
  if (!canvasOk) {                                  // M5GFX fällt nicht selbst von PSRAM auf internes RAM zurück
    canvas.setPsram(false);
    canvasOk = canvas.createSprite(M5.Display.width(), M5.Display.height()) != nullptr;
  }
  canvas.setTextWrap(false);
  M5.Display.setTextWrap(false);
  if (canvasOk)
    Serial.printf("Display-Puffer: %dx%d, 16 bit, %lu Byte im %s, freier Heap %lu Byte\n", canvas.width(), canvas.height(),
                  (unsigned long)canvas.bufferLength(), canvasPsram ? "PSRAM" : "internen RAM", (unsigned long)ESP.getFreeHeap());
  else
    Serial.println("Display-Puffer: kein Speicher, zeichne direkt (Flackern möglich)");
}

static void beginFrame() {
  if (canvasOk) { canvas.fillScreen(TFT_BLACK); return; }
  M5.Display.startWrite();
  M5.Display.fillScreen(TFT_BLACK);
}

// Bild nur übertragen, wenn es sich geändert hat (oder nach einer Drehung)
static void endFrame() {
  if (!canvasOk) { M5.Display.endWrite(); return; }
  uint32_t crc = esp_rom_crc32_le(0, (const uint8_t*)canvas.getBuffer(), canvas.bufferLength());
  if (!forcePush && crc == lastFrameCrc) return;
  lastFrameCrc = crc;
  forcePush = false;
  canvas.pushSprite(0, 0);
}

// ── I2C_NUM_1: geteilt zwischen Bus B (Wire1, G38/G39: ENV III, SCD41) und Display-Helligkeit (M5GFX, LP5562 an G45/G0) ──
// Der ESP32-S3 hat nur zwei I²C-Controller: I2C_NUM_0 = Wire (Grove), I2C_NUM_1 = Wire1. M5GFX steuert die
// Hintergrundbeleuchtung des AtomS3R über I2C_NUM_1 auf G45/G0 und schreibt dabei direkt in die Register des
// Controllers und verlegt ihn per GPIO-Matrix auf G45/G0 (lgfx::i2c::beginTransaction → set_pin). Danach sprach
// Wire1 nicht mehr mit dem SCD41 (Fehler ab dem ersten Helligkeitswechsel nach 5 s, Firmware 3.2).
// Lösung: Alle Zugriffe laufen nacheinander in loop(); vor einem Helligkeitswechsel wird Wire1 abgemeldet, danach
// werden die internen Pins freigegeben und Wire1 neu auf G38/G39 gestartet. Helligkeit nur bei Änderung ≥ 2 Stufen.
// Die Sensorobjekte müssen danach nicht neu initialisiert werden: SHT3X/QMP6988 (M5Unit-ENV) und SensirionI2cScd4x
// merken sich nur einen Zeiger auf Wire1 (globales Objekt, bleibt gültig); die Sensoren selbst laufen weiter
// (SCD41 periodische Messung, QMP6988 Normal Mode, SHT30 Einzelmessung je update()).
static void setBacklight(uint8_t value) {
  static int last = -1;
  if (last >= 0 && abs((int)value - last) < 2) return;
  last = value;
  const bool busB = busBSda >= 0;
  if (busB) {
    Wire1.end();
    pinMode(busBSda, INPUT_PULLUP);
    pinMode(busBScl, INPUT_PULLUP);
  }
  M5.Display.setBrightness(value);                 // M5GFX: I2C_NUM_1 auf G45/G0
  if (busB) {
    pinMode(45, INPUT_PULLUP);                     // internen Bus vom Controller lösen (M5GFX verlegt ihn beim
    pinMode(0, INPUT_PULLUP);                      // nächsten Zugriff selbst wieder dorthin)
    Wire1.begin(busBSda, busBScl, I2C_FREQ);
  }
}

static void loadRotation() {
  prefs.begin("anzeige", false);                   // schreibend öffnen: legt den Namensraum an, keine nvs_open-Fehlermeldung
  uint8_t r = prefs.getUChar("rot", DISPLAY_ROTATION_DEFAULT);
  prefs.end();
  displayRotation = r < 4 ? r : DISPLAY_ROTATION_DEFAULT;
}

static void saveRotation() {
  prefs.begin("anzeige", false);
  prefs.putUChar("rot", displayRotation);
  prefs.end();
}

static bool timeValid() { return time(nullptr) > TIME_VALID_AFTER; }

static void makeSetupPassword() {
  static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";   // ohne i, l, o, 0, 1
  for (int i = 0; i < 10; i++) setupPassword[i] = alphabet[esp_random() % (sizeof(alphabet) - 1)];
  setupPassword[10] = '\0';
}

// ── Sensoren: Initialisierung ───────────────────────────────────────────────
// I²C-Scan: alle antwortenden Adressen eines Busses seriell ausgeben; Rückgabe kurz für das Display ("23 58")
static String scanBus(TwoWire& w, const char* name) {
  String found;
  for (uint8_t a = 0x08; a < 0x78; a++) {
    if (!probe(w, a)) continue;
    char b[4];
    snprintf(b, sizeof b, "%02X", a);
    if (found.length()) found += ' ';
    found += b;
  }
  Serial.printf("I2C-Scan %s: %s\n", name, found.length() ? found.c_str() : "nichts gefunden");
  return found.length() ? found : String("nichts");
}

// Bus A (Wire, Grove G2/G1): BH1750, SGP30
static void initBusA() {
  if (!sBh.present && probe(Wire, ADDR_BH)) {
    sBh.present = bh.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, ADDR_BH, &Wire);
    Serial.printf("BH1750 0x%02X: %s\n", ADDR_BH, sBh.present ? "ok" : "begin fehlgeschlagen");
  }
  if (!sSgp.present && probe(Wire, ADDR_SGP)) {
    sSgp.present = sgp.begin(&Wire);
    sgpStartedAt = millis();
    if (sSgp.present)
      Serial.printf("SGP30  0x%02X: ok, Seriennummer %04X%04X%04X, Aufwärmphase %lu s\n", ADDR_SGP,
                    sgp.serialnumber[0], sgp.serialnumber[1], sgp.serialnumber[2], (unsigned long)(SGP_WARMUP_MS / 1000));
    else
      Serial.printf("SGP30  0x%02X: begin fehlgeschlagen\n", ADDR_SGP);
  }
}

static void scdError(const char* what, int16_t err) {
  static uint32_t count = 0;
  count++;
  if (count > 5 && count % 12 != 0) return;        // die ersten 5, danach etwa jede Minute
  char msg[64];
  errorToString(err, msg, sizeof(msg));
  Serial.printf("SCD41 %s: Fehler %d (%s)\n", what, err, msg);
}

static bool startScd(TwoWire& w) {
  scd.begin(w, ADDR_SCD);
  scd.wakeUp();
  scd.stopPeriodicMeasurement();
  delay(500);
  uint64_t serial = 0;
  int16_t err = scd.getSerialNumber(serial);
  if (err) { scdError("getSerialNumber", err); return false; }
  err = scd.startPeriodicMeasurement();
  if (err) { scdError("startPeriodicMeasurement", err); return false; }
  Serial.printf("SCD41  0x%02X: ok, Seriennummer %012llX, periodische Messung (5 s)\n", ADDR_SCD, (unsigned long long)serial);
  return true;
}

// Bus B suchen: Standardbelegung, dann vertauscht. Gefunden, wenn 0x62 (SCD41) oder 0x44 (SHT30) antwortet;
// die Belegung gilt dann für den ganzen Bus und bleibt bis zum Neustart fest.
static bool findBusB() {
  if (busBSda >= 0) return true;
  const int candidates[2][2] = {{BUSB_SDA_DEFAULT, BUSB_SCL_DEFAULT}, {BUSB_SCL_DEFAULT, BUSB_SDA_DEFAULT}};   // {SDA, SCL}
  for (auto& c : candidates) {
    Wire1.end();                                   // begin() allein verlegt einen laufenden Bus nicht (nur Warnung)
    Wire1.begin(c[0], c[1], I2C_FREQ);
    delay(20);
    bool scd = probe(Wire1, ADDR_SCD), sht = probe(Wire1, ADDR_SHT30);
    Serial.printf("Bus B: SDA G%d / SCL G%d -> 0x62 %s, 0x44 %s\n", c[0], c[1], scd ? "ja" : "nein", sht ? "ja" : "nein");
    if (scd || sht) {
      busBSda = c[0]; busBScl = c[1];
      Serial.printf("Bus B: Belegung SDA G%d, SCL G%d\n", busBSda, busBScl);
      return true;
    }
  }
  Wire1.end();                                     // keinen halb belegten Bus stehen lassen
  Serial.println("Bus B: weder 0x62 noch 0x44 auf einer Belegung (VCC 3V3? GND? Kabel?)");
  return false;
}

// Bus B (Wire1, Stiftleiste): ENV III zuerst, dann SCD41. SHT3X::begin/QMP6988::begin (M5Unit-ENV) rufen
// Wire1.end() und Wire1.begin(sda, scl) auf; deshalb immer mit der gefundenen Belegung. Das passiert nur zwischen
// zwei Übertragungen in loop() und ändert am Zustand des SCD41 nichts.
static void initBusB() {
  if (!findBusB()) return;
  if (!sSht.present && probe(Wire1, ADDR_SHT30)) {
    sSht.present = sht.begin(&Wire1, ADDR_SHT30, busBSda, busBScl, I2C_FREQ);
    Serial.printf("SHT30  0x%02X: %s\n", ADDR_SHT30, sSht.present ? "ok" : "begin fehlgeschlagen");
  }
  if (!sQmp.present && probe(Wire1, ADDR_QMP)) {
    sQmp.present = qmp.begin(&Wire1, ADDR_QMP, busBSda, busBScl, I2C_FREQ);
    Serial.printf("QMP6988 0x%02X: %s\n", ADDR_QMP, sQmp.present ? "ok" : "begin fehlgeschlagen");
  }
  if (!sScd.present && probe(Wire1, ADDR_SCD)) sScd.present = startScd(Wire1);
}

// ── SGP30-Baseline im NVS ───────────────────────────────────────────────────
static void sgpLoadBaseline() {
  // Entscheidung einmalig, sobald die Uhrzeit bekannt ist (oder nach 60 s ohne Uhrzeit: nicht laden)
  if (sgpBaselineDecided || !sSgp.present) return;
  if (!timeValid()) {
    if (millis() < 60000) return;
    sgpBaselineDecided = true;
    Serial.println("SGP30: keine Uhrzeit, Alter der gespeicherten Baseline unbekannt -> nicht geladen");
    return;
  }
  sgpBaselineDecided = true;
  prefs.begin("sgp30", false);                     // schreibend öffnen: keine nvs_open-Fehlermeldung, wenn noch leer
  uint16_t eco2 = prefs.getUShort("eco2", 0), tvoc = prefs.getUShort("tvoc", 0);
  time_t ts = (time_t)prefs.getLong64("ts", 0);
  prefs.end();
  if (!eco2 && !tvoc) { Serial.println("SGP30: keine gespeicherte Baseline"); return; }
  time_t age = time(nullptr) - ts;
  if (ts == 0 || age < 0 || age > BASELINE_MAX_AGE_S) {
    Serial.printf("SGP30: gespeicherte Baseline zu alt (%ld s) -> nicht geladen\n", (long)age);
    return;
  }
  if (sgp.setIAQBaseline(eco2, tvoc)) {
    sgpBaselineLoaded = true;
    Serial.printf("SGP30: Baseline geladen (eCO2 0x%04X, TVOC 0x%04X, %ld h alt)\n", eco2, tvoc, (long)(age / 3600));
  }
}

static void sgpSaveBaselineIfDue() {
  if (!sSgp.ok() || millis() < BASELINE_FIRST_MS) return;
  if (sgpLastSaveMs && millis() - sgpLastSaveMs < BASELINE_EVERY_MS) return;
  uint16_t eco2, tvoc;
  if (!sgp.getIAQBaseline(&eco2, &tvoc)) return;
  prefs.begin("sgp30", false);
  prefs.putUShort("eco2", eco2);
  prefs.putUShort("tvoc", tvoc);
  prefs.putLong64("ts", (int64_t)(timeValid() ? time(nullptr) : 0));
  prefs.end();
  sgpLastSaveMs = millis();
  Serial.printf("SGP30: Baseline gespeichert (eCO2 0x%04X, TVOC 0x%04X%s)\n", eco2, tvoc, timeValid() ? "" : ", ohne Zeitstempel");
}

// ── Sensoren: Messen ────────────────────────────────────────────────────────
static void readSlowSensors() {
  if (sSht.present) {
    bool good = sht.update();
    mark(sSht, good);
    if (good) { v.temp = sht.cTemp; v.hum = sht.humidity; }
  }
  if (sQmp.present) {
    bool good = qmp.update();
    mark(sQmp, good);
    if (good) v.press = qmp.pressure / 100.0f;
  }
  if (sBh.present) {
    float lux = bh.readLightLevel();
    bool good = lux >= 0;
    mark(sBh, good);
    if (good) v.lux = lux;
  }
  if (sScd.present) {
    bool ready = false;
    int16_t err = scd.getDataReadyStatus(ready);
    if (err == 0) {
      if (ready) {
        uint16_t co2; float t, h;
        err = scd.readMeasurement(co2, t, h);
        bool good = err == 0 && co2 != 0;
        if (err) scdError("readMeasurement", err);
        else if (co2 == 0) Serial.println("SCD41 readMeasurement: CO2 = 0 (ungültig)");
        mark(sScd, good);
        if (good) { v.co2 = co2; v.scdTemp = t; v.scdHum = h; }
      }
    } else {
      scdError("getDataReadyStatus", err);
      mark(sScd, false);
    }
  }
}

static void readSgp() {
  if (!sSgp.present) return;
  if (sSht.ok() && !isnan(v.temp) && !isnan(v.hum)) sgp.setHumidity(absoluteHumidityMg(v.temp, v.hum));
  bool good = sgp.IAQmeasure();
  mark(sSgp, good);
  if (good) { v.tvoc = sgp.TVOC; v.eco2 = sgp.eCO2; }
}

// ── HTTP ────────────────────────────────────────────────────────────────────
static void jsonNumber(String& out, const char* key, float val, int decimals, bool valid, bool comma = true) {
  out += '"'; out += key; out += "\":";
  out += valid ? String(val, decimals) : String("null");
  if (comma) out += ',';
}

static void jsonSensor(String& out, const char* key, const Sensor& s, const char* extra = nullptr, bool comma = true) {
  out += '"'; out += key; out += "\":{\"status\":\"";
  out += s.status();
  out += "\",\"alter_s\":"; out += (s.ageS() >= 0 && s.present) ? String(s.ageS()) : String("null");
  if (extra) { out += ','; out += extra; }
  out += '}';
  if (comma) out += ',';
}

static String buildJson() {
  String out;
  out.reserve(900);
  out += '{';
  out += "\"firmware_version\":\""; out += FIRMWARE_VERSION; out += "\",";
  out += "\"uptime_s\":"; out += String(millis() / 1000); out += ',';
  out += "\"wlan_rssi\":"; out += WiFi.isConnected() ? String(WiFi.RSSI()) : String("null"); out += ',';
  bool sg = sSgp.ok() && sgpWarm();
  jsonNumber(out, "sht30_temp_c", v.temp, 1, sSht.ok());
  jsonNumber(out, "sht30_rf_pct", v.hum, 1, sSht.ok());
  jsonNumber(out, "druck_hpa", v.press, 1, sQmp.ok());
  jsonNumber(out, "licht_lx", v.lux, 0, sBh.ok());
  jsonNumber(out, "co2_ppm", v.co2, 0, sScd.ok());
  jsonNumber(out, "scd41_temp_c", v.scdTemp, 1, sScd.ok());
  jsonNumber(out, "scd41_rf_pct", v.scdHum, 1, sScd.ok());
  jsonNumber(out, "tvoc_ppb", v.tvoc, 0, sg);
  jsonNumber(out, "eco2_ppm", v.eco2, 0, sg);
  out += "\"sensoren\":{";
  jsonSensor(out, "sht30", sSht);
  jsonSensor(out, "qmp6988", sQmp);
  jsonSensor(out, "bh1750", sBh);
  jsonSensor(out, "scd41", sScd);
  String sgpExtra = String("\"warmlauf\":") + ((sSgp.present && !sgpWarm()) ? "true" : "false")
                  + ",\"baseline_geladen\":" + (sgpBaselineLoaded ? "true" : "false");
  jsonSensor(out, "sgp30", sSgp, sgpExtra.c_str(), false);
  out += "}}";
  return out;
}

static void startServices() {
  if (servicesStarted) return;
  server.on("/werte", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", buildJson());
  });
  server.on("/health", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.onNotFound([]() { server.send(404, "application/json", "{\"detail\":\"nur GET /werte und GET /health\"}"); });
  server.begin();
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.cloudflare.com");
  servicesStarted = true;
  Serial.printf("WLAN verbunden mit Netz \"%s\"  IP %s  MAC %s  RSSI %d dBm  http://%s.local/werte\n",
                wifiName().c_str(), WiFi.localIP().toString().c_str(), WiFi.macAddress().c_str(), WiFi.RSSI(), HOSTNAME);
}

static void stopServices() {
  if (!servicesStarted) return;
  server.stop();
  MDNS.end();
  servicesStarted = false;
}

// ── WLAN ────────────────────────────────────────────────────────────────────
static void startPortal() {
  makeSetupPassword();
  stopServices();
  portalActive = true;
  wm.startConfigPortal(SETUP_SSID, setupPassword);
  Serial.printf("Einrichtungs-WLAN „%s“ aktiv (Passwort nur auf dem Display), Portal unter http://192.168.4.1/\n", SETUP_SSID);
}

static void setupWifi(bool forceReset) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);
  wm.setDebugOutput(false);
  wm.setHostname(HOSTNAME);
  wm.setConfigPortalBlocking(false);
  wm.setConnectTimeout(20);
  wm.setConfigPortalTimeout(0);                 // Portal bleibt offen, bis eingerichtet
  wm.setShowInfoUpdate(false);                  // keine OTA-/Update-Seite im Portal
  wm.setEnableConfigPortal(false);              // autoConnect öffnet das Portal nicht selbst; Rückfall regelt loopWifi()
  wm.setShowInfoErase(false);
  wm.setTitle("Wetterstation");
  std::vector<const char*> menu = {"wifi", "info", "exit"};
  wm.setMenu(menu);
  wm.setSaveConfigCallback([]() { portalActive = false; fallbackPortal = false; Serial.println("WLAN gespeichert"); });
  Serial.printf("MAC %s\n", WiFi.macAddress().c_str());

  if (forceReset) {
    wm.resetSettings();
    Serial.println("WLAN-Zugangsdaten gelöscht (Taste beim Einschalten gehalten)");
  }
  if (forceReset || !wm.getWiFiIsSaved()) {
    startPortal();
    return;
  }
  // Nicht blockierend: verbindet im Hintergrund. Klappt es nicht, übernimmt loopWifi() (Neuversuche, nach 5 min Portal)
  makeSetupPassword();
  if (wm.autoConnect(SETUP_SSID, setupPassword)) {
    startServices();
  } else {
    Serial.println("WLAN: noch keine Verbindung, weitere Versuche laufen");
    disconnectedSince = millis();
  }
}

static void loopWifi() {
  const uint32_t now = millis();
  if (portalActive || wm.getConfigPortalActive()) {
    if (wm.process()) {                         // true = Portal fertig und verbunden
      portalActive = false; fallbackPortal = false;
      wm.stopConfigPortal();
    } else if (!wm.getConfigPortalActive()) {
      portalActive = false;
    }
    // Rückfall-Portal nach 10 min wieder schliessen und normal verbinden (im Wechsel)
    if (fallbackPortal && wm.getConfigPortalActive() && now - portalOpenedAt >= WIFI_FALLBACK_PORTAL_MS) {
      Serial.println("WLAN: Einrichtungs-WLAN nach 10 min geschlossen, verbinde wieder mit gespeichertem Netz");
      wm.stopConfigPortal();
      portalActive = false; fallbackPortal = false;
      WiFi.mode(WIFI_STA);
      WiFi.begin();
      disconnectedSince = now; lastReconnectTry = now;
    }
  }
  if (WiFi.isConnected()) {
    if (!servicesStarted && !wm.getConfigPortalActive()) startServices();
    lastReconnectTry = now; disconnectedSince = 0;
  } else if (!wm.getConfigPortalActive()) {
    if (servicesStarted) { stopServices(); Serial.println("WLAN getrennt"); }
    if (wm.getWiFiIsSaved()) {
      if (!disconnectedSince) disconnectedSince = now;
      if (now - disconnectedSince >= WIFI_FALLBACK_AFTER_MS) {
        Serial.println("WLAN: 5 min ohne Verbindung, Einrichtungs-WLAN für 10 min geöffnet");
        fallbackPortal = true; portalOpenedAt = now;
        startPortal();
      } else if (now - lastReconnectTry >= WIFI_RECONNECT_MS) {
        lastReconnectTry = now;
        Serial.println("WLAN: neuer Verbindungsversuch");
        WiFi.reconnect();
      }
    }
  }
  if (servicesStarted) server.handleClient();
}

// ── Ausgabe ─────────────────────────────────────────────────────────────────
// Statuszeile: lang (seriell) mit vollen Namen; kurz (Display, max. 21 Zeichen) mit Kurznamen,
// sonst nur die Anzahl („2 Sensoren fehlen“)
static String statusLine(bool kurz = false) {
  String s;
  int missing = 0, failed = 0;
  for (Sensor* p : {&sSht, &sQmp, &sBh, &sSgp, &sScd}) {
    const char* what = !p->present ? "fehlt" : (!p->ok() ? "Fehler" : nullptr);
    if (!what) continue;
    if (!p->present) missing++; else failed++;
    if (s.length()) s += kurz ? ", " : " ";
    s += kurz ? p->abbr : p->name; s += ' '; s += what;
  }
  if (!kurz || s.length() <= 21) return s;
  if (!failed) return String(missing) + " Sensoren fehlen";
  if (!missing) return String(failed) + " Sensoren Fehler";
  return String(missing) + " fehlen, " + String(failed) + " Fehler";
}

static void printSerial() {
  Serial.printf("[%lu s] ", millis() / 1000);
  if (sSht.ok()) Serial.printf("T %.1f C  rF %.0f %%  ", v.temp, v.hum); else Serial.print("SHT30 -  ");
  if (sQmp.ok()) Serial.printf("p %.1f hPa  ", v.press); else Serial.print("QMP -  ");
  if (sBh.ok()) Serial.printf("Licht %.0f lx  ", v.lux); else Serial.print("BH1750 -  ");
  if (sScd.ok()) Serial.printf("CO2 %u ppm (SCD T %.1f C rF %.0f %%)  ", v.co2, v.scdTemp, v.scdHum); else Serial.print("SCD41 -  ");
  if (sSgp.ok()) Serial.printf("TVOC %u ppb  eCO2 %u ppm%s  ", v.tvoc, v.eco2, sgpWarm() ? "" : " (Aufwaermphase)"); else Serial.print("SGP30 -  ");
  if (WiFi.isConnected()) Serial.printf("WLAN %d dBm %s", WiFi.RSSI(), WiFi.localIP().toString().c_str());
  else Serial.print(portalActive || wm.getConfigPortalActive() ? "WLAN: Einrichtung" : "WLAN: getrennt");
  Serial.println();
  String st = statusLine();
  if (st.length()) Serial.println("  Status: " + st);
}

static void updateBrightness() {
  // Gleitende Anpassung an die Helligkeit des BH1750 (logarithmisch); nachts stark gedimmt, nie ganz aus.
  float target = BRIGHT_FIXED;
  if (sBh.ok() && !isnan(v.lux)) {
    float f = log10f(1.0f + max(0.0f, v.lux)) / log10f(1.0f + BRIGHT_LUX_MAX);
    target = BRIGHT_MIN + (BRIGHT_MAX - BRIGHT_MIN) * min(1.0f, max(0.0f, f));
  }
  // Alle 5 s ein Viertel des Wegs, aber höchstens 12 % (mind. 2 Stufen) – bis 3.4 sprang sie z. B. beim Einschalten
  // des Raumlichts von 6 auf 68 in einem Schritt, das war als Zucken sichtbar
  float step = 0.25f * (target - brightness);
  float maxStep = max(2.0f, brightness * BRIGHT_STEP_REL);
  brightness += min(maxStep, max(-maxStep, step));
  setBacklight((uint8_t)lroundf(brightness));
}

static void drawWifiSymbol(int cx, int cy) {
  // Drei Bögen; Farbe nach Zustand: verbunden grün, Einrichtung orange, getrennt grau mit Strich
  auto& d = gfx();
  bool setup = portalActive || wm.getConfigPortalActive();
  bool on = WiFi.isConnected();
  uint16_t c = setup ? TFT_ORANGE : (on ? TFT_GREENYELLOW : TFT_DARKGREY);
  d.fillCircle(cx, cy, 2, c);
  for (int r = 5; r <= 13; r += 4) d.drawArc(cx, cy, r, r - 1, 225, 315, c);
  if (!on && !setup) d.drawLine(cx - 9, cy + 3, cx + 9, cy - 11, TFT_RED);
}

static String fmt(float val, int decimals, bool valid) { return valid ? String(val, decimals) : String("--"); }

// ── Detailseiten (einfacher Klick) ──────────────────────────────────────────
static void row(int y, const char* label, const String& value, const char* unit, uint16_t color = TFT_WHITE) {
  auto& d = gfx();
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, y);
  d.print(label);
  d.setFont(&fonts::Font4);
  d.setTextColor(color, TFT_BLACK);
  d.setCursor(0, y + 14);
  d.print(value);
  d.setFont(&fonts::Font2);
  d.setCursor(d.getCursorX() + 3, y + 22);
  d.print(unit);
}

static void line(int y, const char* label, const String& value, uint16_t color = TFT_WHITE) {
  auto& d = gfx();
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, y);
  d.print(label);
  d.setTextColor(color, TFT_BLACK);
  d.setCursor(0, y + 13);
  d.print(value);
}

static void drawDetailPage() {
  auto& d = gfx();
  static const char* titles[PAGES] = {"", "Klima", "Luft", "Licht", "Netz"};
  d.setFont(&fonts::Font2);
  d.setCursor(0, 0);
  String st = statusLine(true);
  if (st.length() && page != 4) { d.setTextColor(TFT_ORANGE, TFT_BLACK); d.print(st); }
  else {
    d.setTextColor(TFT_CYAN, TFT_BLACK);
    d.printf("%s  %d/%d", titles[page], page, PAGES - 1);
    if (page == 4) { d.setTextColor(TFT_DARKGREY, TFT_BLACK); d.printf("  OTA %s", OTA_BUILT ? "ja" : "nein"); }
  }
  const int y0 = 20, step = 36;
  switch (page) {
    case 1:
      row(y0, "Temperatur SHT30", fmt(v.temp, 1, sSht.ok()), "C");
      row(y0 + step, "Feuchte SHT30", fmt(v.hum, 0, sSht.ok()), "%");
      row(y0 + 2 * step, "Luftdruck", fmt(v.press, 0, sQmp.ok()), "hPa");
      break;
    case 2: {
      uint16_t c = TFT_WHITE;
      if (sScd.ok()) c = v.co2 < 1000 ? TFT_GREENYELLOW : (v.co2 <= 1400 ? TFT_YELLOW : TFT_RED);
      row(y0, "CO2", sScd.ok() ? String(v.co2) : String("--"), "ppm", c);
      bool sg = sSgp.ok() && sgpWarm();
      row(y0 + step, sSgp.ok() && !sgpWarm() ? "TVOC (warmlauf)" : "TVOC", sg ? String(v.tvoc) : String("--"), "ppb");
      row(y0 + 2 * step, "eCO2 (SGP30)", sg ? String(v.eco2) : String("--"), "ppm");
      break;
    }
    case 3:
      row(y0, "Helligkeit", fmt(v.lux, 0, sBh.ok()), "lx");
      row(y0 + step, "Display", String((int)lroundf(brightness)), "/255");
      row(y0 + 2 * step, "SCD41 Temp.", fmt(v.scdTemp, 1, sScd.ok()), "C");
      break;
    case 4: {
      bool on = WiFi.isConnected();
      // Hostname (wetterstation.local) steht im README; der Platz gehört seit 3.4 dem I²C-Scan
      line(20, on ? ("WLAN  " + String(WiFi.RSSI()) + " dBm").c_str() : "WLAN", on ? wifiName() : String("getrennt"),
           on ? TFT_WHITE : TFT_ORANGE);
      line(48, "IP", on ? WiFi.localIP().toString() : String("--"));
      line(76, "MAC", WiFi.macAddress());
      line(104, ("I2C A: " + scanA).c_str(), "I2C B: " + scanB, TFT_DARKGREY);
      break;
    }
  }
}

static void drawSetupScreen() {
  auto& d = gfx();
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_ORANGE, TFT_BLACK);
  d.setCursor(0, 0);  d.print("WLAN einrichten");
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, 24); d.print("Netz");
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  d.setCursor(0, 38); d.print(SETUP_SSID);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, 60); d.print("Passwort");
  d.setFont(&fonts::Font4);
  d.setTextColor(TFT_GREENYELLOW, TFT_BLACK);
  d.setCursor(0, 74); d.print(setupPassword);
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, 104); d.print("dann 192.168.4.1");
  if (fallbackPortal) { d.setCursor(0, 116); d.print("(10 min, dann erneut WLAN)"); }
}

// Update-Fenster: deutlich als eigener Bildschirm, mit Restzeit bzw. Fortschritt
static void drawOtaScreen() {
  auto& d = gfx();
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_BLACK, TFT_ORANGE);
  d.fillRect(0, 0, d.width(), 18, TFT_ORANGE);
  d.setCursor(4, 1);
  d.print(otaProgress >= 0 ? "Update aktiv" : "Update bereit");
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, 24);
  d.print(otaProgress >= 0 ? "Uebertragung" : "noch");
  d.setFont(&fonts::Font4);
  d.setTextSize(2);
  d.setTextColor(TFT_ORANGE, TFT_BLACK);
  d.setCursor(0, 40);
  if (otaProgress >= 0) d.printf("%d%%", otaProgress);
  else {
    uint32_t elapsed = millis() - otaOpenedAt;
    uint32_t left = (OTA_WINDOW_MS - min(OTA_WINDOW_MS, elapsed) + 999) / 1000;
    d.printf("%lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60));
  }
  d.setTextSize(1);
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  if (otaProgress >= 0) {
    d.drawRect(0, 92, d.width(), 10, TFT_DARKGREY);
    d.fillRect(1, 93, (d.width() - 2) * otaProgress / 100, 8, TFT_ORANGE);
    d.setCursor(0, 110); d.print("nicht ausschalten");
  } else {
    d.setCursor(0, 94);  d.printf("%s:%u", WiFi.localIP().toString().c_str(), OTA_PORT);
    d.setCursor(0, 110); d.print("3 s halten: beenden");
  }
}

static void drawNotice() {
  auto& d = gfx();
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_ORANGE, TFT_BLACK);
  int y = 40, from = 0;
  while (from <= (int)notice.length()) {                // Zeilen durch '\n' getrennt
    int nl = notice.indexOf('\n', from);
    if (nl < 0) nl = notice.length();
    d.setCursor(0, y); d.print(notice.substring(from, nl));
    y += 18; from = nl + 1;
  }
}

static void showNotice(const String& text) {
  notice = text;
  noticeUntil = millis() + NOTICE_MS;
}

static void drawMainPage();

static void draw() {
  beginFrame();
  if (otaProgress >= 0) drawOtaScreen();                                  // Übertragung läuft
  else if ((int32_t)(noticeUntil - millis()) > 0) drawNotice();           // Meldung (z. B. falsches Passwort) 3 s
  else if (otaOpen) drawOtaScreen();                                      // Fenster offen: Restzeit
  else if (portalActive || wm.getConfigPortalActive()) drawSetupScreen();
  else if (page != 0) drawDetailPage();
  else drawMainPage();
  endFrame();
}

static void drawMainPage() {
  auto& d = gfx();
  // Hauptseite. Kopf: Beschriftung links, WLAN-Symbol rechts
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(0, 0);
  d.print("CO2");
  drawWifiSymbol(d.width() - 12, 13);

  // CO₂ gross mit Ampelfarbe
  uint16_t c = TFT_WHITE;
  if (sScd.ok()) c = v.co2 < 1000 ? TFT_GREENYELLOW : (v.co2 <= 1400 ? TFT_YELLOW : TFT_RED);
  d.setFont(&fonts::Font4);
  d.setTextSize(2);
  d.setTextColor(c, TFT_BLACK);
  d.setCursor(0, 16);
  d.print(sScd.ok() ? String(v.co2) : String("--"));
  d.setTextSize(1);
  d.setFont(&fonts::Font2);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.setCursor(d.getCursorX() + 4, 50);
  d.print("ppm");

  // Raumtemperatur und Feuchte vom SCD41
  d.setFont(&fonts::Font4);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  d.setCursor(0, 76);
  d.print(fmt(v.scdTemp, 1, sScd.ok()));
  d.setFont(&fonts::Font2);
  d.setCursor(d.getCursorX() + 1, 80); d.print("C");
  d.setFont(&fonts::Font4);
  d.setCursor(d.width() - 52, 76);
  d.print(fmt(v.scdHum, 0, sScd.ok()));
  d.setFont(&fonts::Font2);
  d.setCursor(d.getCursorX() + 1, 80); d.print("%");

  // Unten klein: Luftdruck, oder Status, wenn ein Sensor fehlt
  d.setFont(&fonts::Font2);
  String st = statusLine(true);
  d.setCursor(0, 110);
  if (st.length()) {
    d.setTextColor(TFT_ORANGE, TFT_BLACK);
    d.print(st);
  } else {
    d.setTextColor(TFT_DARKGREY, TFT_BLACK);
    d.print(fmt(v.press, 0, sQmp.ok()) + " hPa");
    if (sSht.ok()) { d.setCursor(d.width() - 56, 110); d.printf("%.1fC SHT", v.temp); }
  }
}

// ── OTA: Fenster, Übertragung, Prüfung der neuen Firmware ───────────────────
static void otaCloseWindow(const char* why) {
  if (!otaOpen) return;
#ifdef WETTER_OTA_HASH
  ArduinoOTA.end();                                 // UDP 3232 zu; mDNS ist für OTA abgeschaltet, /werte bleibt erreichbar
#endif
  otaOpen = false;
  Serial.printf("OTA: Update-Fenster geschlossen (%s)\n", why);
  showNotice(String("Update-Fenster zu\n") + why);
}

static void otaOpenWindow() {
  if (!OTA_BUILT) {
    Serial.println("OTA: nicht einkompiliert (Build ohne WETTER_OTA_PASS), Fenster bleibt zu");
    showNotice("OTA nicht\neinkompiliert");
    return;
  }
  if (!WiFi.isConnected() || portalActive || wm.getConfigPortalActive()) {
    Serial.println("OTA: kein WLAN, Fenster bleibt zu");
    showNotice("Update nicht\nmoeglich:\nkein WLAN");
    return;
  }
#ifdef WETTER_OTA_HASH
  static bool configured = false;
  if (!configured) {                                // Setter wirken nur einmal und nur vor begin()
    configured = true;
    ArduinoOTA.setPort(OTA_PORT);
    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.setPasswordHash(WETTER_OTA_HASH);    // nur der MD5-Hash steht im Binary
    ArduinoOTA.setMdnsEnabled(false);               // sonst beendet ArduinoOTA.end() auch unser mDNS (wetterstation.local)
    ArduinoOTA.setRebootOnSuccess(true);            // nach dem Neustart ist das Fenster wieder zu
    ArduinoOTA.onStart([]() { otaProgress = 0; Serial.println("OTA: Übertragung beginnt"); draw(); });
    ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
      int pct = total ? (int)(100ULL * done / total) : 0;
      if (pct / 5 != otaProgress / 5) { otaProgress = pct; draw(); }
    });
    ArduinoOTA.onEnd([]() { otaProgress = 100; draw(); Serial.println("OTA: fertig, Neustart"); });
    ArduinoOTA.onError([](ota_error_t e) {
      const char* what = e == OTA_AUTH_ERROR ? "falsches Passwort" : e == OTA_BEGIN_ERROR ? "Start fehlgeschlagen"
                       : e == OTA_CONNECT_ERROR ? "Verbindung" : e == OTA_RECEIVE_ERROR ? "Empfang abgebrochen"
                       : e == OTA_END_ERROR ? "Abschluss/Pruefung" : "unbekannt";
      Serial.printf("OTA: Fehler %d (%s), alte Firmware bleibt aktiv\n", (int)e, what);
      otaProgress = -1;
      showNotice(String("Update-Fehler:\n") + what);
    });
  }
  ArduinoOTA.begin();
#endif
  otaOpen = true;
  otaOpenedAt = millis();
  Serial.printf("OTA: Update-Fenster offen für 5 min, %s:%u\n", WiFi.localIP().toString().c_str(), OTA_PORT);
}

static void otaLoop() {
  if (!otaOpen) return;
  if (millis() - otaOpenedAt >= OTA_WINDOW_MS) { otaCloseWindow("Zeit abgelaufen"); return; }
  if (!WiFi.isConnected() || portalActive || wm.getConfigPortalActive()) { otaCloseWindow("WLAN weg"); return; }
#ifdef WETTER_OTA_HASH
  ArduinoOTA.handle();                              // blockiert während einer Übertragung bis zum Ende
#endif
}

// Rückfallschutz: Der Bootloader (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y im arduino-esp32-SDK) startet eine per OTA
// geschriebene Firmware im Zustand PENDING_VERIFY. Der Core würde sie sofort in initArduino() als gut markieren; das
// verhindert dieser Hook. Gut ist sie erst nach 60 s Laufzeit mit WLAN (und OTA einkompiliert, damit das nächste Update
// wieder per WLAN geht). Startet sie vorher neu (Absturz, Watchdog, Stromausfall), oder kommt in 10 min kein WLAN,
// geht es zurück auf die vorherige Firmware.
extern "C" bool verifyRollbackLater() { return true; }

static void otaCheckPendingAtBoot() {
  esp_ota_img_states_t st;
  const esp_partition_t* running = esp_ota_get_running_partition();
  if (running && esp_ota_get_state_partition(running, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    otaPendingVerify = true;
    Serial.printf("OTA: neue Firmware in %s wird geprüft (gut nach 60 s mit WLAN, sonst Rückfall nach 10 min)\n", running->label);
  } else {
    Serial.printf("OTA: laufende Partition %s\n", running ? running->label : "?");
  }
}

static void otaVerifyLoop() {
  if (!otaPendingVerify) return;
  if (OTA_BUILT && servicesStarted && WiFi.isConnected() && millis() >= OTA_VERIFY_MIN_MS) {
    esp_ota_mark_app_valid_cancel_rollback();
    otaPendingVerify = false;
    Serial.println("OTA: neue Firmware als gut markiert, kein Rückfall mehr");
  } else if (millis() >= OTA_VERIFY_MAX_MS) {
    Serial.println("OTA: neue Firmware nicht bestätigt (kein WLAN oder OTA fehlt), Rückfall auf die vorherige");
    delay(100);
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}

// ── Arduino ─────────────────────────────────────────────────────────────────
static bool buttonHeldAtBoot() {
  // Taste 5 s halten → WLAN-Zugangsdaten löschen und Portal starten; Fortschritt auf dem Display
  auto& d = gfx();
  M5.update();
  if (!M5.BtnA.isPressed()) return false;
  uint32_t start = millis();
  while (M5.BtnA.isPressed()) {
    M5.update();
    uint32_t held = millis() - start;
    beginFrame();
    d.setFont(&fonts::Font2);
    d.setCursor(0, 60);
    d.setTextColor(TFT_ORANGE, TFT_BLACK);
    d.printf("WLAN-Reset in %lu s", (unsigned long)((BUTTON_HOLD_MS - min(held, BUTTON_HOLD_MS)) / 1000 + (held >= BUTTON_HOLD_MS ? 0 : 1)));
    endFrame();
    if (held >= BUTTON_HOLD_MS) return true;
    delay(50);
  }
  return false;
}

void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);
  loadRotation();
  M5.Display.setRotation(displayRotation);
  setBacklight(96);

  Serial.println();
  Serial.printf("Wetterstation - Firmware %s, Build %s (Display-Drehung %d)\n", FIRMWARE_VERSION, FIRMWARE_BUILD, displayRotation);
  Serial.printf("OTA: %s\n", OTA_BUILT ? "verfügbar ja (Port 3232, Freigabe: Taste 3 s halten)"
                                       : "verfügbar nein (Build ohne WETTER_OTA_PASS)");
  otaCheckPendingAtBoot();
  initCanvas();
  {
    auto& d = gfx();
    beginFrame();
    d.setFont(&fonts::Font2);
    d.setTextColor(TFT_WHITE, TFT_BLACK);
    d.setCursor(0, 0);
    d.println("Wetterstation");
    d.printf("Firmware %s\n", FIRMWARE_VERSION);
    d.printf("OTA %s\n", OTA_BUILT ? "ja" : "nein");
    d.println("Taste halten: WLAN-Reset");
    endFrame();
  }
  bool reset = buttonHeldAtBoot();

  Wire.begin(GROVE_SDA, GROVE_SCL, I2C_FREQ);
  Serial.printf("Bus A (Grove): SDA G%d, SCL G%d\n", GROVE_SDA, GROVE_SCL);
  scanA = scanBus(Wire, "Bus A");
  if (findBusB()) scanB = scanBus(Wire1, "Bus B");
  else scanB = "nichts";
  initBusA();
  initBusB();
  for (Sensor* p : {&sSht, &sQmp, &sBh, &sSgp, &sScd})
    if (!p->present) Serial.printf("%s: nicht gefunden\n", p->name);

  setupWifi(reset);

  readSlowSensors();
  readSgp();
  draw();
}

void loop() {
  M5.update();
  static uint32_t lastSlow = millis(), lastSgp = millis(), lastRetry = millis();
  static bool wasPortal = portalActive;
  const uint32_t now = millis();

  loopWifi();
  otaLoop();
  otaVerifyLoop();
  if (wasPortal != (portalActive || wm.getConfigPortalActive())) { wasPortal = !wasPortal; draw(); }

  // Taste 3 s halten: Update-Fenster auf bzw. zu. Gehaltene Taste zählt bei M5Unified nie als Klick
  // (_press = 2 → beim Loslassen kein state_clicked), einfacher Klick und Doppelklick bleiben also unverändert.
  static bool holdLatched = M5.BtnA.isPressed();    // Taste vom WLAN-Reset beim Start noch gedrückt → ignorieren
  if (M5.BtnA.pressedFor(OTA_HOLD_MS)) {
    if (!holdLatched) {
      holdLatched = true;
      if (otaOpen) otaCloseWindow("Taste"); else otaOpenWindow();
      draw();
    }
  } else if (!M5.BtnA.isPressed()) holdLatched = false;

  // Einfacher Klick blättert Hauptseite → Klima → Luft → Licht → Netz; nach 30 s ohne Klick zurück zur Hauptseite.
  // Doppelklick dreht das Display um 90° im Uhrzeigersinn.
  if (M5.BtnA.wasSingleClicked()) { page = (page + 1) % PAGES; lastClickAt = now; draw(); }
  if (page != 0 && now - lastClickAt >= PAGE_TIMEOUT_MS) { page = 0; draw(); }
  if (M5.BtnA.wasDoubleClicked()) {
    displayRotation = (displayRotation + 1) % 4;
    saveRotation();
    M5.Display.setRotation(displayRotation);
    forcePush = true;                               // Puffer unverändert, das Panel aber neu ausgerichtet
    Serial.printf("Display-Drehung: %d (gespeichert)\n", displayRotation);
    draw();
  }

  if (now - lastSgp >= SGP_INTERVAL_MS) { lastSgp = now; readSgp(); sgpLoadBaseline(); sgpSaveBaselineIfDue(); }

  // Jede Sekunde neu zeichnen (Restzeit im Update-Fenster, Ende einer Meldung, WLAN-Symbol); übertragen wird nur,
  // wenn sich das Bild geändert hat
  static uint32_t lastDraw = millis();
  if (now - lastDraw >= 1000) { lastDraw = now; draw(); }

  if (now - lastSlow >= READ_INTERVAL_MS) {
    lastSlow = now;
    readSlowSensors();
    updateBrightness();
    printSerial();
    draw();
  }

  if (now - lastRetry >= RETRY_INTERVAL_MS) {
    lastRetry = now;
    // Wiederholversuch je Bus; dabei den Scan für die Seite „Netz“ auffrischen
    if (!(sBh.present && sSgp.present)) { scanA = scanBus(Wire, "Bus A"); initBusA(); }
    if (!(sSht.present && sQmp.present && sScd.present)) {
      initBusB();
      scanB = busBSda >= 0 ? scanBus(Wire1, "Bus B") : String("nichts");
    }
    if (sScd.present && !sScd.ok()) {                // im Fehlerzustand: Bus neu starten, Messung neu anstossen
      Serial.println("SCD41: Fehlerzustand, starte Bus und Messung neu");
      Wire1.end();
      Wire1.begin(busBSda, busBScl, I2C_FREQ);
      delay(20);
      if (startScd(Wire1)) sScd.fails = 0;
    }
  }
  delay(5);
}
