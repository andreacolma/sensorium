#include "netmgr.h"
#include "config.h"
#include "version.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <esp_sntp.h>
#include <sys/time.h>

static DNSServer dns;
static bool apMode = false, mdnsUp = false, ntpSynced = false;
static char apName[33], hostName[33];
static char timeSrc[10] = "";
static uint32_t lastTry = 0, staSince = 0;

static void onSync(struct timeval*) { ntpSynced = true; strcpy(timeSrc, "ntp"); }

bool netConnected() { return WiFi.status() == WL_CONNECTED; }
bool netIsAP() { return apMode; }
String netIp() { return netConnected() ? WiFi.localIP().toString() : (apMode ? WiFi.softAPIP().toString() : String("")); }
const char* netSsid() { return cfg.ssid; }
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
  // la password dell'AP e' quella di amministrazione, mostrata sul display e sulla seriale
  WiFi.softAP(apName, adminPass);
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
  if (!cfg.st_ip) return;
  IPAddress ip, gw, mask, d;
  if (ip.fromString(cfg.ip) && gw.fromString(cfg.gw) && mask.fromString(cfg.mask)) {
    if (!d.fromString(cfg.dns)) d = gw;
    WiFi.config(ip, gw, mask, d);
  }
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
    applyStaticIp();
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.ssid, cfg.pass);
    staSince = millis();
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

void netLoop() {
  if (apMode) dns.processNextRequest();
  bool c = netConnected();
  if (c && !mdnsUp) {
    if (MDNS.begin(hostName)) {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService(PRODUCT_SLUG, "tcp", 80);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "fw", FW_VERSION);
      MDNS.addServiceTxt(PRODUCT_SLUG, "tcp", "id", (const char*)deviceId);
      mdnsUp = true;
    }
    Serial.printf("[net] connesso a %s, IP %s\n", cfg.ssid, WiFi.localIP().toString().c_str());
    // se il WiFi funziona e il setup e' completato, l'AP di emergenza non serve piu'
    if (apMode && cfg.setup_done) stopAP();
  }
  if (!c && mdnsUp) { MDNS.end(); mdnsUp = false; }
  // stazione configurata ma non connessa da 60 s: accende l'AP di emergenza (resta anche la stazione)
  if (!c && !apMode && cfg.ssid[0] && !cfg.ap_only && millis() - staSince > 60000 && millis() - lastTry > 60000) {
    lastTry = millis();
    startAP();
  }
}
