#include "serialproto.h"
#include "ota.h"
#include "sems.h"
#include "version.h"
#include "board.h"
#include "config.h"
#include "display.h"
#include "sensors.h"
#include "datalog.h"
#include "netmgr.h"
#include "i2cbus.h"
#include "i18n.h"
#include "theme.h"
#include "watchdog.h"
#include <LittleFS.h>
#include <esp_chip_info.h>
#include <WiFi.h>

static char line[8192];
static size_t lineLen = 0;
static bool liveOn = false, ldrOn = false, touchOn = false;
static uint32_t lastLdr = 0, lastTouchEvt = 0;
static bool touchWasDown = false;
static uint32_t touchUpMs = 0;
static TouchRaw lastRaw;

void protoEvt(JsonDocument& doc) {
  Serial.print("@EVT ");
  serializeJson(doc, Serial);
  Serial.println();
}

static void ack(const char* cmd, bool ok, const char* msg = nullptr) {
  JsonDocument d;
  d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = ok;
  if (msg) d["msg"] = msg;
  protoEvt(d);
}

void hwToJson(JsonDocument& doc) {
  doc["proto"] = PROTO_VERSION;
  doc["product"] = PRODUCT_NAME;
  doc["fw"] = FW_VERSION;
  doc["build"] = FW_BOARD;
  doc["id"] = deviceId;
  doc["name"] = cfg.name;
  esp_chip_info_t ci; esp_chip_info(&ci);
  doc["chip"] = ESP.getChipModel();
  doc["rev"] = ci.revision;
  doc["flash_mb"] = ESP.getFlashChipSize() / (1024 * 1024);
  doc["psram"] = psramFound();
  doc["board"] = board->id;
  doc["board_name"] = board->name;
  JsonArray bl = doc["boards"].to<JsonArray>();
  for (int k = 0; k < BOARD_COUNT; k++) bl.add(BOARDS[k]->id);
  doc["has_ldr"] = board->ldr >= 0;
  doc["led_ok"] = cfg.led_ok; doc["ldr_ok"] = cfg.ldr_ok;
  if (strcmp(displayController(), "none")) {
    JsonObject d = doc["display"].to<JsonObject>();
    d["ctrl"] = displayController();
    char b[12]; snprintf(b, sizeof(b), "0x%08lX", (unsigned long)displayRawId());
    d["id"] = b;
    d["method"] = displayDetectMethod();
    d["w"] = lcdWidth(); d["h"] = lcdHeight();
    d["inv"] = cfg.disp.inv; d["bgr"] = cfg.disp.bgr; d["rot"] = cfg.disp.rot;
    d["verified"] = cfg.disp.verified;
    d["deg"] = ((cfg.disp.rot - 1) & 3) * 90; d["mirror"] = (cfg.disp.rot & 4) != 0;
  } else doc["display"] = nullptr;
  doc["touch"] = "XPT2046";
  doc["touch_cal"] = cfg.touch.ok;
  doc["theme"] = cfg.theme;
  doc["sd"] = nullptr;      // microSD: non ancora gestita
  JsonObject i = doc["i2c"].to<JsonObject>();
  i["sda"] = i2cSda(); i["scl"] = i2cScl(); i["khz"] = cfg.i2c_khz; i["recoveries"] = i2cRecoveries;
  i["pwr_pin"] = cfg.pwr_pin; i["power_cycles"] = i2cPowerCycles;
  if (cfg.pwr_pin >= 0) i["pwr_note"] = boardPowerPinNote(cfg.pwr_pin);
  JsonObject w = doc["wd"].to<JsonObject>();
  w["on"] = cfg.wd.on; w["last"] = wdLastReason();
  doc["reset"] = resetReasonName();
  otaToJson(doc["ota"].to<JsonObject>());
  semsToJson(doc["sems"].to<JsonObject>());
  doc["variant"] = FW_VARIANT;
  doc["heap_free"] = ESP.getFreeHeap(); doc["heap_min"] = ESP.getMinFreeHeap();
  doc["uptime"] = millis() / 1000;
  sensorsToJson(doc["sensors"].to<JsonArray>(), false);
  JsonObject n = doc["net"].to<JsonObject>();
  n["mode"] = netConnected() ? "sta" : (netIsAP() ? "ap" : "off");
  n["ip"] = netIp(); n["host"] = netHostname(); n["ap"] = netApName(); n["rssi"] = netRssi();
  doc["lang"] = i18nCode();
  doc["log_kb"] = logSize() / 1024;
  doc["fs_kb"] = LittleFS.totalBytes() / 1024;
  doc["fs_used_kb"] = LittleFS.usedBytes() / 1024;
  doc["setup_done"] = cfg.setup_done;
  doc["time_ok"] = time(nullptr) > 1700000000;
}

void protoSendHw() {
  JsonDocument d;
  hwToJson(d);
  Serial.print("@HW ");
  serializeJson(d, Serial);
  Serial.println();
}

bool protoLiveActive() { return liveOn; }

void protoOnSample() {
  if (!liveOn) return;
  JsonDocument d;
  d["evt"] = "live";
  channelsToJson(d["ch"].to<JsonArray>());
  protoEvt(d);
}

static void sendScan() {
  Detected det[24];
  int n = sensorsDetect(det, 24);
  JsonDocument d;
  d["evt"] = "scan";
  JsonArray a = d["found"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = a.add<JsonObject>();
    o["addr"] = det[i].addr;
    if (det[i].model[0]) {
      o["model"] = det[i].model;
      const DriverInfo* di = driverByModel(det[i].model);
      if (di) { o["desc"] = di->desc; o["kind"] = (int)di->kind; }
    } else o["model"] = nullptr;
  }
  protoEvt(d);
}

static void handle(JsonDocument& in) {
  const char* cmd = in["cmd"] | "";
  if (!strcmp(cmd, "hw")) { protoSendHw(); return; }

  if (!strcmp(cmd, "display")) {
    bool reinit = false;
    if (in["ctrl"].is<const char*>() && strcmp(cfg.disp.ctrl, in["ctrl"])) { strlcpy(cfg.disp.ctrl, in["ctrl"], sizeof(cfg.disp.ctrl)); reinit = true; }
    if (in["bgr"].is<int>() && cfg.disp.bgr != in["bgr"].as<int>()) { cfg.disp.bgr = in["bgr"]; reinit = true; }
    if (in["inv"].is<int>()) cfg.disp.inv = in["inv"];
    if (in["rot"].is<int>()) {
      cfg.disp.rot = in["rot"].as<int>() & 7;
      if (cfg.touch.ok && cfg.touch.rot != cfg.disp.rot) cfg.touch.ok = false;   // va ricalibrato
    }
    if (reinit) displayBegin(); else displayApply();
    displayShowPattern(TP_CORNERS);
    ack(cmd, true);
    return;
  }
  if (!strcmp(cmd, "pattern")) {
    const char* p = in["p"] | "none";
    TestPattern tp = !strcmp(p, "corners") ? TP_CORNERS : !strcmp(p, "bars") ? TP_BARS : !strcmp(p, "target") ? TP_TARGET :
                     !strcmp(p, "white") ? TP_WHITE : !strcmp(p, "black") ? TP_BLACK : TP_NONE;
    displayShowPattern(tp, in["x"] | 0, in["y"] | 0);
    JsonDocument d; d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = true; d["w"] = lcdWidth(); d["h"] = lcdHeight();
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "backlight")) { displayBacklightTest(); ack(cmd, true); return; }
  if (!strcmp(cmd, "touch")) { touchOn = in["on"] | false; ack(cmd, true); return; }
  if (!strcmp(cmd, "led")) {
    const char* c = in["c"] | "off";
    ledSet(!strcmp(c, "r"), !strcmp(c, "g"), !strcmp(c, "b"));
    ack(cmd, true);
    return;
  }
  if (!strcmp(cmd, "ldr")) { ldrOn = in["on"] | false; ack(cmd, true); return; }
  if (!strcmp(cmd, "scan")) { sendScan(); return; }
  if (!strcmp(cmd, "live")) { liveOn = in["on"] | false; ack(cmd, true); return; }
  if (!strcmp(cmd, "sensors")) {
    // imposta l'elenco dei sensori (dal risultato dello scan) e ricostruisce canali e log
    JsonDocument c; c["sensors"] = in["sensors"];
    if (in["auto"].is<bool>()) c["sensors_auto"] = in["auto"];
    configFromJson(c.as<JsonVariantConst>());
    configSave();
    sensorsBuild(); logBegin(); uiBegin();
    JsonDocument d; d["evt"] = "channels";
    channelsToJson(d["ch"].to<JsonArray>());
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "config_get")) {
    JsonDocument d; d["evt"] = "config";
    JsonDocument c; configToJson(c, false);
    d["cfg"] = c;
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "config_set")) {
    bool rb = configFromJson(in["cfg"].as<JsonVariantConst>());
    bool ok = configSave();
    if (!in["cfg"]["sensors"].isNull() || !in["cfg"]["ch"].isNull()) { sensorsBuild(); logBegin(); }
    displayApply();
    if (!displayInTest()) uiBegin();
    JsonDocument d; d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = ok; d["reboot"] = rb;
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "sensor_power")) { ack(cmd, sensorsPowerCycleNow(), cfg.pwr_pin < 0 ? "no power pin configured" : nullptr); return; }
  if (!strcmp(cmd, "touch_cal")) { ack(cmd, touchCalibrateOnDevice()); return; }
  if (!strcmp(cmd, "theme_get")) {
    JsonDocument d; d["evt"] = "theme"; themeToJson(d["theme"].to<JsonObject>());
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "lang_set")) { ack(cmd, i18nInstall(in["lang"].as<JsonVariantConst>())); return; }
  if (!strcmp(cmd, "lang_reset")) { i18nRemove(); ack(cmd, true); return; }
  if (!strcmp(cmd, "time")) { netSetTime(in["epoch"] | 0UL, "serial"); ack(cmd, time(nullptr) > 1700000000); return; }
  if (!strcmp(cmd, "wifi")) {
    const char* ssid = in["ssid"] | "";
    const char* pass = in["pass"] | "";
    JsonDocument c; c["wifi"]["ssid"] = ssid; c["wifi"]["pass"] = pass; c["wifi"]["ap_only"] = false;
    if (in["static"].is<bool>()) {
      c["wifi"]["static"] = in["static"]; c["wifi"]["ip"] = in["ip"]; c["wifi"]["gw"] = in["gw"];
      c["wifi"]["mask"] = in["mask"]; c["wifi"]["dns"] = in["dns"];
    }
    configFromJson(c.as<JsonVariantConst>());
    bool ok = netTryConnect(ssid, pass, 20000);
    if (ok) configSave();
    JsonDocument d;
    d["evt"] = "wifi"; d["ok"] = ok;
    if (ok) {
      d["ip"] = WiFi.localIP().toString(); d["mask"] = WiFi.subnetMask().toString();
      d["gw"] = WiFi.gatewayIP().toString(); d["rssi"] = WiFi.RSSI(); d["host"] = netHostname();
    }
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "ap")) {
    JsonDocument c; c["wifi"]["ap_only"] = true;
    configFromJson(c.as<JsonVariantConst>()); configSave();
    JsonDocument d; d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = true; d["ap"] = netApName(); d["pass"] = adminPass; d["ap_pass"] = apPass;
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "done")) {
    cfg.setup_done = true;
    configSave();
    touchOn = ldrOn = false; ledSet(false, false, false);
    displayEndTest();
    JsonDocument d; d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = true; d["pass"] = adminPass; d["ap"] = netApName(); d["ap_pass"] = apPass;
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "password")) {     // la password si mostra solo via USB: chi ha il cavo ha il dispositivo
    JsonDocument d; d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = true; d["pass"] = adminPass; d["ap"] = netApName(); d["ap_pass"] = apPass;
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "password_new")) { // nuova password di amministrazione (recupero via USB); la configurazione resta
    configNewAdminPassword();
    JsonDocument d; d["evt"] = "ack"; d["cmd"] = cmd; d["ok"] = true; d["pass"] = adminPass; d["ap"] = netApName(); d["ap_pass"] = apPass;
    protoEvt(d);
    return;
  }
  if (!strcmp(cmd, "reboot")) { ack(cmd, true); delay(200); ESP.restart(); }
  if (!strcmp(cmd, "factory_reset")) { configFactoryReset(); logClear(); i18nRemove(); ack(cmd, true); delay(200); ESP.restart(); }
  ack(cmd, false, "unknown command");
}

void protoBegin() { protoSendHw(); }

void protoLoop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[lineLen] = 0;
      if (lineLen > 5 && !strncmp(line, "@CMD ", 5)) {
        JsonDocument in;
        if (deserializeJson(in, line + 5) == DeserializationError::Ok) handle(in);
        else ack("?", false, "bad json");
      }
      lineLen = 0;
      continue;
    }
    if (lineLen < sizeof(line) - 1) line[lineLen++] = c;
  }
  uint32_t ms = millis();
  if (ldrOn && ms - lastLdr > 200) {
    lastLdr = ms;
    JsonDocument d; d["evt"] = "ldr"; d["v"] = ldrRead();
    protoEvt(d);
  }
  if (touchOn && ms - lastTouchEvt > 30) {
    lastTouchEvt = ms;
    TouchRaw t = touchReadRaw();
    if (t.down) { lastRaw = t; touchWasDown = true; touchUpMs = ms; }
    else if (touchWasDown && ms - touchUpMs >= 120) {
      // un evento per tocco, dopo 120 ms di rilascio continuo (il resistivo rimbalza al rilascio),
      // con l'ultima posizione stabile
      touchWasDown = false;
      JsonDocument d; d["evt"] = "touch"; d["x"] = lastRaw.x; d["y"] = lastRaw.y; d["z"] = lastRaw.z;
      int16_t sx, sy;
      if (cfg.touch.ok) {
        float fx = (float)((int)lastRaw.x - cfg.touch.x0) / (float)(cfg.touch.x1 - cfg.touch.x0);
        float fy = (float)((int)lastRaw.y - cfg.touch.y0) / (float)(cfg.touch.y1 - cfg.touch.y0);
        if (cfg.touch.swap) { float tmp = fx; fx = fy; fy = tmp; }
        sx = fx * (lcdWidth() - 1); sy = fy * (lcdHeight() - 1);
        d["sx"] = sx; d["sy"] = sy;
      }
      protoEvt(d);
    }
  }
}
