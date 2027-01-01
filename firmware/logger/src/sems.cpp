#include "sems.h"
#include "config.h"

#if SENSORIUM_SEMS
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
static float vals[SEMS_MAX_PLANTS][SEMS_NCH];
static uint32_t flowMs[SEMS_MAX_PLANTS], statsMs[SEMS_MAX_PLANTS];
static char status[SEMS_MAX_PLANTS][96];
static char refreshTime[SEMS_MAX_PLANTS][24];
static char accStatus[96] = "off";            // stato dell'account (login)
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
static int curPlant = -1;                     // impianto della chiamata in corso (-1 = account)
static void setStatus(const char* s) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  if (curPlant < 0) { strlcpy(accStatus, s, sizeof(accStatus)); for (int i = 0; i < SEMS_MAX_PLANTS; i++) strlcpy(status[i], s, sizeof(status[i])); }
  else strlcpy(status[curPlant], s, sizeof(status[curPlant]));
  xSemaphoreGive(mtx);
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
  // HTTPClient scarta in silenzio un header "User-Agent" aggiunto a mano (manderebbe "ESP32HTTPClient",
  // che SEMS+ rifiuta con il codice 100004): va impostato cosi'
  http.setUserAgent(SEMS_UA);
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

// descrive una risposta rifiutata: codice HTTP, codice e messaggio del portale (qualunque sia il campo)
static void describeReply(char* out, size_t n, const char* what, int http, JsonDocument& d) {
  String c = d["code"].is<const char*>() ? String((const char*)d["code"]) : (d["code"].isNull() ? String("") : String(d["code"].as<long>()));
  const char* m = d["msg"] | (d["message"] | (d["desc"] | (d["error"] | "")));
  if (http < 0) snprintf(out, n, "%s: network error (%d)", what, http);
  else snprintf(out, n, "%s: HTTP %d%s%s%s%s", what, http, c.length() ? ", code " : "", c.c_str(), m[0] ? ", " : "", m);
}

static String loginBody(const char* account, const char* pwd) {
  JsonDocument body;
  body["account"] = account; body["pwd"] = pwd;
  body["agreement"] = 1; body["isChinese"] = false; body["isLocal"] = false;
  String b; serializeJson(body, b);
  return b;
}

// U0216 = troppi login falliti: il portale blocca l'account per ~10 minuti. Ogni tentativo durante il blocco
// lo prolunga, quindi si aspetta 15 minuti prima di riprovare (anche "Prova" azzera l'attesa se va a buon fine)
#define SEMS_LOCK_CODE "U0216"
#define SEMS_LOCK_MS   (15UL * 60000UL)
static volatile bool lockedOut = false;       // l'ultimo login e' stato rifiutato per troppi tentativi
static volatile bool clearHold = false;       // "Prova" riuscito: riprendere subito
static bool lockReply(JsonDocument& d) { const char* c = d["code"] | ""; return !strcmp(c, SEMS_LOCK_CODE); }

static bool login() {
  if (!cfg.sems.account[0] || !cfg.sems.pwd[0]) { setStatus("account or password missing"); return false; }
  JsonDocument d;
  int code = request("POST", SEMS_LOGIN, loginBody(cfg.sems.account, cfg.sems.pwd), true, d);
  logins++;
  if (code != 200 || !codeOk(d["code"]) || d["data"].isNull()) {
    char m[96]; describeReply(m, sizeof(m), "login refused", code, d);
    lockedOut = code == 200 && lockReply(d);
    setStatus(m);
    xSemaphoreTake(mtx, portMAX_DELAY); strlcpy(accStatus, m, sizeof(accStatus)); xSemaphoreGive(mtx);
    return false;
  }
  tokenObj = ""; serializeJson(d["data"], tokenObj);   // l'oggetto data, come JSON, e' l'header Token
  uid = (const char*)(d["data"]["uid"] | "");
  tok = (const char*)(d["data"]["token"] | "");
  api = (const char*)(d["api"] | SEMS_API_DEFAULT);
  if (!api.length()) api = SEMS_API_DEFAULT;
  while (api.endsWith("/")) api.remove(api.length() - 1);
  xSemaphoreTake(mtx, portMAX_DELAY); strlcpy(accStatus, "logged in", sizeof(accStatus)); xSemaphoreGive(mtx);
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
    char m[96]; describeReply(m, sizeof(m), "request failed", code, d);
    setStatus(m);
    return CALL_FAIL;
  }
  return CALL_FAIL;
}

static float num(JsonVariantConst v) { return v.is<float>() || v.is<int>() ? v.as<float>() : (v.is<const char*>() ? atof(v.as<const char*>()) : NAN); }

static CallRes fetchFlow(int p) {
  JsonDocument d;
  CallRes r = call("GET", String("/sems-plant/api/stations/flow?stationId=") + cfg.sems.plants[p].id, "", d);
  if (r != CALL_OK) return r;
  JsonVariantConst x = d["data"];                  // solo il primo livello: "flows" contiene un altro pSystem
  float pv = num(x["pSystem"]), grid = num(x["pGrid"]), load = num(x["pConsum"]), bat = num(x["pBat"]), soc = num(x["soc"]);
  if (isnan(pv) && isnan(load)) { setStatus("no data for this station"); return CALL_FAIL; }
  xSemaphoreTake(mtx, portMAX_DELAY);
  float* v = vals[p];
  v[SEMS_PV] = pv * 1000; v[SEMS_LOAD] = load * 1000; v[SEMS_GRID] = grid * 1000;
  v[SEMS_BAT] = bat * 1000; v[SEMS_SOC] = soc;
  strlcpy(refreshTime[p], x["refreshTime"] | "", sizeof(refreshTime[p]));
  flowMs[p] = millis();
  xSemaphoreGive(mtx);
  return CALL_OK;
}

static CallRes fetchToday(int p) {
  time_t now = time(nullptr); struct tm t; localtime_r(&now, &t);
  char day[12]; strftime(day, sizeof(day), "%Y-%m-%d", &t);
  JsonDocument b;
  b["stationId"] = cfg.sems.plants[p].id;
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
  float* v = vals[p];
  v[SEMS_E_PROD] = prod; v[SEMS_E_CONS] = cons; v[SEMS_E_IMP] = imp; v[SEMS_E_EXP] = exp;
  v[SEMS_INDEP] = isnan(indep) ? NAN : constrain(indep, 0.0f, 100.0f);
  statsMs[p] = millis();
  xSemaphoreGive(mtx);
  return CALL_OK;
}

// un solo login per l'account, gli impianti interrogati uno dopo l'altro
static void semsTask(void*) {
  uint32_t nextFlow[SEMS_MAX_PLANTS] = {0}, nextStats[SEMS_MAX_PLANTS] = {0}, backoff[SEMS_MAX_PLANTS] = {0};
  uint32_t holdUntil = 0;                       // pausa per tutto l'account (troppe richieste)
  String lastKey;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    String key = String(cfg.sems.account) + "|" + cfg.sems.pwd;
    for (int i = 0; i < cfg.sems.nPlants; i++) key += String("|") + cfg.sems.plants[i].id;
    if (key != lastKey) {
      lastKey = key; tokenObj = ""; holdUntil = 0;
      for (int i = 0; i < SEMS_MAX_PLANTS; i++) { nextFlow[i] = nextStats[i] = 0; backoff[i] = 0; }
    }
    curPlant = -1;
    if (!cfg.sems.nPlants) { setStatus("no plant configured"); continue; }
    if (WiFi.status() != WL_CONNECTED) { setStatus("waiting for Wi-Fi"); continue; }
    if (time(nullptr) < 1700000000) { setStatus("waiting for the clock (NTP)"); continue; }   // la firma usa l'ora
    if (clearHold) { clearHold = false; holdUntil = 0; for (int i = 0; i < SEMS_MAX_PLANTS; i++) { nextFlow[i] = nextStats[i] = 0; backoff[i] = 0; } }
    if ((int32_t)(millis() - holdUntil) < 0) continue;
    for (int p = 0; p < cfg.sems.nPlants; p++) {
      curPlant = p;
      if ((int32_t)(millis() - nextFlow[p]) >= 0) {
        CallRes r = fetchFlow(p);
        if (r == CALL_OK) {
          backoff[p] = 0;
          char m[64]; snprintf(m, sizeof(m), "ok, data of %s", refreshTime[p]); setStatus(m);
          nextFlow[p] = millis() + max<uint32_t>(cfg.sems.poll_s, 20) * 1000UL;
        } else {
          failures++;
          if (r == CALL_RATE) { holdUntil = millis() + 300000UL; break; }
          backoff[p] = backoff[p] ? min<uint32_t>(backoff[p] * 2, 300) : 30;
          nextFlow[p] = nextStats[p] = millis() + backoff[p] * 1000UL;
          if (!tokenObj.length()) {             // login fallito: inutile provare gli altri impianti
            if (lockedOut) {                    // account bloccato per troppi tentativi: 15 minuti di pausa
              lockedOut = false;
              holdUntil = millis() + SEMS_LOCK_MS;
              char m[96]; time_t at = time(nullptr) + SEMS_LOCK_MS / 1000; struct tm tt; localtime_r(&at, &tt);
              snprintf(m, sizeof(m), "account locked (too many failed logins, %s): next try at %02d:%02d", SEMS_LOCK_CODE, tt.tm_hour, tt.tm_min);
              setStatus(m);
              xSemaphoreTake(mtx, portMAX_DELAY); strlcpy(accStatus, m, sizeof(accStatus)); xSemaphoreGive(mtx);
            }
            break;
          }
          continue;
        }
      }
      if ((int32_t)(millis() - nextStats[p]) >= 0) {
        CallRes r = fetchToday(p);
        if (r == CALL_OK) nextStats[p] = millis() + max<uint32_t>(cfg.sems.stats_s, 120) * 1000UL;
        else if (r == CALL_RATE) { failures++; holdUntil = millis() + 300000UL; break; }
        else { failures++; nextStats[p] = millis() + 60000UL; }
      }
    }
  }
}

void semsBegin() {
  if (!mtx) mtx = xSemaphoreCreateMutex();
  for (int p = 0; p < SEMS_MAX_PLANTS; p++) {
    for (int i = 0; i < SEMS_NCH; i++) vals[p][i] = NAN;
    flowMs[p] = statsMs[p] = 0; status[p][0] = 0; refreshTime[p][0] = 0;
  }
  // il task parte solo se SEMS e' attivo (accenderlo o spegnerlo richiede un riavvio): risparmia RAM
  if (cfg.sems.on && !task) xTaskCreatePinnedToCore(semsTask, "sems", 16384, nullptr, 1, &task, 0);
}

bool semsGet(uint8_t p, float* out, uint32_t& flowAgeS, uint32_t& statsAgeS) {
  if (!mtx || p >= SEMS_MAX_PLANTS) return false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  for (int i = 0; i < SEMS_NCH; i++) out[i] = vals[p][i];
  uint32_t now = millis();
  flowAgeS = flowMs[p] ? (now - flowMs[p]) / 1000 : UINT32_MAX;
  statsAgeS = statsMs[p] ? (now - statsMs[p]) / 1000 : UINT32_MAX;
  bool ok = flowMs[p] != 0;
  xSemaphoreGive(mtx);
  return ok;
}

void semsToJson(JsonObject o) {
  o["available"] = true;
  o["on"] = cfg.sems.on;
  o["max_plants"] = SEMS_MAX_PLANTS;
  if (!mtx) return;
  xSemaphoreTake(mtx, portMAX_DELAY);
  o["status"] = accStatus;
  JsonArray a = o["plants"].to<JsonArray>();
  for (int p = 0; p < cfg.sems.nPlants; p++) {
    JsonObject x = a.add<JsonObject>();
    x["name"] = cfg.sems.plants[p].name;
    x["status"] = status[p];
    x["refresh"] = refreshTime[p];
    x["flow_age_s"] = flowMs[p] ? (long)((millis() - flowMs[p]) / 1000) : -1;
    x["stats_age_s"] = statsMs[p] ? (long)((millis() - statsMs[p]) / 1000) : -1;
  }
  xSemaphoreGive(mtx);
  o["logins"] = logins; o["requests"] = requests; o["failures"] = failures;
}

// prova di login dalla pagina web: non tocca la sessione del task (che, se sostituita, rifa' il login da solo)
bool semsTestLogin(const char* account, const char* password, char* out, size_t n, char* fp, size_t fpn) {
  char pwd[48];
  if (password && password[0]) semsPasswordToPwd(password, pwd, sizeof(pwd));
  else strlcpy(pwd, cfg.sems.pwd, sizeof(pwd));
  // impronta per la diagnosi: prime 6 cifre dell'MD5 della password (non basta a ricostruirla)
  if (fpn) {
    fp[0] = 0;
    size_t ol = 0; uint8_t dec[40];
    if (pwd[0] && mbedtls_base64_decode(dec, sizeof(dec) - 1, &ol, (const uint8_t*)pwd, strlen(pwd)) == 0 && ol >= 6) {
      dec[6] = 0; strlcpy(fp, (const char*)dec, fpn);
    }
  }
  const char* acc = (account && account[0]) ? account : cfg.sems.account;
  if (!acc[0] || !pwd[0]) { strlcpy(out, "account or password missing", n); return false; }
  if (time(nullptr) < 1700000000) { strlcpy(out, "the clock is not set yet (NTP)", n); return false; }
  JsonDocument d;
  int code = request("POST", SEMS_LOGIN, loginBody(acc, pwd), true, d);
  if (code == 200 && codeOk(d["code"]) && !d["data"].isNull()) { strlcpy(out, "login OK", n); clearHold = true; return true; }
  describeReply(out, n, "login refused", code, d);
  if (code == 200 && lockReply(d)) strlcat(out, " (account locked: wait 15 min)", n);
  return false;
}

void semsPlantStatus(uint8_t p, char* out, size_t n) {
  out[0] = 0;
  if (!mtx || p >= SEMS_MAX_PLANTS) return;
  xSemaphoreTake(mtx, portMAX_DELAY);
  strlcpy(out, status[p][0] ? status[p] : accStatus, n);
  xSemaphoreGive(mtx);
}

#else   // ---------------------------------------------------- variante senza fonti di rete

void semsBegin() {}
bool semsGet(uint8_t, float*, uint32_t&, uint32_t&) { return false; }
void semsToJson(JsonObject o) { o["available"] = false; }
void semsPasswordToPwd(const char*, char* out, size_t outLen) { if (outLen) out[0] = 0; }
bool semsTestLogin(const char*, const char*, char* out, size_t n, char* fp, size_t fpn) { strlcpy(out, "not available in this firmware", n); if (fpn) fp[0] = 0; return false; }
void semsPlantStatus(uint8_t, char* out, size_t n) { if (n) out[0] = 0; }

#endif
