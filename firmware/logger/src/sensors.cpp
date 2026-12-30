#include "sensors.h"
#include "i2cbus.h"
#include "sems.h"

Sensor  sensors[MAX_SENSORS];
uint8_t nSensorsRt = 0;
Channel channels[MAX_CHANNELS];
uint8_t nChannels = 0;

// canali calcolati aggiunti dopo quelli del driver
static const ChannelDef CALC_TD   = { "td", "Dew point", "C", 1 };
static const ChannelDef CALC_AH   = { "ah", "Abs. humidity", "g/m3", 1 };
static const ChannelDef CALC_P    = { "p", "Power", "W", 3 };
static const ChannelDef CALC_E    = { "e", "Energy", "Wh", 3 };

static double energyWh[MAX_SENSORS];
uint32_t sensorsLastGoodMs = 0;
static uint32_t lastPowerCycleMs = 0;

const char* sensorStateName(SensorState s) { return s == SS_OK ? "ok" : s == SS_ERROR ? "error" : s == SS_WAIT ? "wait" : "missing"; }
uint8_t nSensorsI2c = 0;
static uint32_t lastSampleMs = 0;

float dewPoint(float t, float rh) {
  if (isnan(t) || isnan(rh) || rh <= 0) return NAN;
  float g = logf(rh / 100.0f) + 17.62f * t / (243.12f + t);
  return 243.12f * g / (17.62f - g);
}

static float absHumidity(float t, float rh) {
  if (isnan(t) || isnan(rh)) return NAN;
  return 6.112f * expf(17.67f * t / (t + 243.5f)) * rh * 2.1674f / (273.15f + t);
}

int sensorsDetect(Detected* out, int max) {
  uint8_t found[64];
  int nf = i2cScan(found, 64), n = 0;
  for (int k = 0; k < nf && n < max; k++) {
    Detected& d = out[n++];
    d.addr = found[k]; d.model[0] = 0;
    for (uint8_t i = 0; i < N_DRIVERS && !d.model[0]; i++) {
      const DriverInfo& di = DRIVERS[i];
      for (uint8_t j = 0; j < di.nAddrs; j++) {
        if (di.addrs[j] == found[k] && di.probe(found[k])) { strlcpy(d.model, di.model, sizeof(d.model)); break; }
      }
    }
  }
  return n;
}

static int countModel(const char* model) {
  int c = 0;
  for (int i = 0; i < cfg.nSensors; i++) if (!strcmp(cfg.sensors[i].model, model)) c++;
  return c;
}

static void addChannel(int s, const ChannelDef& d) {
  if (nChannels >= MAX_CHANNELS) return;
  Sensor& se = sensors[s];
  Channel& c = channels[nChannels++];
  snprintf(c.id, sizeof(c.id), "%s_%02x_%s", se.info->model, se.addr, d.suffix);
  for (char* p = c.id; *p; p++) *p = tolower(*p);
  c.cc = chCfg(c.id, true);
  if (c.cc && c.cc->name[0]) strlcpy(c.name, c.cc->name, sizeof(c.name));
  else if (se.info->kind == K_NET && cfg.sems.nPlants > 1) {
    // piu' impianti: nome dell'impianto (o "Plant N") davanti al nome del canale
    const char* pn = cfg.sems.plants[se.addr].name;
    char pfx[16]; if (pn[0]) strlcpy(pfx, pn, sizeof(pfx)); else snprintf(pfx, sizeof(pfx), "Plant %d", se.addr + 1);
    snprintf(c.name, sizeof(c.name), "%s %s", pfx, d.name);
  }
  else if (countModel(se.info->model) > 1) snprintf(c.name, sizeof(c.name), "%s %02X", d.name, se.addr);
  else strlcpy(c.name, d.name, sizeof(c.name));
  strlcpy(c.unit, d.unit, sizeof(c.unit));
  c.decimals = d.decimals;
  c.sensor = s;
  c.value = NAN; c.valid = false; c.state = ST_NA;
  se.nCh++;
}

void sensorsBuild() {
  for (int i = 0; i < nSensorsRt; i++) delete sensors[i].drv;
  nSensorsRt = 0; nChannels = 0;
  for (int i = 0; i < cfg.nSensors && nSensorsRt < MAX_SENSORS; i++) {
    const DriverInfo* di = driverByModel(cfg.sensors[i].model);
    if (!di) continue;
    Sensor& s = sensors[nSensorsRt];
    s.info = di; s.addr = cfg.sensors[i].addr;
    s.drv = di->create(s.addr);
    s.ok = s.drv->begin();
    s.failStreak = 0; s.errors = 0; s.reads = 0; s.recoveries = 0; s.lastOkMs = millis();
    s.state = s.ok ? SS_OK : (i2cPresent(s.addr) ? SS_ERROR : SS_MISSING);
    s.firstCh = nChannels; s.nCh = 0;
    energyWh[nSensorsRt] = 0;
    for (uint8_t k = 0; k < s.drv->nChannels(); k++) addChannel(nSensorsRt, s.drv->channel(k));
    if (di->kind == K_TH) { addChannel(nSensorsRt, CALC_TD); addChannel(nSensorsRt, CALC_AH); }
    if (di->kind == K_POWER) { addChannel(nSensorsRt, CALC_P); addChannel(nSensorsRt, CALC_E); }
    nSensorsRt++;
  }
  nSensorsI2c = nSensorsRt;
#if SENSORIUM_SEMS
  // fonte di rete GoodWe SEMS+: un "sensore" per impianto, addr = indice dell'impianto
  for (int p = 0; cfg.sems.on && p < cfg.sems.nPlants && nSensorsRt < MAX_SENSORS; p++) {
    Sensor& s = sensors[nSensorsRt];
    s.info = &SEMS_INFO; s.addr = p;
    s.drv = SEMS_INFO.create(p);
    s.ok = s.drv->begin();
    s.failStreak = 0; s.errors = 0; s.reads = 0; s.recoveries = 0; s.lastOkMs = millis();
    s.state = SS_WAIT;                           // finche' non arriva il primo dato
    s.firstCh = nChannels; s.nCh = 0;
    energyWh[nSensorsRt] = 0;
    for (uint8_t k = 0; k < s.drv->nChannels(); k++) addChannel(nSensorsRt, s.drv->channel(k));
    nSensorsRt++;
  }
#endif
}

static ChState evalState(Channel& c) {
  if (!c.valid) return ST_NA;
  ChannelCfg* cc = c.cc;
  if (!cc) return ST_OK;
  if ((!isnan(cc->al) && c.value < cc->al) || (!isnan(cc->ah) && c.value > cc->ah)) return ST_ALARM;
  if ((!isnan(cc->wl) && c.value < cc->wl) || (!isnan(cc->wh) && c.value > cc->wh)) return ST_WARN;
  return ST_OK;
}

void sensorsSample() {
  uint32_t now = millis();
  float dtH = lastSampleMs ? (now - lastSampleMs) / 3600000.0f : 0;
  lastSampleMs = now;
  bool recovered = false, needPower = false;
  // bus bloccato a riposo (una linea tenuta bassa): sblocco prima di leggere
  if (nSensorsRt && i2cBusStuck()) { i2cRecover(); recovered = true; }
  for (int s = 0; s < nSensorsRt; s++) {
    Sensor& se = sensors[s];
    float raw[12];
    for (int k = 0; k < 12; k++) raw[k] = NAN;
    se.reads++;
    bool ok = se.drv->read(raw);
    if (!ok && se.info->kind == K_NET) {
      // fonte di rete: nessun recupero del bus, il task di rete gestisce i tentativi.
      // Senza dati ancora arrivati e' "in attesa", non un errore (il motivo e' nello stato della fonte)
      se.ok = false; se.state = SS_WAIT;
    } else if (!ok) {
      se.errors++;
      se.failStreak++;
      // presenza: il sensore risponde al suo indirizzo? (distingue "dati errati" da "sparito o bloccato")
      se.state = i2cPresent(se.addr) ? SS_ERROR : SS_MISSING;
      if (se.failStreak == 3 || se.failStreak == 6) {
        // primo e secondo tentativo: sblocca il bus (una volta per ciclo) e reinizializza il driver
        if (!recovered) { i2cRecover(); recovered = true; }
        se.drv->begin();
        se.recoveries++;
      } else if (se.failStreak >= 9) {
        // non basta: se c'e' un pin di alimentazione, spegni e riaccendi i sensori (al massimo ogni 60 s)
        needPower = true;
        se.failStreak = 0;
      }
      se.ok = false;
    } else {
      se.ok = true; se.failStreak = 0; se.state = SS_OK; se.lastOkMs = millis();
      if (se.info->kind != K_NET) sensorsLastGoodMs = millis();
    }

    uint8_t nd = se.drv->nChannels();
    for (uint8_t k = 0; k < se.nCh; k++) {
      Channel& c = channels[se.firstCh + k];
      if (k < nd) {
        c.valid = ok && !isnan(raw[k]);
        c.value = c.valid ? raw[k] * (c.cc ? c.cc->cal_g : 1) + (c.cc ? c.cc->cal_o : 0) : NAN;
      }
    }
    // canali calcolati, sui valori gia' calibrati
    Channel* base = &channels[se.firstCh];
    if (se.info->kind == K_TH && se.nCh >= 4) {
      base[2].value = dewPoint(base[0].value, base[1].value);
      base[3].value = absHumidity(base[0].value, base[1].value);
      base[2].valid = base[3].valid = ok;
    }
    if (se.info->kind == K_POWER && se.nCh >= 4) {
      base[2].value = base[0].value * base[1].value;
      base[2].valid = ok;
      if (ok) energyWh[s] += base[2].value * dtH;
      base[3].value = energyWh[s]; base[3].valid = true;
    }
    for (uint8_t k = 0; k < se.nCh; k++) {
      Channel& c = base[k];
      if (k >= nd && c.valid && c.cc) c.value = c.value * c.cc->cal_g + c.cc->cal_o;
      c.state = evalState(c);
    }
  }
  if (needPower && millis() - lastPowerCycleMs > 60000 && i2cPowerCycle()) {
    lastPowerCycleMs = millis();
    for (int s = 0; s < nSensorsRt; s++) sensors[s].drv->begin();
  }
}

bool sensorsPowerCycleNow() {
  if (!i2cPowerCycle()) return false;
  lastPowerCycleMs = millis();
  for (int s = 0; s < nSensorsRt; s++) { sensors[s].drv->begin(); sensors[s].failStreak = 0; }
  return true;
}

void sensorsToJson(JsonArray arr, bool withValues) {
  for (int s = 0; s < nSensorsRt; s++) {
    JsonObject o = arr.add<JsonObject>();
    o["model"] = sensors[s].info->model;
    o["addr"] = sensors[s].addr;
    o["ok"] = sensors[s].ok;
    o["state"] = sensorStateName(sensors[s].state);
    o["errors"] = sensors[s].errors;
    o["reads"] = sensors[s].reads;
    o["recoveries"] = sensors[s].recoveries;
    if (sensors[s].info->kind == K_NET) {
      o["net"] = true;
      char st[96]; semsPlantStatus(sensors[s].addr, st, sizeof(st));
      if (st[0]) o["detail"] = st;
    }
    if (withValues) {
      JsonArray ch = o["ch"].to<JsonArray>();
      for (int k = 0; k < sensors[s].nCh; k++) ch.add(channels[sensors[s].firstCh + k].id);
    }
  }
}

void channelsToJson(JsonArray arr) {
  for (int i = 0; i < nChannels; i++) {
    Channel& c = channels[i];
    JsonObject o = arr.add<JsonObject>();
    o["id"] = c.id; o["name"] = c.name; o["unit"] = c.unit; o["dec"] = c.decimals;
    if (c.valid) o["v"] = serialized(String(c.value, (unsigned int)c.decimals)); else o["v"] = nullptr;
    o["st"] = (int)c.state;
    o["ss"] = sensorStateName(sensors[c.sensor].state);
    o["log"] = c.cc ? c.cc->log : true;
  }
}

String channelsSignature() {
  String s;
  for (int i = 0; i < nChannels; i++) if (!channels[i].cc || channels[i].cc->log) { s += channels[i].id; s += '='; s += channels[i].name; s += ';'; }
  return s;
}
