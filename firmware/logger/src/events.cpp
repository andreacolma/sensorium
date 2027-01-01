#include "events.h"
#include "datalog.h"
#include "display.h"
#include "web.h"

static EvMark ring[EV_RING];
static int ringN = 0, ringHead = 0;           // head = prossima posizione libera
static int pendIdx = -1;
static uint32_t pendSince = 0, pendT = 0;
#define EV_UNDO_MS 10000

static void ringPush(uint32_t t, const char* name) {
  ring[ringHead].t = t;
  strlcpy(ring[ringHead].name, name, sizeof(ring[0].name));
  ringHead = (ringHead + 1) % EV_RING;
  if (ringN < EV_RING) ringN++;
}

void eventsSeed(uint32_t t, const char* name) { if (name && name[0]) ringPush(t, name); }

int eventsDefined() { int n = 0; for (int k = 0; k < EV_MAX; k++) if (cfg.ev.names[k][0]) n++; return n; }
int eventsNth(int n) { for (int k = 0; k < EV_MAX; k++) if (cfg.ev.names[k][0] && n-- == 0) return k; return -1; }

static void commit(int i, uint32_t t) {
  const char* name = cfg.ev.names[i];
  logEventRow(name, t);
  ringPush(t, name);
  uiNotifyGraph();
  webStreamEvent(name, t);
}

bool eventsMark(int i, bool undoable) {
  if (i < 0 || i >= EV_MAX || !cfg.ev.names[i][0]) return false;
  uint32_t t = (uint32_t)time(nullptr);
  if (pendIdx >= 0) { commit(pendIdx, pendT); pendIdx = -1; }   // un nuovo evento conferma quello in attesa
  if (undoable) { pendIdx = i; pendSince = millis(); pendT = t; }
  else commit(i, t);
  uiEventMarked(cfg.ev.names[i], undoable);
  return true;
}

bool eventsUndo() {
  if (pendIdx < 0) return false;
  pendIdx = -1;
  return true;
}

int eventsPendingIndex() { return pendIdx; }

int eventsRecent(EvMark* out, int max, uint32_t since) {
  int n = 0;
  for (int k = 0; k < ringN && n < max; k++) {
    const EvMark& m = ring[(ringHead - ringN + k + EV_RING) % EV_RING];
    if (m.t >= since) out[n++] = m;
  }
  return n;
}

void eventsToJson(JsonObject o) {
  JsonArray nm = o["names"].to<JsonArray>();
  for (int k = 0; k < EV_MAX; k++) nm.add(cfg.ev.names[k]);
  JsonArray r = o["recent"].to<JsonArray>();
  EvMark buf[EV_RING];
  int n = eventsRecent(buf, EV_RING, 0);
  for (int k = 0; k < n; k++) { JsonArray e = r.add<JsonArray>(); e.add(buf[k].t); e.add(buf[k].name); }
  o["pending"] = pendIdx;
}

// --- pulsanti: attivi bassi (verso GND). IO35 non ha pull-up interno: serve una resistenza esterna da 10k verso 3,3 V
static uint8_t btnState[EV_MAX];
static uint32_t btnChange[EV_MAX];

void eventsBegin() {
  for (int k = 0; k < EV_MAX; k++) {
    int p = cfg.ev.gpio[k];
    if (p < 0) continue;
    pinMode(p, p >= 34 ? INPUT : INPUT_PULLUP);
    btnState[k] = HIGH; btnChange[k] = 0;
  }
}

void eventsLoop() {
  uint32_t ms = millis();
  if (pendIdx >= 0 && ms - pendSince >= EV_UNDO_MS) { commit(pendIdx, pendT); pendIdx = -1; }
  for (int k = 0; k < EV_MAX; k++) {
    int p = cfg.ev.gpio[k];
    if (p < 0) continue;
    uint8_t v = digitalRead(p);
    if (v != btnState[k] && ms - btnChange[k] > 50) {           // antirimbalzo
      btnState[k] = v; btnChange[k] = ms;
      if (v == LOW) eventsMark(k, false);                      // dal pulsante: subito, senza conferma
    }
  }
}
