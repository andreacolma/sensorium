#include "sems.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <mbedtls/md.h>
#include <mbedtls/base64.h>

#define SEMS_LOGIN "https://semsplus.goodwe.com/web/sems/sems-user/api/v1/auth/cross-login"
#define SEMS_API_DEFAULT "https://eu-gateway.semsportal.com/web/sems"
#define SEMS_UA "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0.0.0 Safari/537.36"
#define SEMS_MAX_BODY 24576

static SemaphoreHandle_t mtx = nullptr;
static TaskHandle_t task = nullptr;
static float vals[SEMS_NCH];
static uint32_t flowMs = 0, statsMs = 0;
static char status[64] = "off";
static char refreshTime[24] = "";
static uint32_t logins = 0, requests = 0, failures = 0;

// sessione (solo nel task)
static String tokenObj, uid, tok, api;

// ---------------------------------------------------------------- crittografia
static void hexOf(const uint8_t* b, size_t n, char* out) {
  static const char* H = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) { out[2 * i] = H[b[i] >> 4]; out[2 * i + 1] = H[b[i] & 15]; }
  out[2 * n] = 0;
}
static bool digestHex(mbedtls_md_type_t t, const String& in, char* out) {
  const mbedtls_md_info_t* mi = mbedtls_md_info_from_type(t);
  if (!mi) return false;
  uint8_t d[32];
  if (mbedtls_md(mi, (const uint8_t*)in.c_str(), in.length(), d) != 0) return false;
  hexOf(d, mbedtls_md_get_size(mi), out);
  return true;
}
static String b64(const String& in) {
  size_t olen = 0;
  size_t cap = 4 * ((in.length() + 2) / 3) + 1;
  std::unique_ptr<uint8_t[]> buf(new uint8_t[cap]);
  if (mbedtls_base64_encode(buf.get(), cap, &olen, (const uint8_t*)in.c_str(), in.length()) != 0) return "";
  return String((const char*)buf.get(), olen);
}

void semsPasswordToPwd(const char* password, char* out, size_t outLen) {
  char h[65];
  if (!digestHex(MBEDTLS_MD_MD5, String(password), h)) { if (outLen) out[0] = 0; return; }
  strlcpy(out, b64(String(h)).c_str(), outLen);
}

// X-Signature = base64( sha256_hex(ms@uid@token) + "@" + ms )
static String signature(const String& u, const String& t) {
  struct timeval tv; gettimeofday(&tv, nullptr);
  uint64_t ms = (uint64_t)tv.tv_sec * 1000ULL + tv.tv_usec / 1000;
  char mss[24]; snprintf(mss, sizeof(mss), "%llu", (unsigned long long)ms);
  char h[65];
  digestHex(MBEDTLS_MD_SHA256, String(mss) + "@" + u + "@" + t, h);
  return b64(String(h) + "@" + mss);
}

// ---------------------------------------------------------------- HTTP
static void setStatus(const char* s) {
  xSemaphoreTake(mtx, portMAX_DELAY); strlcpy(status, s, sizeof(status)); xSemaphoreGive(mtx);
}

// esegue una richiesta e mette il corpo in doc. Ritorna il codice HTTP (o <0 per errori di rete).
static int request(const char* method, const String& url, const String& body, bool login, JsonDocument& doc) {
  WiFiClientSecure client;
  client.setInsecure();                        // scelta documentata: nessun certificato CA in firmware
  client.setTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(15000);
  if (!http.begin(client, url)) return -1;
  http.addHeader("Accept", "application/json, text/plain, */*");
  http.addHeader("User-Agent", SEMS_UA);
  if (body.length() || login) http.addHeader("Content-Type", "application/json");
  if (login) {
    http.addHeader("Origin", "https://semsplus.goodwe.com");
    http.addHeader("Referer", "https://semsplus.goodwe.com/");
    http.addHeader("Token", "{\"uid\":\"\",\"timestamp\":0,\"token\":\"\",\"client\":\"semsPlusWeb\",\"version\":\"\",\"language\":\"en\"}");
    http.addHeader("X-Signature", signature("", ""));
  } else {
    http.addHeader("Token", tokenObj);
    http.addHeader("X-Signature", signature(uid, tok));
  }
  requests++;
  int code = !strcmp(method, "POST") ? http.POST(body) : http.GET();
  if (code > 0) {
    int len = http.getSize();
    if (len > SEMS_MAX_BODY) { http.end(); return -2; }
    String s = http.getString();
    doc.clear();
    if (deserializeJson(doc, s)) { http.end(); return code == 200 ? -3 : code; }
  }
  http.end();
  return code;
}

static bool codeOk(JsonVariantConst c) {
  if (c.is<int>()) return c.as<int>() == 0;
  const char* s = c | "";
  return !strcmp(s, "0") || !strcmp(s, "00000");
}
static bool sessionExpired(int http, JsonDocument& d) {
  const char* c = d["code"] | "";
  return http == 401 || !strcmp(c, "C0602");
}
static bool rateLimited(int http, JsonDocument& d) {
  const char* c = d["code"] | "";
  return http == 429 || !strcmp(c, "GY0429");
}

static bool login() {
  if (!cfg.sems.account[0] || !cfg.sems.pwd[0]) { setStatus("account or password missing"); return false; }
  JsonDocument body;
  body["account"] = cfg.sems.account; body["pwd"] = cfg.sems.pwd;
  body["agreement"] = 1; body["isChinese"] = false; body["isLocal"] = false;
  String b; serializeJson(body, b);
  JsonDocument d;
  int code = request("POST", SEMS_LOGIN, b, true, d);
  logins++;
  if (code != 200 || !codeOk(d["code"]) || d["data"].isNull()) {
    char m[64]; snprintf(m, sizeof(m), "login failed (%d %s)", code, (const char*)(d["msg"] | ""));
    setStatus(m);
    return false;
  }
  tokenObj = ""; serializeJson(d["data"], tokenObj);   // l'oggetto data, come JSON, e' l'header Token
  uid = (const char*)(d["data"]["uid"] | "");
  tok = (const char*)(d["data"]["token"] | "");
  api = (const char*)(d["api"] | SEMS_API_DEFAULT);
  if (!api.length()) api = SEMS_API_DEFAULT;
  while (api.endsWith("/")) api.remove(api.length() - 1);
  return true;
}

// chiamata autenticata, con un nuovo login se la sessione e' scaduta o sostituita
enum CallRes { CALL_OK, CALL_FAIL, CALL_RATE };
static CallRes call(const char* method, const String& path, const String& body, JsonDocument& d) {
  if (!tokenObj.length() && !login()) return CALL_FAIL;
  for (int attempt = 0; attempt < 2; attempt++) {
    int code = request(method, api + path, body, false, d);
    if (rateLimited(code, d)) { setStatus("too many requests, slowing down"); return CALL_RATE; }
    if (sessionExpired(code, d) && attempt == 0) { tokenObj = ""; if (!login()) return CALL_FAIL; continue; }
    if (code == 200 && codeOk(d["code"])) return CALL_OK;
    char m[64]; snprintf(m, sizeof(m), "request failed (%d %s)", code, (const char*)(d["code"] | ""));
    setStatus(m);
    return CALL_FAIL;
  }
  return CALL_FAIL;
}

static float num(JsonVariantConst v) { return v.is<float>() || v.is<int>() ? v.as<float>() : (v.is<const char*>() ? atof(v.as<const char*>()) : NAN); }

static CallRes fetchFlow() {
  JsonDocument d;
  CallRes r = call("GET", String("/sems-plant/api/stations/flow?stationId=") + cfg.sems.station, "", d);
  if (r != CALL_OK) return r;
  JsonVariantConst x = d["data"];                  // solo il primo livello: "flows" contiene un altro pSystem
  float pv = num(x["pSystem"]), grid = num(x["pGrid"]), load = num(x["pConsum"]), bat = num(x["pBat"]), soc = num(x["soc"]);
  if (isnan(pv) && isnan(load)) { setStatus("no data for this station"); return CALL_FAIL; }
  xSemaphoreTake(mtx, portMAX_DELAY);
  vals[SEMS_PV] = pv * 1000; vals[SEMS_LOAD] = load * 1000; vals[SEMS_GRID] = grid * 1000;
  vals[SEMS_BAT] = bat * 1000; vals[SEMS_SOC] = soc;
  strlcpy(refreshTime, x["refreshTime"] | "", sizeof(refreshTime));
  flowMs = millis();
  xSemaphoreGive(mtx);
  return CALL_OK;
}

static CallRes fetchToday() {
  time_t now = time(nullptr); struct tm t; localtime_r(&now, &t);
  char day[12]; strftime(day, sizeof(day), "%Y-%m-%d", &t);
  JsonDocument b;
  b["stationId"] = cfg.sems.station;
  JsonArray it = b["items"].to<JsonArray>();
  for (const char* k : { "proConsumStats", "proGridStats", "proPurchaseStats", "proSystemTotalStats" }) it.add(k);
  b["dimension"] = "day"; b["isReport"] = false;
  b["startTime"] = String(day) + " 00:00:00"; b["endTime"] = String(day) + " 23:59:59";
  String body; serializeJson(b, body);
  JsonDocument d;
  CallRes r = call("POST", "/sems-plant/api/stations/production", body, d);
  if (r != CALL_OK) return r;
  JsonVariantConst x = d["data"];
  float cons = num(x["proConsumStats"]), imp = num(x["proPurchaseStats"]), exp = num(x["proGridStats"]), prod = num(x["proSystemTotalStats"]);
  // indipendenza sui totali del periodo, mai media di percentuali
  float indep = (!isnan(cons) && !isnan(imp) && cons > 0.05f) ? 100.0f * (1.0f - imp / cons) : NAN;
  xSemaphoreTake(mtx, portMAX_DELAY);
  vals[SEMS_E_PROD] = prod; vals[SEMS_E_CONS] = cons; vals[SEMS_E_IMP] = imp; vals[SEMS_E_EXP] = exp;
  vals[SEMS_INDEP] = isnan(indep) ? NAN : constrain(indep, 0.0f, 100.0f);
  statsMs = millis();
  xSemaphoreGive(mtx);
  return CALL_OK;
}

static void semsTask(void*) {
  uint32_t nextFlow = 0, nextStats = 0, backoff = 0;
  String lastKey;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    String key = String(cfg.sems.account) + "|" + cfg.sems.pwd + "|" + cfg.sems.station;
    if (key != lastKey) { lastKey = key; tokenObj = ""; nextFlow = nextStats = 0; backoff = 0; }
    if (!cfg.sems.station[0]) { setStatus("station ID missing"); continue; }
    if (WiFi.status() != WL_CONNECTED) { setStatus("waiting for Wi-Fi"); continue; }
    if (time(nullptr) < 1700000000) { setStatus("waiting for the clock (NTP)"); continue; }   // la firma usa l'ora
    uint32_t now = millis();
    bool due = (int32_t)(now - nextFlow) >= 0 || (int32_t)(now - nextStats) >= 0;
    if (!due) continue;
    if ((int32_t)(now - nextFlow) >= 0) {
      CallRes r = fetchFlow();
      if (r == CALL_OK) {
        backoff = 0;
        char m[64]; snprintf(m, sizeof(m), "ok, data of %s", refreshTime); setStatus(m);
        nextFlow = millis() + max<uint32_t>(cfg.sems.poll_s, 20) * 1000UL;
      } else {
        failures++;
        backoff = r == CALL_RATE ? 300 : (backoff ? min<uint32_t>(backoff * 2, 300) : 30);
        nextFlow = nextStats = millis() + backoff * 1000UL;
        continue;
      }
    }
    if ((int32_t)(millis() - nextStats) >= 0) {
      CallRes r = fetchToday();
      if (r == CALL_OK) nextStats = millis() + max<uint32_t>(cfg.sems.stats_s, 120) * 1000UL;
      else { failures++; nextStats = millis() + (r == CALL_RATE ? 300000UL : 60000UL); }
    }
  }
}

void semsBegin() {
  if (!mtx) mtx = xSemaphoreCreateMutex();
  for (int i = 0; i < SEMS_NCH; i++) vals[i] = NAN;
  // il task parte solo se SEMS e' attivo (accenderlo o spegnerlo richiede un riavvio): risparmia RAM
  if (cfg.sems.on && !task) xTaskCreatePinnedToCore(semsTask, "sems", 16384, nullptr, 1, &task, 0);
}

bool semsGet(float* out, uint32_t& flowAgeS, uint32_t& statsAgeS) {
  if (!mtx) return false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  for (int i = 0; i < SEMS_NCH; i++) out[i] = vals[i];
  uint32_t now = millis();
  flowAgeS = flowMs ? (now - flowMs) / 1000 : UINT32_MAX;
  statsAgeS = statsMs ? (now - statsMs) / 1000 : UINT32_MAX;
  xSemaphoreGive(mtx);
  return flowMs != 0;
}

void semsToJson(JsonObject o) {
  o["on"] = cfg.sems.on;
  if (!mtx) return;
  xSemaphoreTake(mtx, portMAX_DELAY);
  o["status"] = status;
  o["refresh"] = refreshTime;
  o["flow_age_s"] = flowMs ? (millis() - flowMs) / 1000 : -1;
  o["stats_age_s"] = statsMs ? (millis() - statsMs) / 1000 : -1;
  xSemaphoreGive(mtx);
  o["logins"] = logins; o["requests"] = requests; o["failures"] = failures;
}
