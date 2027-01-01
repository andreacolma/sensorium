#include "config.h"
#include "sems.h"
#include "version.h"
#include "board.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_mac.h>

Config cfg;
char adminPass[16] = "";
char apPass[16] = "";
char deviceId[8] = "";
char deviceUid[13] = "";

static const char* CFG_FILE = "/config.json";

static void cpy(char* dst, size_t n, const char* src) { strlcpy(dst, src ? src : "", n); }
#define CPYF(field, val) cpy(field, sizeof(field), val)

static String randomPass() {
  // niente caratteri ambigui (0/O, 1/l/I)
  const char* al = "abcdefghjkmnpqrstuvwxyzACDEFGHJKLMNPQRSTUVWXYZ23456789";
  char b[11];
  for (int i = 0; i < 10; i++) b[i] = al[esp_random() % strlen(al)];
  b[10] = 0;
  return String(b);
}

// due password separate: amministrazione e rete propria (AP). Il QR del tasto BOOT da' sempre la rete,
// e la password di amministrazione solo se l'utente sceglie l'accesso "laboratorio".
static void genPassword() {
  Preferences p;
  p.begin("sys", false);
  String s = p.getString("pw", "");
  if (s.length() < 8) { s = randomPass(); p.putString("pw", s); }
  String a = p.getString("appw", "");
  if (a.length() < 8 || a == s) { do { a = randomPass(); } while (a == s); p.putString("appw", a); }
  p.end();
  cpy(adminPass, sizeof(adminPass), s.c_str());
  cpy(apPass, sizeof(apPass), a.c_str());
}

void configNewAdminPassword() {
  String s;
  do { s = randomPass(); } while (s == apPass);
  Preferences p; p.begin("sys", false); p.putString("pw", s); p.end();
  cpy(adminPass, sizeof(adminPass), s.c_str());
}

ChannelCfg* chCfg(const char* id, bool create) {
  for (int i = 0; i < cfg.nCh; i++) if (!strcmp(cfg.ch[i].id, id)) return &cfg.ch[i];
  if (!create || cfg.nCh >= MAX_CHANNELS) return nullptr;
  ChannelCfg* c = &cfg.ch[cfg.nCh++];
  *c = ChannelCfg();
  CPYF(c->id, id);
  return c;
}

// true se nello stesso JSON non arriva anche una nuova calibrazione del touch
static bool t_isUnbound(JsonVariantConst j) { return j["touch"].isNull(); }

static void putF(JsonObject o, const char* k, float v) { if (isnan(v)) o[k] = nullptr; else o[k] = v; }
static float getF(JsonVariantConst v, float def) { return v.isNull() ? NAN : (v.is<float>() ? v.as<float>() : def); }

void configToJson(JsonDocument& doc, bool secrets) {
  doc.clear();
  doc["v"] = cfg.v;
  doc["name"] = cfg.name;
  doc["lang"] = cfg.lang;
  JsonObject w = doc["wifi"].to<JsonObject>();
  w["ssid"] = cfg.ssid;
  if (secrets) w["pass"] = cfg.pass;
  w["ap_only"] = cfg.ap_only;
  w["static"] = cfg.st_ip; w["ip"] = cfg.ip; w["gw"] = cfg.gw; w["mask"] = cfg.mask; w["dns"] = cfg.dns;
  JsonArray xn = w["extra"].to<JsonArray>();
  for (int k = 0; k < cfg.nWnet; k++) {
    JsonObject o = xn.add<JsonObject>();
    o["ssid"] = cfg.wnet[k].ssid; o["pass_set"] = cfg.wnet[k].pass[0] != 0;
    if (secrets) o["pass"] = cfg.wnet[k].pass;
  }
  doc["ntp"] = cfg.ntp; doc["tz"] = cfg.tz;
  JsonObject hw = doc["hw"].to<JsonObject>();
  hw["board"] = cfg.board; hw["led_ok"] = cfg.led_ok; hw["ldr_ok"] = cfg.ldr_ok;
  hw["has_ldr"] = board->ldr >= 0;
  doc["access"]["qr_open"] = cfg.qr_open;
  JsonArray lp = hw["led_pins"].to<JsonArray>(); lp.add(board->led_r); lp.add(board->led_g); lp.add(board->led_b);
  JsonObject i = doc["i2c"].to<JsonObject>();
  i["swap"] = cfg.i2c_swap; i["khz"] = cfg.i2c_khz;
  i["pwr_pin"] = cfg.pwr_pin; i["pwr_high"] = cfg.pwr_high; i["pwr_off_ms"] = cfg.pwr_off_ms;
  JsonObject wd = doc["wd"].to<JsonObject>();
  wd["on"] = cfg.wd.on; wd["data_min"] = cfg.wd.data_min; wd["wifi_min"] = cfg.wd.wifi_min;
  JsonObject sm = doc["sems"].to<JsonObject>();
  sm["on"] = cfg.sems.on; sm["account"] = cfg.sems.account;
  JsonArray pl = sm["plants"].to<JsonArray>();
  for (int i = 0; i < cfg.sems.nPlants; i++) { JsonObject o = pl.add<JsonObject>(); o["id"] = cfg.sems.plants[i].id; o["name"] = cfg.sems.plants[i].name; }
  sm["poll_s"] = cfg.sems.poll_s; sm["stats_s"] = cfg.sems.stats_s;
  sm["pwd_set"] = cfg.sems.pwd[0] != 0;
  if (secrets) sm["pwd"] = cfg.sems.pwd;
  doc["sample_s"] = cfg.sample_s; doc["log_s"] = cfg.log_s;
  JsonObject d = doc["display"].to<JsonObject>();
  d["ctrl"] = cfg.disp.ctrl; d["inv"] = cfg.disp.inv; d["bgr"] = cfg.disp.bgr; d["rot"] = cfg.disp.rot;
  d["page_s"] = cfg.disp.page_s; d["bright"] = cfg.disp.bright; d["layout"] = cfg.disp.layout; d["verified"] = cfg.disp.verified;
  d["idle_min"] = cfg.disp.idle_min; d["idle_mode"] = cfg.disp.idle_mode; d["idle_bright"] = cfg.disp.idle_bright;
  d["wake_alarm"] = cfg.disp.wake_alarm; d["status_rot"] = cfg.disp.status_rot;
  JsonObject nt = d["night"].to<JsonObject>();
  nt["on"] = cfg.disp.night_on; nt["from"] = cfg.disp.night_from; nt["to"] = cfg.disp.night_to; nt["bright"] = cfg.disp.night_bright;
  JsonObject ev = doc["events"].to<JsonObject>();
  JsonArray evn = ev["names"].to<JsonArray>(); JsonArray evg = ev["gpio"].to<JsonArray>();
  for (int k = 0; k < EV_MAX; k++) { evn.add(cfg.ev.names[k]); evg.add(cfg.ev.gpio[k]); }
  ev["area"] = cfg.ev.area;
  JsonArray evp = ev["pins"].to<JsonArray>();                     // pin ammessi per i pulsanti su questa scheda
  for (int p : { 35, (int)board->led_r, (int)board->led_g, (int)board->led_b }) if (p >= 0) evp.add(p);
  doc["beep"]["on"] = cfg.beep.on; doc["beep"]["vol"] = cfg.beep.vol;
  JsonObject t = doc["touch"].to<JsonObject>();
  t["x0"] = cfg.touch.x0; t["x1"] = cfg.touch.x1; t["y0"] = cfg.touch.y0; t["y1"] = cfg.touch.y1;
  t["swap"] = cfg.touch.swap; t["ok"] = cfg.touch.ok; t["rot"] = cfg.touch.rot;
  doc["theme"] = cfg.theme;
  JsonObject pal = doc["pal"].to<JsonObject>();
  for (uint8_t k = 0; k < P_COUNT; k++) pal[PAL_KEYS[k]] = hexColor(cfg.pal.c[k]);
  doc["sensors_auto"] = cfg.sensors_auto;
  JsonArray s = doc["sensors"].to<JsonArray>();
  for (int k = 0; k < cfg.nSensors; k++) { JsonObject o = s.add<JsonObject>(); o["model"] = cfg.sensors[k].model; o["addr"] = cfg.sensors[k].addr; }
  JsonObject ch = doc["ch"].to<JsonObject>();
  for (int k = 0; k < cfg.nCh; k++) {
    ChannelCfg& c = cfg.ch[k];
    JsonObject o = ch[c.id].to<JsonObject>();
    o["name"] = c.name; o["cal_g"] = c.cal_g; o["cal_o"] = c.cal_o;
    putF(o, "wl", c.wl); putF(o, "wh", c.wh); putF(o, "al", c.al); putF(o, "ah", c.ah);
    o["log"] = c.log;
  }
  doc["setup_done"] = cfg.setup_done;
}

bool configFromJson(JsonVariantConst j) {
  bool reboot = false;
  if (j["name"].is<const char*>()) CPYF(cfg.name, j["name"]);
  if (j["lang"].is<const char*>()) CPYF(cfg.lang, j["lang"]);
  JsonVariantConst w = j["wifi"];
  if (!w.isNull()) {
    if (w["ssid"].is<const char*>()) { if (strcmp(cfg.ssid, w["ssid"])) reboot = true; CPYF(cfg.ssid, w["ssid"]); }
    if (w["pass"].is<const char*>()) { CPYF(cfg.pass, w["pass"]); reboot = true; }
    if (w["ap_only"].is<bool>()) { if (cfg.ap_only != w["ap_only"].as<bool>()) reboot = true; cfg.ap_only = w["ap_only"]; }
    if (w["static"].is<bool>()) { cfg.st_ip = w["static"]; reboot = true; }
    if (w["ip"].is<const char*>()) CPYF(cfg.ip, w["ip"]);
    if (w["gw"].is<const char*>()) CPYF(cfg.gw, w["gw"]);
    if (w["mask"].is<const char*>()) CPYF(cfg.mask, w["mask"]);
    if (w["dns"].is<const char*>()) CPYF(cfg.dns, w["dns"]);
    if (w["extra"].is<JsonArrayConst>()) {
      // password assente o vuota = invariata (si ritrova per SSID); una rete senza password resta aperta
      auto old = cfg.wnet; uint8_t nOld = cfg.nWnet;
      decltype(cfg.wnet) nw = {}; uint8_t n = 0;
      for (JsonVariantConst e : w["extra"].as<JsonArrayConst>()) {
        const char* ss = e["ssid"] | "";
        if (!ss[0] || n >= WIFI_EXTRA) continue;
        strlcpy(nw[n].ssid, ss, sizeof(nw[n].ssid));
        const char* pw = e["pass"] | "";
        if (pw[0]) strlcpy(nw[n].pass, pw, sizeof(nw[n].pass));
        else for (int k = 0; k < nOld; k++) if (!strcmp(old[k].ssid, ss)) strlcpy(nw[n].pass, old[k].pass, sizeof(nw[n].pass));
        n++;
      }
      bool changed = n != cfg.nWnet || memcmp(nw, cfg.wnet, sizeof(nw)) != 0;
      memcpy(cfg.wnet, nw, sizeof(nw)); cfg.nWnet = n;
      if (changed) reboot = true;
    }
  }
  if (j["access"]["qr_open"].is<bool>()) cfg.qr_open = j["access"]["qr_open"];
  // la scheda va letta prima di tutto il resto: i pin ammessi dipendono dal profilo
  JsonVariantConst hw = j["hw"];
  if (!hw.isNull()) {
    if (hw["board"].is<const char*>()) {
      const char* b = hw["board"];
      if (strcmp(b, cfg.board) && boardSelect(b)) { CPYF(cfg.board, hw["board"]); cfg.pwr_pin = -1; cfg.i2c_swap = false; reboot = true; }
    }
    if (hw["led_ok"].is<int>()) cfg.led_ok = hw["led_ok"].as<int>() & 7;
    if (hw["ldr_ok"].is<bool>()) cfg.ldr_ok = hw["ldr_ok"];
  }
  if (j["ntp"].is<const char*>()) CPYF(cfg.ntp, j["ntp"]);
  if (j["tz"].is<const char*>()) CPYF(cfg.tz, j["tz"]);
  JsonVariantConst i = j["i2c"];
  if (!i.isNull()) {
    if (i["swap"].is<bool>()) { cfg.i2c_swap = i["swap"]; reboot = true; }
    if (i["khz"].is<int>()) cfg.i2c_khz = constrain(i["khz"].as<int>(), 10, 400);
    if (i["pwr_pin"].is<int>()) {
      int p = i["pwr_pin"];
      if (p < 0 || boardPowerPinAllowed(p)) { if (p != cfg.pwr_pin) reboot = true; cfg.pwr_pin = p < 0 ? -1 : p; }
    }
    if (i["pwr_high"].is<bool>()) cfg.pwr_high = i["pwr_high"];
    if (i["pwr_off_ms"].is<int>()) cfg.pwr_off_ms = constrain(i["pwr_off_ms"].as<int>(), 100, 10000);
  }
  if (j["sample_s"].is<int>()) cfg.sample_s = constrain(j["sample_s"].as<int>(), 1, 3600);
  if (j["log_s"].is<int>()) cfg.log_s = constrain(j["log_s"].as<int>(), 1, 86400);
  JsonVariantConst d = j["display"];
  if (!d.isNull()) {
    if (d["ctrl"].is<const char*>()) CPYF(cfg.disp.ctrl, d["ctrl"]);
    if (d["inv"].is<int>()) cfg.disp.inv = d["inv"];
    if (d["bgr"].is<int>()) cfg.disp.bgr = d["bgr"];
    if (d["rot"].is<int>()) {
      cfg.disp.rot = d["rot"].as<int>() & 7;
      if (cfg.touch.ok && cfg.touch.rot != cfg.disp.rot && t_isUnbound(j)) cfg.touch.ok = false;
    }
    if (d["page_s"].is<int>()) cfg.disp.page_s = constrain(d["page_s"].as<int>(), 0, 120);
    if (d["bright"].is<int>()) cfg.disp.bright = d["bright"];
    if (d["layout"].is<int>()) cfg.disp.layout = constrain(d["layout"].as<int>(), 0, 4);
    if (d["idle_min"].is<int>()) cfg.disp.idle_min = constrain(d["idle_min"].as<int>(), 0, 240);
    if (d["idle_mode"].is<int>()) cfg.disp.idle_mode = constrain(d["idle_mode"].as<int>(), 0, 1);
    if (d["idle_bright"].is<int>()) cfg.disp.idle_bright = constrain(d["idle_bright"].as<int>(), 0, 255);
    if (d["wake_alarm"].is<bool>()) cfg.disp.wake_alarm = d["wake_alarm"];
    if (d["status_rot"].is<bool>()) cfg.disp.status_rot = d["status_rot"];
    JsonVariantConst nt = d["night"];
    if (!nt.isNull()) {
      if (nt["on"].is<bool>()) cfg.disp.night_on = nt["on"];
      if (nt["from"].is<int>()) cfg.disp.night_from = constrain(nt["from"].as<int>(), 0, 23);
      if (nt["to"].is<int>()) cfg.disp.night_to = constrain(nt["to"].as<int>(), 0, 23);
      if (nt["bright"].is<int>()) cfg.disp.night_bright = constrain(nt["bright"].as<int>(), 0, 255);
    }
    if (d["verified"].is<bool>()) cfg.disp.verified = d["verified"];
  }
  JsonVariantConst ev = j["events"];
  if (!ev.isNull()) {
    JsonArrayConst n = ev["names"];
    if (!n.isNull()) for (int k = 0; k < EV_MAX; k++) strlcpy(cfg.ev.names[k], k < (int)n.size() ? (n[k] | "") : "", sizeof(cfg.ev.names[k]));
    JsonArrayConst g = ev["gpio"];
    int8_t oldG[EV_MAX]; memcpy(oldG, cfg.ev.gpio, sizeof(oldG));
    if (!g.isNull()) for (int k = 0; k < EV_MAX; k++) {
      int p = k < (int)g.size() ? (g[k] | -1) : -1;
      bool ok = p == 35 || p == board->led_r || p == board->led_g || p == board->led_b;
      if (p == cfg.pwr_pin) ok = false;                           // gia' usato per alimentare i sensori
      cfg.ev.gpio[k] = ok ? p : -1;
      if (ok) for (int q = 0; q < k; q++) if (cfg.ev.gpio[q] == p) cfg.ev.gpio[k] = -1;   // un pin, un evento
    }
    if (ev["area"].is<bool>()) cfg.ev.area = ev["area"];
    if (memcmp(oldG, cfg.ev.gpio, sizeof(oldG))) reboot = true;  // i pin si configurano all'avvio
  }
  JsonVariantConst bp = j["beep"];
  if (!bp.isNull()) {
    if (bp["on"].is<bool>()) cfg.beep.on = bp["on"];
    if (bp["vol"].is<int>()) cfg.beep.vol = constrain(bp["vol"].as<int>(), 0, 100);
  }
  JsonVariantConst t = j["touch"];
  if (!t.isNull()) {
    if (t["x0"].is<int>()) cfg.touch.x0 = t["x0"];
    if (t["x1"].is<int>()) cfg.touch.x1 = t["x1"];
    if (t["y0"].is<int>()) cfg.touch.y0 = t["y0"];
    if (t["y1"].is<int>()) cfg.touch.y1 = t["y1"];
    if (t["swap"].is<bool>()) cfg.touch.swap = t["swap"];
    if (t["ok"].is<bool>()) cfg.touch.ok = t["ok"];
    if (t["rot"].is<int>()) cfg.touch.rot = t["rot"].as<int>() & 7;
  }
  if (j["theme"].is<const char*>()) {
    const char* th = j["theme"];
    if (!strcmp(th, "custom") || themeById(th)) CPYF(cfg.theme, th);
  }
  if (j["pal"].is<JsonObjectConst>()) {
    for (uint8_t k = 0; k < P_COUNT; k++) {
      uint32_t c;
      if (parseHexColor(j["pal"][PAL_KEYS[k]] | (const char*)nullptr, c)) cfg.pal.c[k] = c;
    }
  }
  if (j["sensors_auto"].is<bool>()) cfg.sensors_auto = j["sensors_auto"];
  JsonVariantConst sm = j["sems"];
  if (!sm.isNull()) {
    if (sm["on"].is<bool>()) { if (cfg.sems.on != sm["on"].as<bool>()) reboot = true; cfg.sems.on = sm["on"]; }
    if (sm["account"].is<const char*>()) CPYF(cfg.sems.account, sm["account"]);
    if (sm["plants"].is<JsonArrayConst>()) {
      String before; for (int i = 0; i < cfg.sems.nPlants; i++) before += String(cfg.sems.plants[i].id) + "/" + cfg.sems.plants[i].name + ";";
      uint8_t n = 0;
      for (JsonVariantConst p : sm["plants"].as<JsonArrayConst>()) {
        const char* id = p["id"] | "";
        if (!id[0] || n >= SEMS_MAX_PLANTS) continue;
        CPYF(cfg.sems.plants[n].id, id);
        CPYF(cfg.sems.plants[n].name, p["name"] | "");
        n++;
      }
      cfg.sems.nPlants = n;
      String after; for (int i = 0; i < n; i++) after += String(cfg.sems.plants[i].id) + "/" + cfg.sems.plants[i].name + ";";
      if (before != after) reboot = true;            // cambiano i canali

    } else if (sm["station"].is<const char*>() && sm["station"].as<const char*>()[0]) {   // formato 0.4.0
      CPYF(cfg.sems.plants[0].id, sm["station"]); cfg.sems.plants[0].name[0] = 0;
      if (cfg.sems.nPlants != 1) reboot = true;
      cfg.sems.nPlants = 1;
    }
    if (sm["poll_s"].is<int>()) cfg.sems.poll_s = max(20, sm["poll_s"].as<int>());
    if (sm["stats_s"].is<int>()) cfg.sems.stats_s = max(120, sm["stats_s"].as<int>());
    if (sm["pwd"].is<const char*>()) CPYF(cfg.sems.pwd, sm["pwd"]);              // gia' trasformata (backup)
    if (sm["pass"].is<const char*>() && sm["pass"].as<const char*>()[0])          // password in chiaro dal form
      semsPasswordToPwd(sm["pass"], cfg.sems.pwd, sizeof(cfg.sems.pwd));
  }
  JsonVariantConst wd = j["wd"];
  if (!wd.isNull()) {
    if (wd["on"].is<bool>()) cfg.wd.on = wd["on"];
    if (wd["data_min"].is<int>()) cfg.wd.data_min = constrain(wd["data_min"].as<int>(), 1, 1440);
    if (wd["wifi_min"].is<int>()) cfg.wd.wifi_min = constrain(wd["wifi_min"].as<int>(), 0, 1440);
  }
  if (j["sensors"].is<JsonArrayConst>()) {
    cfg.nSensors = 0;
    for (JsonVariantConst s : j["sensors"].as<JsonArrayConst>()) {
      if (cfg.nSensors >= MAX_SENSORS) break;
      CPYF(cfg.sensors[cfg.nSensors].model, s["model"]);
      cfg.sensors[cfg.nSensors].addr = s["addr"] | 0;
      cfg.nSensors++;
    }
    reboot = true;
  }
  if (j["ch"].is<JsonObjectConst>()) {
    for (JsonPairConst kv : j["ch"].as<JsonObjectConst>()) {
      ChannelCfg* c = chCfg(kv.key().c_str(), true);
      if (!c) break;
      JsonVariantConst o = kv.value();
      if (o["name"].is<const char*>()) CPYF(c->name, o["name"]);
      if (o["cal_g"].is<float>()) c->cal_g = o["cal_g"];
      if (o["cal_o"].is<float>()) c->cal_o = o["cal_o"];
      if (!o["wl"].isUnbound()) c->wl = getF(o["wl"], c->wl);
      if (!o["wh"].isUnbound()) c->wh = getF(o["wh"], c->wh);
      if (!o["al"].isUnbound()) c->al = getF(o["al"], c->al);
      if (!o["ah"].isUnbound()) c->ah = getF(o["ah"], c->ah);
      if (o["log"].is<bool>()) c->log = o["log"];
    }
  }
  if (j["setup_done"].is<bool>()) cfg.setup_done = j["setup_done"];
  return reboot;
}

bool configSave() {
  JsonDocument doc;
  configToJson(doc, true);
  File f = LittleFS.open(CFG_FILE, "w");
  if (!f) return false;
  serializeJson(doc, f);
  f.close();
  return true;
}

void configFactoryReset() {
  LittleFS.remove(CFG_FILE);
  char b[sizeof(cfg.board)]; strlcpy(b, cfg.board, sizeof(b));   // la scheda e' un dato dell'hardware: resta
  cfg = Config();
  strlcpy(cfg.board, b, sizeof(cfg.board));
  if (strcmp(cfg.board, "cyd28")) configSave();
}

void configBegin() {
  if (!LittleFS.begin(true)) Serial.println("[cfg] LittleFS non disponibile");
  uint8_t mac[6]; esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(deviceId, sizeof(deviceId), "%02X%02X", mac[4], mac[5]);
  snprintf(deviceUid, sizeof(deviceUid), "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  genPassword();
  File f = LittleFS.open(CFG_FILE, "r");
  if (f) {
    JsonDocument doc;
    if (deserializeJson(doc, f) == DeserializationError::Ok) configFromJson(doc.as<JsonVariantConst>());
    else Serial.println("[cfg] config.json non valido, uso i default");
    f.close();
  }
  if (!cfg.name[0]) snprintf(cfg.name, sizeof(cfg.name), "%s-%s", PRODUCT_SLUG, deviceId);
}
