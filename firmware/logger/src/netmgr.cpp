#include "netmgr.h"
#include "config.h"
#include "version.h"
#include "features.h"
#include "board.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <esp_sntp.h>
#include <sys/time.h>

static DNSServer dns;
static bool apMode = false, mdnsUp = false, ntpSynced = false;
static char apName[33], hostName[33];
static char timeSrc[10] = "";
static uint32_t lastTry = 0, staSince = 0, lostSince = 0, lastScan = 0;
static int curNet = -1;
static uint32_t apTempUntil = 0;   // AP acceso dal tasto BOOT: si spegne da solo se nessuno e' collegato            // 0 = rete principale, 1.. = reti aggiuntive
static bool scanning = false;

static void onSync(struct timeval*) { ntpSynced = true; strcpy(timeSrc, "ntp"); }

bool netConnected() { return WiFi.status() == WL_CONNECTED; }
bool netIsAP() { return apMode; }
String netIp() { return netConnected() ? WiFi.localIP().toString() : (apMode ? WiFi.softAPIP().toString() : String("")); }
const char* netSsid() { return curNet > 0 ? cfg.wnet[curNet - 1].ssid : cfg.ssid; }
const char* netApName() { return apName; }
const char* netHostname() { return hostName; }
int netRssi() { return netConnected() ? WiFi.RSSI() : 0; }
bool netTimeSynced() { return ntpSynced; }
const char* netTimeSource() { return timeSrc; }

void netSetTime(uint32_t epoch, const char* source) {
  if (epoch < 1700000000) return;
  if (ntpSynced && strcmp(source, "ntp")) return;      // NTP ha la precedenza
  struct timeval tv = { (time_t)epoch, 0 };
  settimeofday(&tv, nullptr);
  strlcpy(timeSrc, source, sizeof(timeSrc));
}

static void startAP() {
  if (apMode) return;
  WiFi.mode(cfg.ssid[0] && !cfg.ap_only ? WIFI_AP_STA : WIFI_AP);
  // password propria della rete (non quella di amministrazione): mostrata sul display e dal QR del tasto BOOT
  WiFi.softAP(apName, apPass);
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true;
  Serial.printf("[net] AP %s  http://%s\n", apName, WiFi.softAPIP().toString().c_str());
}

static void stopAP() {
  if (!apMode) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apMode = false;
}

static void applyStaticIp() {
  if (!cfg.st_ip || curNet > 0) {      // reti aggiuntive: sempre DHCP
    if (curNet > 0) WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0));
    return;
  }
  IPAddress ip, gw, mask, d;
  if (ip.fromString(cfg.ip) && gw.fromString(cfg.gw) && mask.fromString(cfg.mask)) {
    if (!d.fromString(cfg.dns)) d = gw;
    WiFi.config(ip, gw, mask, d);
  }
}

// --- piu' reti: si sceglie la piu' forte tra quelle note visibili
static const char* netSsidOf(int i) { return i == 0 ? cfg.ssid : cfg.wnet[i - 1].ssid; }
static const char* netPassOf(int i) { return i == 0 ? cfg.pass : cfg.wnet[i - 1].pass; }
static int knownNets() { return 1 + cfg.nWnet; }

static int bestOfScan(int n) {
  int best = -1, bestRssi = -1000;
  for (int k = 0; k < n; k++) {
    String s = WiFi.SSID(k);
    for (int i = 0; i < knownNets(); i++)
      if (netSsidOf(i)[0] && s == netSsidOf(i) && WiFi.RSSI(k) > bestRssi) { best = i; bestRssi = WiFi.RSSI(k); }
  }
  WiFi.scanDelete();
  return best;
}

static void joinNet(int i) {
  curNet = i;
  WiFi.disconnect();
  applyStaticIp();
  WiFi.begin(netSsidOf(i), netPassOf(i));
  staSince = millis();
  Serial.printf("[net] connessione a %s\n", netSsidOf(i));
}

void netBegin() {
  snprintf(apName, sizeof(apName), "%s-%s", PRODUCT_SLUG, deviceId);
  // hostname: nome del dispositivo in minuscolo, solo caratteri validi
  size_t j = 0;
  for (size_t i = 0; cfg.name[i] && j < sizeof(hostName) - 1; i++) {
    char c = tolower(cfg.name[i]);
    if (isalnum(c) || c == '-') hostName[j++] = c; else if (c == ' ' || c == '_') hostName[j++] = '-';
  }
  hostName[j] = 0;
  if (!hostName[0]) strlcpy(hostName, apName, sizeof(hostName));
  WiFi.persistent(false);
  WiFi.setHostname(hostName);
  sntp_set_time_sync_notification_cb(onSync);
  if (cfg.ssid[0] && !cfg.ap_only) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    int best = 0;
    if (cfg.nWnet) { int b = bestOfScan(WiFi.scanNetworks(false, false)); if (b >= 0) best = b; }   // scansione all'avvio (~2 s)
    joinNet(best);
  } else {
    startAP();
  }
  configTzTime(cfg.tz, cfg.ntp, "time.google.com");
}

bool netTryConnect(const char* ssid, const char* pass, uint32_t timeoutMs) {
  stopAP();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  applyStaticIp();
  WiFi.begin(ssid, pass);
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) { staSince = millis(); return true; }
    feedLoopWDT();
    delay(100);
  }
  return false;
}

// accende la rete propria per un po' (tasto BOOT); se era gia' accesa per altri motivi non cambia nulla
void netStartApTemp(uint32_t ms) {
  if (apMode && !apTempUntil) return;
  startAP();
  apTempUntil = millis() + ms;
}

void netLoop() {
  if (apMode) dns.processNextRequest();
  if (apTempUntil && (int32_t)(millis() - apTempUntil) > 0) {
    if (WiFi.softAPgetStationNum() == 0) { apTempUntil = 0; if (cfg.setup_done && !cfg.ap_only && cfg.ssid[0]) stopAP(); }
    else apTempUntil = millis() + 60000;      // qualcuno e' collegato: si riprova tra un minuto
  }
  bool c = netConnected();
  if (c && !mdnsUp) {
    if (MDNS.begin(hostName)) {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService(PRODUCT_SLUG, "tcp", 80);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "fw", FW_VERSION);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "id", (const char*)deviceId);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "uid", (const char*)deviceUid);
      // per le app: scoperta automatica in rete locale con nome, variante, scheda e versione dell'API
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "name", (const char*)cfg.name);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "variant", FW_VARIANT);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "board", board->id);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "api", "1");
      mdnsUp = true;
    }
    Serial.printf("[net] connesso a %s, IP %s\n", netSsid(), WiFi.localIP().toString().c_str());
    // se il WiFi funziona e il setup e' completato, l'AP di emergenza non serve piu'
    if (apMode && cfg.setup_done) stopAP();
  }
  if (!c && mdnsUp) { MDNS.end(); mdnsUp = false; }
  // piu' reti: dopo 20 s senza connessione si cerca (senza bloccare) la rete nota piu' forte
  if (c) lostSince = 0;
  else if (!lostSince) lostSince = millis();
  if (cfg.nWnet && cfg.ssid[0] && !cfg.ap_only && !c) {
    if (!scanning && millis() - lostSince > 20000 && millis() - lastScan > 30000) {
      lastScan = millis();
      if (WiFi.scanNetworks(true, false) == WIFI_SCAN_RUNNING) scanning = true;
    } else if (scanning) {
      int n = WiFi.scanComplete();
      if (n >= 0) { scanning = false; int b = bestOfScan(n); if (b >= 0) joinNet(b); }
      else if (n == WIFI_SCAN_FAILED) scanning = false;
    }
  }
  // stazione configurata ma non connessa da 60 s: accende l'AP di emergenza (resta anche la stazione)
  if (!c && !apMode && cfg.ssid[0] && !cfg.ap_only && millis() - staSince > 60000 && millis() - lastTry > 60000) {
    lastTry = millis();
    startAP();
  }
}
