#include "i18n.h"
#include "config.h"
#include <LittleFS.h>

struct KV { const char* k; const char* v; };
static const KV EN[] = {
  {"setup", "Setup"},
  {"setup_hint", "Open the web installer, or join this WiFi:"},
  {"network", "Network"},
  {"password", "Password"},
  {"open", "Then open"},
  {"no_sensors", "No sensors found"},
  {"check_cable", "Check the I2C sensor cable"},
  {"waiting_time", "Waiting for time sync"},
  {"sensors", "Sensors"},
  {"uptime", "Uptime"},
  {"log", "Log"},
  {"wifi", "WiFi"},
  {"ap_mode", "Access point"},
  {"offline", "Offline"},
  {"errors", "errors"},
  {"status", "Status"},
  {"last24h", "last 24 h"},
  {"no_data", "No data yet"},
  {"touch_here", "Touch the target"},
  {"test_pattern", "Display test"},
  {"min", "min"},
  {"max", "max"},
  {"wizard", "Guided setup"},
  {"sensor_missing", "missing"},
  {"sensor_error", "error"},
  {"sensor_wait", "waiting"},
  {"acc_wifi", "1/2  Join the device network"},
  {"acc_page", "2/2  Open the device page"},
  {"acc_admin", "User"},
  {"acc_url", "Address"},
  {"ev_title", "Mark an event"},
  {"ev_marked", "Marked"},
  {"ev_undo", "UNDO"},
  {"cancel", "Cancel"},
  {"ota_running", "Updating firmware..."},
  {"admin_pass", "Admin password (web page)"},
  {"acc_closed", "Admin password required (field mode)"},
  {"acc_hint", "BOOT: next QR   touch: close"},
  {nullptr, nullptr}
};

static JsonDocument langDoc;
static bool loaded = false;

const char* T(const char* key) {
  if (loaded) {
    JsonVariantConst v = langDoc["disp"][key];
    if (v.is<const char*>()) return v.as<const char*>();
  }
  for (const KV* p = EN; p->k; p++) if (!strcmp(p->k, key)) return p->v;
  return key;
}

const char* i18nCode() {
  if (loaded && langDoc["lang"].is<const char*>()) return langDoc["lang"].as<const char*>();
  return "en";
}

void i18nBegin() {
  loaded = false;
  File f = LittleFS.open("/lang.json", "r");
  if (!f) return;
  langDoc.clear();
  // solo la sezione del display va in RAM: la sezione web la serve il web server dal file
  JsonDocument filter;
  filter["lang"] = true; filter["name"] = true; filter["disp"] = true;
  if (deserializeJson(langDoc, f, DeserializationOption::Filter(filter)) == DeserializationError::Ok) loaded = true;
  f.close();
}

bool i18nInstall(JsonVariantConst lang) {
  if (!lang["lang"].is<const char*>()) return false;
  File f = LittleFS.open("/lang.json", "w");
  if (!f) return false;
  serializeJson(lang, f);
  f.close();
  strlcpy(cfg.lang, lang["lang"].as<const char*>(), sizeof(cfg.lang));
  configSave();
  i18nBegin();
  return true;
}

void i18nRemove() {
  LittleFS.remove("/lang.json");
  strlcpy(cfg.lang, "en", sizeof(cfg.lang));
  configSave();
  loaded = false;
}
