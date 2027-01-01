#include "datalog.h"
#include "sensors.h"
#include "config.h"
#include <LittleFS.h>
#include "events.h"

static double accSum[MAX_CHANNELS];
static uint16_t accN[MAX_CHANNELS];
static uint32_t lastLogSlot = 0;

// storico
static char histIds[HIST_CH][24];
static int  histCh[HIST_CH];            // indice nel vettore channels, -1 se assente
static int  nHist = 0;
static float hist[HIST_CH][HIST_POINTS];
static uint32_t histLastBucket = 0;
static double hSum[HIST_CH]; static uint16_t hN[HIST_CH];
static uint32_t hCurBucket = 0;

static String header() {
  String h = "epoch,datetime";
  for (int i = 0; i < nChannels; i++) {
    if (channels[i].cc && !channels[i].cc->log) continue;
    String n = channels[i].name; n.replace(',', ' '); n.replace(';', ' '); n.replace('"', ' ');
    h += ','; h += n; h += " ["; h += channels[i].unit; h += ']';
  }
  h += ",event";                     // ultima colonna: eventi segnati (vuota nelle righe normali)
  return h;
}

// seconda riga di intestazione: gli id dei canali, allineati alle colonne ("#id" al posto di epoch).
// Serve alle app per riconoscere un canale anche se viene rinominato. Il CSV scaricato dalla pagina
// web non la contiene (la toglie logStream); la ricevono solo le app con ?since=
static String idHeader() {
  String h = "#id,";
  for (int i = 0; i < nChannels; i++) {
    if (channels[i].cc && !channels[i].cc->log) continue;
    h += ','; h += channels[i].id;
  }
  h += ",event";
  return h;
}

static void rotate() {
  LittleFS.remove(LOG_OLD);
  if (LittleFS.exists(LOG_FILE)) LittleFS.rename(LOG_FILE, LOG_OLD);
}

void logBegin() {
  String sig = channelsSignature() + "|ev1|id1";  // formato: colonna degli eventi, riga degli id
  File m = LittleFS.open("/log.meta", "r");
  String old = m ? m.readString() : "";
  if (m) m.close();
  if (old != sig) {
    if (LittleFS.exists(LOG_FILE)) rotate();
    File w = LittleFS.open("/log.meta", "w");
    if (w) { w.print(sig); w.close(); }
  }
  memset(accSum, 0, sizeof(accSum)); memset(accN, 0, sizeof(accN));
  histRebuild();
  histSeed();
}

// Ricostruisce lo storico delle ultime 24 h dal CSV, cosi' dopo un riavvio i grafici
// non ripartono da zero. Le colonne del log sono i canali loggati nello stesso ordine
// dello storico (la firma dei canali e' gia' stata verificata in logBegin).
void histSeed() {
  if (!nHist) return;
  File f = LittleFS.open(LOG_FILE, "r");
  if (!f) return;
  size_t sz = f.size();
  if (sz < 32) { f.close(); return; }
  size_t ts0 = sz > 400 ? sz - 400 : 0;
  f.seek(ts0);
  String tail = f.readString();
  tail.trim();
  int nl = tail.lastIndexOf('\n');
  String lastLine = nl >= 0 ? tail.substring(nl + 1) : tail;
  uint32_t lastEp = strtoul(lastLine.c_str(), nullptr, 10);
  if (lastEp < 1700000000UL) { f.close(); return; }
  uint32_t lastB = lastEp / HIST_BUCKET, firstB = lastB - (HIST_POINTS - 1);
  // parti da circa 24 h prima della fine (con margine), saltando la riga troncata
  size_t lineLen = lastLine.length() + 2;
  size_t need = ((size_t)HIST_POINTS * HIST_BUCKET / max<uint32_t>((uint32_t)cfg.log_s, 1u) + 4) * lineLen * 13 / 10;
  size_t start = sz > need ? sz - need : 0;
  f.seek(start);
  if (start) f.readStringUntil('\n');
  static uint8_t cnt[HIST_CH][HIST_POINTS];
  memset(cnt, 0, sizeof(cnt));
  int rows = 0;
  while (f.available()) {
    String ln = f.readStringUntil('\n');
    const char* p = ln.c_str();
    if (*p < '0' || *p > '9') continue;               // intestazione o riga vuota
    uint32_t ep = strtoul(p, nullptr, 10);
    uint32_t b = ep / HIST_BUCKET;
    if (b < firstB || b > lastB) continue;
    int idx = HIST_POINTS - 1 - (int)(lastB - b);
    p = strchr(p, ','); if (!p) continue;
    p = strchr(p + 1, ',');                          // salta epoch e data/ora
    for (int k = 0; p && k < nHist; k++) {
      p++;
      if (*p && *p != ',' && *p != '\r') {
        float v = strtof(p, nullptr);
        uint8_t& n = cnt[k][idx];
        hist[k][idx] = n ? hist[k][idx] + (v - hist[k][idx]) / (n + 1) : v;
        if (n < 255) n++;
      }
      p = strchr(p, ',');
    }
    // ultima colonna (dopo l'ultima virgola): evento segnato, vuota nelle righe normali
    {
      const char* q = strrchr(ln.c_str(), ',');
      if (q && q[1] && q[1] != '\r') {
        char nm[20]; int k = 0; q++;
        while (*q && *q != '\r' && *q != '\n' && k < 19) nm[k++] = *q++;
        nm[k] = 0;
        eventsSeed(ep, nm);
      }
    }
    rows++;
  }
  f.close();
  histLastBucket = lastB;
  Serial.printf("[log] history rebuilt from CSV: %d rows\n", rows);
}

void histRebuild() {
  nHist = 0;
  for (int i = 0; i < nChannels && nHist < HIST_CH; i++) {
    if (channels[i].cc && !channels[i].cc->log) continue;
    strlcpy(histIds[nHist], channels[i].id, sizeof(histIds[0]));
    histCh[nHist] = i;
    for (int k = 0; k < HIST_POINTS; k++) hist[nHist][k] = NAN;
    hSum[nHist] = 0; hN[nHist] = 0;
    nHist++;
  }
  histLastBucket = 0; hCurBucket = 0;
}

int histIndexOf(const char* id) { for (int h = 0; h < nHist; h++) if (!strcmp(histIds[h], id)) return h; return -1; }
int histChannelCount() { return nHist; }
const char* histChannelId(int h) { return (h >= 0 && h < nHist) ? histIds[h] : ""; }

static void histPush(uint32_t bucket) {
  // avanza il buffer circolare fino al bucket corrente, lasciando NaN dove mancano dati
  if (histLastBucket == 0) histLastBucket = bucket - 1;
  uint32_t steps = bucket - histLastBucket;
  if (steps > HIST_POINTS) steps = HIST_POINTS;
  for (uint32_t s = 0; s < steps; s++)
    for (int h = 0; h < nHist; h++) { memmove(hist[h], hist[h] + 1, sizeof(float) * (HIST_POINTS - 1)); hist[h][HIST_POINTS - 1] = NAN; }
  histLastBucket = bucket;
}

int histGet(int h, float* out, uint32_t& lastBucket) {
  if (h < 0 || h >= nHist) return 0;
  memcpy(out, hist[h], sizeof(float) * HIST_POINTS);
  // il bucket in corso, non ancora chiuso, va in fondo
  if (hN[h]) out[HIST_POINTS - 1] = hSum[h] / hN[h];
  lastBucket = histLastBucket;
  return HIST_POINTS;
}

// valore del canale h "back" intervalli da 5 min fa (0 = intervallo in corso); NaN se manca
float histAt(int h, int back) {
  if (h < 0 || h >= nHist || back < 0 || back >= HIST_POINTS) return NAN;
  if (back == 0) return hN[h] ? hSum[h] / hN[h] : hist[h][HIST_POINTS - 1];
  return hist[h][HIST_POINTS - 1 - back];
}

// minimo e massimo dall'istante "since" (epoch) a ora, dallo storico; false se non ci sono dati
bool histMinMaxSince(int h, uint32_t since, float& mn, float& mx) {
  if (h < 0 || h >= nHist || !histLastBucket) return false;
  mn = INFINITY; mx = -INFINITY;
  uint32_t b0 = since / HIST_BUCKET;
  for (int i = 0; i < HIST_POINTS; i++) {
    uint32_t b = histLastBucket - (HIST_POINTS - 1 - i);
    if (b < b0) continue;
    float v = (i == HIST_POINTS - 1 && hN[h]) ? hSum[h] / hN[h] : hist[h][i];
    if (isnan(v)) continue;
    mn = min(mn, v); mx = max(mx, v);
  }
  return mn <= mx;
}

void logAccumulate() {
  for (int i = 0; i < nChannels; i++) if (channels[i].valid) { accSum[i] += channels[i].value; accN[i]++; }
  time_t now = time(nullptr);
  if (now < 1700000000) return;
  uint32_t bucket = now / HIST_BUCKET;
  if (hCurBucket && bucket != hCurBucket) {
    histPush(hCurBucket);
    for (int h = 0; h < nHist; h++) { hist[h][HIST_POINTS - 1] = hN[h] ? hSum[h] / hN[h] : NAN; hSum[h] = 0; hN[h] = 0; }
  }
  if (bucket != hCurBucket) { histPush(bucket); hCurBucket = bucket; }
  for (int h = 0; h < nHist; h++) { Channel& c = channels[histCh[h]]; if (c.valid) { hSum[h] += c.value; hN[h]++; } }
}

void logTick(time_t now) {
  if (now < 1700000000) return;              // senza ora valida non si scrive
  uint32_t slot = now / cfg.log_s;
  if (lastLogSlot == 0) { lastLogSlot = slot; return; }
  if (slot == lastLogSlot) return;
  lastLogSlot = slot;

  // rotazione per spazio: il file corrente non supera ~45% della partizione
  File chk = LittleFS.open(LOG_FILE, "r");
  if (chk) { size_t sz = chk.size(); chk.close(); if (sz > LittleFS.totalBytes() * 45 / 100) rotate(); }

  bool isNew = !LittleFS.exists(LOG_FILE);
  File f = LittleFS.open(LOG_FILE, FILE_APPEND);
  if (!f) return;
  if (isNew) { f.println(header()); f.println(idHeader()); }
  time_t ts = (time_t)(slot - 1) * cfg.log_s;
  struct tm tmv; localtime_r(&ts, &tmv);
  char buf[32];
  snprintf(buf, sizeof(buf), "%lu,%04d-%02d-%02d %02d:%02d:%02d", (unsigned long)ts, tmv.tm_year + 1900,
           tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  f.print(buf);
  for (int i = 0; i < nChannels; i++) {
    if (channels[i].cc && !channels[i].cc->log) continue;
    f.print(',');
    if (accN[i]) f.print(accSum[i] / accN[i], channels[i].decimals + 1);
    accSum[i] = 0; accN[i] = 0;
  }
  f.println(',');
  f.close();
}

// riga immediata per un evento segnato: valori del momento e nome dell'evento nell'ultima colonna
void logEventRow(const char* name, uint32_t t) {
  if (t < 1700000000) return;
  bool isNew = !LittleFS.exists(LOG_FILE);
  File f = LittleFS.open(LOG_FILE, FILE_APPEND);
  if (!f) return;
  if (isNew) { f.println(header()); f.println(idHeader()); }
  time_t ts = t;
  struct tm tmv; localtime_r(&ts, &tmv);
  char buf[32];
  snprintf(buf, sizeof(buf), "%lu,%04d-%02d-%02d %02d:%02d:%02d", (unsigned long)ts, tmv.tm_year + 1900,
           tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  f.print(buf);
  for (int i = 0; i < nChannels; i++) {
    if (channels[i].cc && !channels[i].cc->log) continue;
    f.print(',');
    if (channels[i].valid) f.print(channels[i].value, channels[i].decimals + 1);
  }
  String n = name; n.replace(',', ' '); n.replace(';', ' '); n.replace('"', ' ');
  f.print(','); f.println(n);
  f.close();
}

void logClear() { LittleFS.remove(LOG_FILE); LittleFS.remove(LOG_OLD); }

size_t logSize() {
  File f = LittleFS.open(LOG_FILE, "r");
  size_t s = f ? f.size() : 0;
  if (f) f.close();
  return s;
}

// solo le righe dall'istante "since" (epoch) in poi, piu' le intestazioni: per la sincronizzazione delle app
bool logStreamSince(Print& out, bool old, uint32_t since) {
  File f = LittleFS.open(old ? LOG_OLD : LOG_FILE, "r");
  if (!f) return false;
  // la riga si legge a blocchi: con molti canali puo' superare il buffer. Se inviarla si decide una
  // volta sola, sul primo blocco (che contiene l'epoch o dice che e' un'intestazione)
  char line[512];
  while (f.available()) {
    size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
    line[n] = 0;
    feedLoopWDT();
    if (!n) continue;
    bool header = !isdigit((unsigned char)line[0]);
    bool send = header || strtoul(line, nullptr, 10) >= since;
    if (send) out.write((const uint8_t*)line, n);
    while (n == sizeof(line) - 1) {              // blocco pieno: la riga continua
      n = f.readBytesUntil('\n', line, sizeof(line) - 1);
      if (send && n) out.write((const uint8_t*)line, n);
    }
    if (send) out.write('\n');
  }
  f.close();
  return true;
}

bool logStream(Print& out, bool old, bool excel) {
  File f = LittleFS.open(old ? LOG_OLD : LOG_FILE, "r");
  if (!f) return false;
  // le righe di intestazione che iniziano con '#' (id dei canali) restano fuori dal CSV per l'utente:
  // sono in cima al file, quindi basta controllare le prime righe
  for (int k = 0; k < 3 && f.available(); k++) {
    size_t pos = f.position();
    String ln = f.readStringUntil('\n');
    if (ln.startsWith("#")) continue;
    if (!ln.length() || isdigit((unsigned char)ln[0])) { f.seek(pos); break; }
    if (excel) { ln.replace(',', ';'); ln.replace('.', ','); }
    out.print(ln); out.print('\n');
  }
  uint8_t b[512];
  while (f.available()) {
    size_t n = f.read(b, sizeof(b));
    feedLoopWDT();
    if (excel) for (size_t i = 0; i < n; i++) { if (b[i] == ',') b[i] = ';'; else if (b[i] == '.') b[i] = ','; }
    out.write(b, n);
  }
  f.close();
  return true;
}
