#include "web.h"
#include "ota.h"
#include "webui.h"
#include "version.h"
#include "config.h"
#include "sensors.h"
#include "datalog.h"
#include "netmgr.h"
#include "serialproto.h"
#include "display.h"
#include "i18n.h"
#include "theme.h"
#include "sems.h"
#include "tokens.h"
#include "events.h"
#include "display.h"
#include "board.h"
#include "features.h"
#include "version.h"
#include <WebServer.h>
#include <LittleFS.h>
#include <sys/time.h>

static WebServer server(80);
bool requestTouchCal = false;     // eseguita dal loop principale, non dentro la richiesta HTTP
#define LOGO_MAX (32 * 1024)
static bool pendingReboot = false;
static uint32_t rebootAt = 0;

// stampa su un client in blocchi, per non tenere file interi in RAM
class ChunkPrint : public Print {
public:
  size_t write(uint8_t c) override { buf[n++] = c; if (n == sizeof(buf)) flush(); return 1; }
  size_t write(const uint8_t* b, size_t len) override { for (size_t i = 0; i < len; i++) write(b[i]); return len; }
  void flush() { if (n) { server.sendContent((const char*)buf, n); n = 0; } }
private:
  uint8_t buf[1024]; size_t n = 0;
};

static void sendJson(JsonDocument& d, int code = 200) {
  String s; serializeJson(d, s);
  server.send(code, "application/json", s);
}

// accesso con la password di amministrazione (pagina web, installer): alcune cose solo cosi', mai con il token
static bool isAdmin() { return server.authenticate("admin", adminPass); }
static const char* bearer() {
  static String a; a = server.header("Authorization");
  return a.startsWith("Bearer ") ? a.c_str() + 7 : nullptr;
}

static bool requireAuth() {
  if (server.authenticate("admin", adminPass)) return true;
  // app abbinate: "Authorization: Bearer <token>"
  String a = server.header("Authorization");
  if (a.startsWith("Bearer ") && tokensCheck(a.c_str() + 7)) return true;
  // niente WWW-Authenticate: il login lo gestisce la pagina, senza la finestra nativa del browser
  server.send(401, "application/json", "{\"error\":\"auth\"}");
  return false;
}

static bool parseBody(JsonDocument& d) {
  if (!server.hasArg("plain")) return false;
  return deserializeJson(d, server.arg("plain")) == DeserializationError::Ok;
}

static void scheduleReboot() { pendingReboot = true; rebootAt = millis() + 800; }

static void hState() {
  JsonDocument d;
  d["name"] = cfg.name;
  d["time"] = (uint32_t)time(nullptr);
  d["time_ok"] = time(nullptr) > 1700000000;
  d["time_src"] = netTimeSource();
  d["uptime"] = millis() / 1000;
  d["setup_done"] = cfg.setup_done;
  channelsToJson(d["ch"].to<JsonArray>());
  sendJson(d);
}

static void hHw() { JsonDocument d; hwToJson(d); d["uptime"] = millis() / 1000; sendJson(d); }

// --- API per le app (WiFi). Versione dell'API separata da quella del firmware: l'app si adatta a "api" e "caps".
#define APP_API 1
static void hInfo() {
  JsonDocument d;
  d["api"] = APP_API;
  d["product"] = PRODUCT_NAME; d["fw"] = FW_VERSION; d["variant"] = FW_VARIANT;
  d["id"] = (const char*)deviceId; d["uid"] = (const char*)deviceUid; d["name"] = cfg.name;
  d["board"] = board->id; d["board_name"] = board->name;
  d["time"] = (uint32_t)time(nullptr); d["uptime"] = millis() / 1000;
  d["sample_s"] = cfg.sample_s;
  JsonObject c = d["caps"].to<JsonObject>();
  c["stream"] = true;        // /api/v1/stream (Server-Sent Events)
  c["log_since"] = true;     // /api/v1/log.csv?since=<epoch>
  c["history"] = true;       // /api/v1/history
  c["pair"] = true;          // /api/v1/pair + token
  c["events"] = true;        // /api/v1/events, /api/v1/events/mark
  c["ble"] = false;          // BLE solo sulle schede ESP32-S3
  c["sems"] = SENSORIUM_SEMS ? true : false;
  JsonArray ch = d["ch"].to<JsonArray>();
  channelsToJson(ch);
  // soglie di attenzione/allarme (solo quelle impostate): l'app le usa per colori e notifiche
  for (int i = 0; i < nChannels && i < (int)ch.size(); i++) {
    const ChannelCfg* cc = channels[i].cc;
    if (!cc) continue;
    JsonObject o = ch[i];
    if (!isnan(cc->wl)) o["wl"] = cc->wl;
    if (!isnan(cc->wh)) o["wh"] = cc->wh;
    if (!isnan(cc->al)) o["al"] = cc->al;
    if (!isnan(cc->ah)) o["ah"] = cc->ah;
  }
  sendJson(d);
}

// abbinamento: password di amministrazione -> token personale per l'app. Dopo 5 errori, 60 s di pausa.
static uint8_t pairFails = 0;
static uint32_t pairBlockUntil = 0;
static void hPair() {
  if (pairBlockUntil && (int32_t)(millis() - pairBlockUntil) < 0) { server.send(429, "application/json", "{\"error\":\"wait\"}"); return; }
  JsonDocument in; parseBody(in);
  const char* pw = in["pass"] | "";
  if (strcmp(pw, adminPass) != 0) {
    if (++pairFails >= 5) { pairFails = 0; pairBlockUntil = millis() + 60000; }
    server.send(401, "application/json", "{\"error\":\"auth\"}");
    return;
  }
  pairFails = 0;
  String t = tokensAdd(in["name"] | "app");
  if (!t.length()) { server.send(409, "application/json", "{\"error\":\"full\"}"); return; }
  JsonDocument d; d["token"] = t; d["id"] = (const char*)deviceId; d["uid"] = (const char*)deviceUid; d["name"] = cfg.name;
  sendJson(d);
}

static void hTokens() {
  if (!requireAuth()) return;
  JsonDocument d; tokensToJson(d["apps"].to<JsonArray>()); d["max"] = TOK_MAX;
  sendJson(d);
}

static void hTokenRevoke() {
  if (!requireAuth()) return;
  JsonDocument in; parseBody(in);
  // {"self":true}: l'app revoca il proprio token (quello della richiesta), senza indovinare la posizione
  int i = (in["self"] | false) ? tokensIndexOf(bearer()) : (in["i"] | -1);
  bool ok = tokensRevoke(i);
  server.send(ok ? 200 : 404, "application/json", ok ? "{\"ok\":true}" : "{\"error\":\"not found\"}");
}

// eventi segnati: elenco dei nomi e degli ultimi eventi; segnare richiede l'accesso (admin o token)
static void hEvents() { JsonDocument d; eventsToJson(d.to<JsonObject>()); sendJson(d); }
static void hEventMark() {
  if (!requireAuth()) return;
  JsonDocument in; parseBody(in);
  int i = in["i"] | -1;
  if (in["name"].is<const char*>()) for (int k = 0; k < EV_MAX; k++) if (!strcmp(cfg.ev.names[k], in["name"])) i = k;
  bool ok = eventsMark(i, false);
  server.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"error\":\"event\"}");
}
static void hBeepTest() {
  if (!requireAuth()) return;
  JsonDocument in; parseBody(in);
  if (in["vol"].is<int>()) cfg.beep.vol = constrain(in["vol"].as<int>(), 0, 100);   // prova del volume (si salva con Salva)
  boardBeep(2);
  server.send(200, "application/json", "{\"ok\":true}");
}

// dati in tempo reale (Server-Sent Events): la connessione resta aperta e riceve un messaggio a ogni campione.
// Il server web resta libero: si tiene una copia della connessione, il server rilascia la sua.
#define SSE_MAX 3
static NetworkClient sse[SSE_MAX];
static uint32_t sseLastPing = 0;
static void hStream() {
  int slot = -1;
  for (int i = 0; i < SSE_MAX; i++) if (!sse[i].connected()) { sse[i].stop(); slot = i; break; }
  if (slot < 0) { server.send(503, "application/json", "{\"error\":\"busy\"}"); return; }
  NetworkClient c = server.client();
  c.print("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nCache-Control: no-cache\r\n"
          "Connection: keep-alive\r\nAccess-Control-Allow-Origin: *\r\n\r\nretry: 5000\n\n");
  c.setTimeout(1);
  sse[slot] = c;
}

void webStreamEvent(const char* name, uint32_t t) {
  JsonDocument d; d["t"] = t; d["name"] = name;
  String s = "event: mark\ndata: "; serializeJson(d, s); s += "\n\n";
  for (auto& c : sse) if (c.connected() && c.print(s) != s.length()) c.stop();
}

void webStreamSample() {
  bool any = false;
  for (auto& c : sse) if (c.connected()) { any = true; break; }
  if (!any) return;
  JsonDocument d;
  d["t"] = (uint32_t)time(nullptr);
  channelsToJson(d["ch"].to<JsonArray>());
  String s = "event: data\ndata: "; serializeJson(d, s); s += "\n\n";
  for (auto& c : sse) if (c.connected() && c.print(s) != s.length()) c.stop();
}

static void sseLoop() {
  if (millis() - sseLastPing < 15000) return;
  sseLastPing = millis();
  for (auto& c : sse) if (c.connected() && c.print(": ping\n\n") == 0) c.stop();
}

// /api/v1/history?ch=<id>  -> un canale
// /api/v1/history          -> tutti i canali dello storico, per i grafici affiancati
static void hHistory() {
  int one = server.hasArg("ch") ? histIndexOf(server.arg("ch").c_str()) : -2;
  if (one == -1) { server.send(404, "application/json", "{\"error\":\"channel\"}"); return; }
  static float pts[HIST_POINTS];
  uint32_t last = 0;
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  ChunkPrint cp;
  auto arr = [&](int h) {
    histGet(h, pts, last);
    cp.print('[');
    for (int i = 0; i < HIST_POINTS; i++) {
      if (i) cp.print(',');
      if (isnan(pts[i])) cp.print("null"); else cp.print(pts[i], 3);
    }
    cp.print(']');
  };
  if (one >= 0) {
    histGet(one, pts, last);
    cp.printf("{\"bucket\":%d,\"last\":%lu,\"pts\":", HIST_BUCKET, (unsigned long)last);
    arr(one);
    cp.print('}');
  } else {
    int n = histChannelCount();
    if (n) histGet(0, pts, last);
    cp.printf("{\"bucket\":%d,\"last\":%lu,\"ch\":[", HIST_BUCKET, (unsigned long)last);
    for (int h = 0; h < n; h++) {
      if (h) cp.print(',');
      cp.printf("{\"id\":\"%s\",\"pts\":", histChannelId(h));
      arr(h);
      cp.print('}');
    }
    cp.print("]");
    // eventi segnati nelle ultime 24 h: [[epoch,"nome"],...]
    static EvMark ev[EV_RING];
    int ne = eventsRecent(ev, EV_RING, (last - (HIST_POINTS - 1)) * HIST_BUCKET);
    cp.print(",\"ev\":[");
    for (int k = 0; k < ne; k++) {
      if (k) cp.print(',');
      String nm = ev[k].name; nm.replace("\\", " "); nm.replace("\"", "'");
      cp.printf("[%lu,\"%s\"]", (unsigned long)ev[k].t, nm.c_str());
    }
    cp.print("]}");
  }
  cp.flush();
  server.sendContent("");
}

static void hLogCsv() {
  bool old = server.arg("f") == "old";
  bool excel = server.hasArg("x");
  if (server.hasArg("since")) {     // sincronizzazione delle app: solo i dati nuovi
    if (!LittleFS.exists(old ? LOG_OLD : LOG_FILE)) { server.send(404, "text/plain", "no log"); return; }
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/csv", "");
    ChunkPrint cp;
    logStreamSince(cp, old, strtoul(server.arg("since").c_str(), nullptr, 10));
    cp.flush();
    server.sendContent("");
    return;
  }
  if (!LittleFS.exists(old ? LOG_OLD : LOG_FILE)) { server.send(404, "text/plain", "no log"); return; }
  String fn = String("attachment; filename=\"") + cfg.name + (old ? "_archive" : "") + (excel ? "_excel" : "") + ".csv\"";
  server.sendHeader("Content-Disposition", fn);
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv", "");
  ChunkPrint cp;
  logStream(cp, old, excel);
  cp.flush();
  server.sendContent("");
}

static void hLogClear() { if (!requireAuth()) return; logClear(); logBegin(); server.send(200, "application/json", "{\"ok\":true}"); }

static void hConfigGet() {
  if (!requireAuth()) return;
  JsonDocument d; configToJson(d, false);
  sendJson(d);
}

static void hConfigPost() {
  if (!requireAuth()) return;
  JsonDocument in;
  if (!parseBody(in)) { server.send(400, "application/json", "{\"error\":\"json\"}"); return; }
  bool rb = configFromJson(in.as<JsonVariantConst>());
  bool ok = configSave();
  if (!in["ch"].isNull() || !in["sensors"].isNull()) { sensorsBuild(); logBegin(); }
  displayApply();
  uiBegin();
  JsonDocument d; d["ok"] = ok; d["reboot"] = rb;
  sendJson(d);
}

static void hConfigExport() {
  if (!requireAuth()) return;
  // password e chiavi solo con la password di amministrazione, mai con il token di un'app
  if (server.hasArg("secrets") && !isAdmin()) { server.send(403, "application/json", "{\"error\":\"admin password required\"}"); return; }
  JsonDocument d; configToJson(d, server.hasArg("secrets"));
  d["_product"] = PRODUCT_NAME; d["_fw"] = FW_VERSION;
  String s; serializeJsonPretty(d, s);
  server.sendHeader("Content-Disposition", String("attachment; filename=\"") + cfg.name + "_config.json\"");
  server.send(200, "application/json", s);
}

static void hSemsTest() {
  if (!requireAuth()) return;
  JsonDocument in; parseBody(in);
  char m[96], fp[8];
  bool ok = semsTestLogin(in["account"] | "", in["pass"] | "", m, sizeof(m), fp, sizeof(fp));
  struct timeval tv; gettimeofday(&tv, nullptr);
  JsonDocument d; d["ok"] = ok; d["msg"] = m; d["fp"] = fp;
  d["dev_ms"] = (double)tv.tv_sec * 1000.0 + tv.tv_usec / 1000;
  sendJson(d);
}

static void hScan() {
  if (!requireAuth()) return;
  Detected det[24];
  int n = sensorsDetect(det, 24);
  JsonDocument d;
  JsonArray a = d["found"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = a.add<JsonObject>();
    o["addr"] = det[i].addr;
    if (det[i].model[0]) { o["model"] = det[i].model; const DriverInfo* di = driverByModel(det[i].model); if (di) o["desc"] = di->desc; }
    else o["model"] = nullptr;
  }
  sendJson(d);
}

static void hLangGet() {
  File f = LittleFS.open("/lang.json", "r");
  if (!f) { server.send(200, "application/json", "{\"lang\":\"en\"}"); return; }
  server.streamFile(f, "application/json");
  f.close();
}

static void hLangPost() {
  if (!requireAuth()) return;
  JsonDocument in;
  if (!parseBody(in)) { server.send(400, "application/json", "{\"error\":\"json\"}"); return; }
  bool ok = i18nInstall(in.as<JsonVariantConst>());
  uiBegin();
  server.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

static void hLangDelete() { if (!requireAuth()) return; i18nRemove(); uiBegin(); server.send(200, "application/json", "{\"ok\":true}"); }

static void hTime() {
  uint32_t e = strtoul(server.arg("e").c_str(), nullptr, 10);
  netSetTime(e, "browser");
  server.send(200, "application/json", "{\"ok\":true}");
}

static void hLogin() {
  if (!requireAuth()) return;
  server.send(200, "application/json", "{\"ok\":true}");
}

static void hReboot() { if (!requireAuth()) return; server.send(200, "application/json", "{\"ok\":true}"); scheduleReboot(); }

static void hTheme() { JsonDocument d; themeToJson(d.to<JsonObject>()); sendJson(d); }

static void hLogo() {
  server.sendHeader("Cache-Control", "no-cache");
  if (LittleFS.exists("/logo.svg")) { File f = LittleFS.open("/logo.svg", "r"); server.streamFile(f, "image/svg+xml"); f.close(); return; }
  if (LittleFS.exists("/logo.png")) { File f = LittleFS.open("/logo.png", "r"); server.streamFile(f, "image/png"); f.close(); return; }
  server.send(200, "image/svg+xml", logoSvg(themePalette()));
}

// logo personalizzato: SVG o PNG, al massimo 32 KB, nella memoria del log
static File upFile; static bool upOk = false; static size_t upSize = 0; static String upPath;
static void hLogoUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    String fn = up.filename; fn.toLowerCase();
    bool svg = fn.endsWith(".svg"), png = fn.endsWith(".png");
    upOk = server.authenticate("admin", adminPass) && (svg || png);
    upSize = 0;
    if (upOk) {
      LittleFS.remove("/logo.svg"); LittleFS.remove("/logo.png");
      upPath = svg ? "/logo.svg" : "/logo.png";
      upFile = LittleFS.open(upPath, "w");
      upOk = (bool)upFile;
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!upOk || !upFile) return;
    upSize += up.currentSize;
    if (upSize > LOGO_MAX) { upOk = false; upFile.close(); LittleFS.remove(upPath); return; }
    upFile.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (upFile) upFile.close();
  }
}
static void hLogoDone() {
  if (!upOk) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"svg/png, max 32 KB, admin\"}"); return; }
  server.send(200, "application/json", String("{\"ok\":true,\"bytes\":") + upSize + "}");
}
// aggiornamento firmware: POST multipart con il file -ota.bin
static bool otaOk = false; static String otaErr; static size_t otaSize = 0;
static uint8_t otaHead[96]; static size_t otaHeadN = 0; static bool otaStarted = false;
static void hOtaUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaOk = server.authenticate("admin", adminPass); otaErr = otaOk ? "" : "admin password required";
    otaSize = 0; otaHeadN = 0; otaStarted = false;
    if (otaOk) displayOtaProgress(0);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!otaOk) return;
    const uint8_t* b = up.buf; size_t n = up.currentSize;
    if (!otaStarted) {
      // servono i primi 80 byte per controllare l'intestazione
      size_t k = min(n, sizeof(otaHead) - otaHeadN);
      memcpy(otaHead + otaHeadN, b, k); otaHeadN += k; b += k; n -= k;
      if (otaHeadN < sizeof(otaHead) && n == 0) return;
      if (!otaUploadStart(otaHead, otaHeadN, otaErr)) { otaOk = false; return; }
      otaStarted = true;
      if (!otaUploadWrite(otaHead, otaHeadN)) { otaOk = false; otaErr = "write error"; return; }
      otaSize += otaHeadN;
    }
    if (n && !otaUploadWrite(b, n)) { otaOk = false; otaErr = "write error"; displayOtaProgress(-1); return; }
    otaSize += n;
    size_t tot = server.clientContentLength();
    if (tot > 0) displayOtaProgress((int)min<size_t>(99, otaSize * 100 / tot));
  } else if (up.status == UPLOAD_FILE_END) {
    if (!otaOk) return;
    if (!otaStarted && otaHeadN) {           // file piu' corto del buffer di controllo
      if (!otaUploadStart(otaHead, otaHeadN, otaErr) || !otaUploadWrite(otaHead, otaHeadN)) { otaOk = false; return; }
      otaStarted = true; otaSize = otaHeadN;
    }
    if (!otaUploadEnd(otaErr)) otaOk = false;
    displayOtaProgress(otaOk ? 100 : -1);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    otaUploadAbort(); otaOk = false; otaErr = "upload aborted";
    displayOtaProgress(-1);
  }
}
static void hOtaDone() {
  JsonDocument d;
  d["ok"] = otaOk;
  if (otaOk) { d["version"] = otaNewVersion(); d["bytes"] = otaSize; scheduleReboot(); }
  else { d["error"] = otaErr.length() ? otaErr : String("no file"); otaUploadAbort(); }
  sendJson(d, otaOk ? 200 : 400);
}

static void hLogoDelete() {
  if (!requireAuth()) return;
  LittleFS.remove("/logo.svg"); LittleFS.remove("/logo.png");
  server.send(200, "application/json", "{\"ok\":true}");
}
static void hSensorPower() {
  if (!requireAuth()) return;
  bool ok = sensorsPowerCycleNow();
  server.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"no power pin\"}");
}

static void hTouchCal() {
  if (!requireAuth()) return;
  requestTouchCal = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

static void hRoot() {
  server.sendHeader("Content-Encoding", "identity");
  server.send_P(200, "text/html", WEB_UI);
}

void webBegin() {
  server.on("/", HTTP_GET, hRoot);
  server.on("/api/v1/state", HTTP_GET, hState);
  server.on("/api/v1/hw", HTTP_GET, hHw);
  server.on("/api/v1/info", HTTP_GET, hInfo);
  server.on("/api/v1/pair", HTTP_POST, hPair);
  server.on("/api/v1/apps", HTTP_GET, hTokens);
  server.on("/api/v1/apps/revoke", HTTP_POST, hTokenRevoke);
  server.on("/api/v1/stream", HTTP_GET, hStream);
  server.on("/api/v1/events", HTTP_GET, hEvents);
  server.on("/api/v1/events/mark", HTTP_POST, hEventMark);
  server.on("/api/v1/beep", HTTP_POST, hBeepTest);
  server.on("/api/v1/history", HTTP_GET, hHistory);
  server.on("/api/v1/log.csv", HTTP_GET, hLogCsv);
  server.on("/api/v1/log/clear", HTTP_POST, hLogClear);
  server.on("/api/v1/config", HTTP_GET, hConfigGet);
  server.on("/api/v1/config", HTTP_POST, hConfigPost);
  server.on("/api/v1/config/export", HTTP_GET, hConfigExport);
  server.on("/api/v1/scan", HTTP_POST, hScan);
  server.on("/api/v1/sems/test", HTTP_POST, hSemsTest);
  server.on("/api/v1/lang", HTTP_GET, hLangGet);
  server.on("/api/v1/lang", HTTP_POST, hLangPost);
  server.on("/api/v1/lang", HTTP_DELETE, hLangDelete);
  server.on("/api/v1/time", HTTP_POST, hTime);
  server.on("/api/v1/login", HTTP_POST, hLogin);
  server.on("/api/v1/reboot", HTTP_POST, hReboot);
  server.on("/api/v1/theme", HTTP_GET, hTheme);
  server.on("/logo", HTTP_GET, hLogo);
  server.on("/api/v1/logo", HTTP_POST, hLogoDone, hLogoUpload);
  server.on("/api/v1/logo", HTTP_DELETE, hLogoDelete);
  server.on("/api/v1/ota", HTTP_POST, hOtaDone, hOtaUpload);
  server.on("/api/v1/touch/calibrate", HTTP_POST, hTouchCal);
  server.on("/api/v1/sensors/power", HTTP_POST, hSensorPower);
  // captive portal: qualunque altro indirizzo porta alla pagina principale
  server.onNotFound([]() {
    if (netIsAP()) { server.sendHeader("Location", "http://192.168.4.1/"); server.send(302, "text/plain", ""); }
    else server.send(404, "text/plain", "not found");
  });
  server.begin();
  tokensBegin();
}

void webLoop() {
  server.handleClient();
  sseLoop();
  if (pendingReboot && millis() > rebootAt) ESP.restart();
}
