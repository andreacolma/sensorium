#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"

// ---- Interfaccia dei driver -------------------------------------------------
struct ChannelDef { const char* suffix; const char* name; const char* unit; uint8_t decimals; };

enum SensorKind : uint8_t { K_TH, K_TC, K_LIGHT, K_POWER, K_ADC, K_NET };   // K_NET: fonte di rete, non I2C

class SensorDriver {
public:
  explicit SensorDriver(uint8_t a) : addr(a) {}
  virtual ~SensorDriver() {}
  virtual bool begin() = 0;
  virtual bool read(float* out) = 0;      // riempie nChannels() valori grezzi
  virtual uint8_t nChannels() const = 0;
  virtual const ChannelDef& channel(uint8_t i) const = 0;
  uint8_t addr;
};

struct DriverInfo {
  const char* model;          // "SHT4x"
  const char* desc;           // descrizione per l'utente
  SensorKind kind;
  const uint8_t* addrs; uint8_t nAddrs;
  bool (*probe)(uint8_t addr);
  SensorDriver* (*create)(uint8_t addr);
};

extern const DriverInfo DRIVERS[];
extern const uint8_t N_DRIVERS;
const DriverInfo* driverByModel(const char* model);
extern const DriverInfo SEMS_INFO;   // fonte di rete GoodWe SEMS+, aggiunta da sensorsBuild se attiva

// ---- Runtime ----------------------------------------------------------------
enum ChState : uint8_t { ST_OK = 0, ST_WARN = 1, ST_ALARM = 2, ST_NA = 3 };

struct Channel {
  char id[24];
  char name[24];
  char unit[8];
  uint8_t decimals;
  int8_t sensor;              // indice in sensors[]
  float value;                // calibrato
  bool valid;
  ChState state;
  ChannelCfg* cc;
};

// stato di un sensore: risponde e da' dati validi / risponde ma i dati sono errati / non risponde all'indirizzo
enum SensorState : uint8_t { SS_OK = 0, SS_ERROR = 1, SS_MISSING = 2, SS_WAIT = 3 };   // SS_WAIT: fonte di rete senza ancora dati

struct Sensor {
  const DriverInfo* info;
  SensorDriver* drv;
  uint8_t addr;
  bool ok;
  SensorState state;
  uint8_t failStreak;
  uint32_t errors, reads, recoveries;
  uint32_t lastOkMs;
  int8_t firstCh; uint8_t nCh;
};

extern uint32_t sensorsLastGoodMs;   // ultimo campione valido di un sensore I2C (per il watchdog)
extern uint8_t nSensorsI2c;          // sensori I2C (le fonti di rete non contano per il watchdog dei dati)
const char* sensorStateName(SensorState s);

extern Sensor  sensors[MAX_SENSORS];
extern uint8_t nSensorsRt;
extern Channel channels[MAX_CHANNELS];
extern uint8_t nChannels;

// rileva i sensori sul bus: riempie un array di (modello, indirizzo); include gli indirizzi sconosciuti con model=""
struct Detected { char model[12]; uint8_t addr; };
int  sensorsDetect(Detected* out, int max);
void sensorsBuild();            // crea driver e canali da cfg.sensors
void sensorsSample();           // legge tutti i sensori, applica calibrazione, soglie, canali calcolati
void sensorsToJson(JsonArray arr, bool withValues);
void channelsToJson(JsonArray arr);
String channelsSignature();
bool sensorsPowerCycleNow();    // spegnimento e riaccensione manuale (web, seriale)     // elenco degli id loggati, per capire se cambia il formato del log
float dewPoint(float t, float rh);
