// Driver dei sensori I2C, scritti direttamente sui registri (nessuna libreria esterna):
// meno dipendenze e pieno controllo su timeout e recupero dai blocchi.
#include "sensors.h"
#include "i2cbus.h"
#include "sems.h"
#include "config.h"

// ---------------------------------------------------------------- SHT3x
static const ChannelDef TH_CH[] = { {"t", "Temperature", "C", 1}, {"rh", "Humidity", "%", 1} };

class DrvSHT3x : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override { i2cCmd16(addr, 0x30A2); delay(2); i2cCmd16(addr, 0x3041); return true; }  // reset, clear status
  bool read(float* o) override {
    if (!i2cCmd16(addr, 0x2400)) return false;      // single shot, high repeatability, no clock stretching
    delay(16);
    uint8_t b[6];
    if (!i2cRead(addr, b, 6)) return false;
    if (crc8Sensirion(b, 2) != b[2] || crc8Sensirion(b + 3, 2) != b[5]) return false;
    o[0] = -45.0f + 175.0f * ((b[0] << 8) | b[1]) / 65535.0f;
    o[1] = 100.0f * ((b[3] << 8) | b[4]) / 65535.0f;
    return true;
  }
  uint8_t nChannels() const override { return 2; }
  const ChannelDef& channel(uint8_t i) const override { return TH_CH[i]; }
};
static bool probeSHT3x(uint8_t a) {
  uint8_t s[3];
  if (!i2cCmd16(a, 0xF32D)) return false;           // read status
  delay(1);
  return i2cRead(a, s, 3) && crc8Sensirion(s, 2) == s[2];
}

// ---------------------------------------------------------------- SHT4x
class DrvSHT4x : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override { uint8_t c = 0x94; i2cWrite(addr, &c, 1); delay(2); return true; }   // soft reset
  bool read(float* o) override {
    uint8_t c = 0xFD, b[6];                         // high precision, no heater
    if (!i2cWrite(addr, &c, 1)) return false;
    delay(10);
    if (!i2cRead(addr, b, 6)) return false;
    if (crc8Sensirion(b, 2) != b[2] || crc8Sensirion(b + 3, 2) != b[5]) return false;
    o[0] = -45.0f + 175.0f * ((b[0] << 8) | b[1]) / 65535.0f;
    o[1] = constrain(-6.0f + 125.0f * ((b[3] << 8) | b[4]) / 65535.0f, 0.0f, 100.0f);
    return true;
  }
  uint8_t nChannels() const override { return 2; }
  const ChannelDef& channel(uint8_t i) const override { return TH_CH[i]; }
};
static bool probeSHT4x(uint8_t a) {
  uint8_t c = 0x89, b[6];                           // read serial number
  if (!i2cWrite(a, &c, 1)) return false;
  delay(2);
  return i2cRead(a, b, 6) && crc8Sensirion(b, 2) == b[2] && crc8Sensirion(b + 3, 2) == b[5];
}

// ---------------------------------------------------------------- AHT20
class DrvAHT20 : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override {
    uint8_t st;
    if (!i2cRead(addr, &st, 1)) return false;
    if (!(st & 0x08)) { uint8_t init[3] = { 0xBE, 0x08, 0x00 }; i2cWrite(addr, init, 3); delay(10); }
    return true;
  }
  bool read(float* o) override {
    uint8_t trig[3] = { 0xAC, 0x33, 0x00 }, b[6];
    if (!i2cWrite(addr, trig, 3)) return false;
    delay(80);
    if (!i2cRead(addr, b, 6) || (b[0] & 0x80)) return false;    // busy
    uint32_t rh = ((uint32_t)b[1] << 12) | ((uint32_t)b[2] << 4) | (b[3] >> 4);
    uint32_t t  = (((uint32_t)b[3] & 0x0F) << 16) | ((uint32_t)b[4] << 8) | b[5];
    o[0] = t * 200.0f / 1048576.0f - 50.0f;
    o[1] = rh * 100.0f / 1048576.0f;
    return true;
  }
  uint8_t nChannels() const override { return 2; }
  const ChannelDef& channel(uint8_t i) const override { return TH_CH[i]; }
};
static bool probeAHT20(uint8_t a) { uint8_t st; return i2cRead(a, &st, 1) && st != 0xFF; }

// ---------------------------------------------------------------- BH1750
static const ChannelDef LUX_CH[] = { {"lux", "Light", "lx", 0} };
class DrvBH1750 : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override { uint8_t c = 0x01; if (!i2cWrite(addr, &c, 1)) return false; c = 0x10; return i2cWrite(addr, &c, 1); }
  bool read(float* o) override {
    uint8_t b[2];
    if (!i2cRead(addr, b, 2)) return false;
    o[0] = ((b[0] << 8) | b[1]) / 1.2f;
    return true;
  }
  uint8_t nChannels() const override { return 1; }
  const ChannelDef& channel(uint8_t) const override { return LUX_CH[0]; }
};
static bool probeBH1750(uint8_t a) { uint8_t c = 0x01; return i2cWrite(a, &c, 1); }   // power on

// ---------------------------------------------------------------- VEML7700
class DrvVEML7700 : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override { return i2cWriteReg16LE(0x00, 0x0000); }   // gain x1, IT 100 ms, acceso
  bool read(float* o) override {
    uint8_t reg = 0x04, b[2];
    if (!i2cWriteRead(addr, &reg, 1, b, 2)) return false;
    uint16_t raw = b[0] | (b[1] << 8);
    float lux = raw * 0.0576f;
    // correzione di non linearita' consigliata da Vishay per valori alti
    if (lux > 1000) lux = 6.0135e-13f * powf(lux, 4) - 9.3924e-9f * powf(lux, 3) + 8.1488e-5f * lux * lux + 1.0023f * lux;
    o[0] = lux;
    return true;
  }
  uint8_t nChannels() const override { return 1; }
  const ChannelDef& channel(uint8_t) const override { return LUX_CH[0]; }
private:
  bool i2cWriteReg16LE(uint8_t reg, uint16_t v) { uint8_t b[3] = { reg, (uint8_t)v, (uint8_t)(v >> 8) }; return i2cWrite(addr, b, 3); }
};
static bool probeVEML7700(uint8_t a) { uint8_t reg = 0x04, b[2]; return i2cWriteRead(a, &reg, 1, b, 2); }

// ---------------------------------------------------------------- MCP9600 / MCP9601
static const ChannelDef TC_CH[] = { {"tc", "Thermocouple", "C", 1}, {"cj", "Cold junction", "C", 1} };
class DrvMCP9600 : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override {
    uint8_t sc[2] = { 0x05, 0x00 };        // termocoppia tipo K, filtro 0
    uint8_t dc[2] = { 0x06, 0x00 };        // risoluzione massima, modo normale
    return i2cWrite(addr, sc, 2) && i2cWrite(addr, dc, 2);
  }
  bool read(float* o) override {
    uint16_t th, tc;
    if (!i2cReadReg16(addr, 0x00, th) || !i2cReadReg16(addr, 0x02, tc)) return false;
    o[0] = (int16_t)th * 0.0625f;
    o[1] = (int16_t)tc * 0.0625f;
    return true;
  }
  uint8_t nChannels() const override { return 2; }
  const ChannelDef& channel(uint8_t i) const override { return TC_CH[i]; }
};
static bool probeMCP9600(uint8_t a) {
  uint16_t id;
  if (!i2cReadReg16(a, 0x20, id)) return false;
  uint8_t hi = id >> 8;
  return hi == 0x40 || hi == 0x41;
}

// ---------------------------------------------------------------- INA219
static const ChannelDef INA_CH[] = { {"v", "Voltage", "V", 3}, {"i", "Current", "A", 3} };
class DrvINA219 : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  float shunt_ohm = 0.1f;                  // valore tipico dei moduli; tarabile via cal_g del canale corrente
  bool begin() override { return i2cWriteReg16(addr, 0x00, 0x399F); }   // configurazione di default (32 V, 320 mV, continuo)
  bool read(float* o) override {
    uint16_t sh, bus;
    if (!i2cReadReg16(addr, 0x01, sh) || !i2cReadReg16(addr, 0x02, bus)) return false;
    o[0] = (bus >> 3) * 0.004f;
    o[1] = ((int16_t)sh * 10e-6f) / shunt_ohm;
    return true;
  }
  uint8_t nChannels() const override { return 2; }
  const ChannelDef& channel(uint8_t i) const override { return INA_CH[i]; }
};
static bool probeINA219(uint8_t a) {
  uint16_t c;
  // al reset vale 0x399F; il driver lo lascia invariato, cosi' il riconoscimento funziona anche dopo un riavvio a caldo
  return i2cReadReg16(a, 0x00, c) && c == 0x399F;
}

// ---------------------------------------------------------------- ADS1115
static const ChannelDef ADC_CH[] = { {"a0", "Analog 0", "V", 4}, {"a1", "Analog 1", "V", 4}, {"a2", "Analog 2", "V", 4}, {"a3", "Analog 3", "V", 4} };
class DrvADS1115 : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override { return true; }
  bool read(float* o) override {
    for (uint8_t ch = 0; ch < 4; ch++) {
      // single-shot, AINx vs GND, FSR +-4.096 V, 128 SPS, comparatore disattivato
      uint16_t cfgw = 0x8000 | ((0x4 + ch) << 12) | (0x1 << 9) | (0x1 << 8) | (0x4 << 5) | 0x3;
      if (!i2cWriteReg16(addr, 0x01, cfgw)) return false;
      delay(9);
      uint16_t raw;
      if (!i2cReadReg16(addr, 0x00, raw)) return false;
      o[ch] = (int16_t)raw * 4.096f / 32768.0f;
    }
    return true;
  }
  uint8_t nChannels() const override { return 4; }
  const ChannelDef& channel(uint8_t i) const override { return ADC_CH[i]; }
};
static bool probeADS1115(uint8_t a) {
  uint16_t c;
  // registro di configurazione al reset: 0x8583 (o 0x0583 durante una conversione)
  return i2cReadReg16(a, 0x01, c) && (c & 0x7FFF) == 0x0583;
}

// ---------------------------------------------------------------- registro
template <class D> static SensorDriver* mk(uint8_t a) { return new D(a); }

static const uint8_t A_SHT3X[] = { 0x44, 0x45 };
static const uint8_t A_SHT4X[] = { 0x44, 0x45, 0x46 };
static const uint8_t A_AHT20[] = { 0x38 };
static const uint8_t A_BH1750[] = { 0x23, 0x5C };
static const uint8_t A_VEML[] = { 0x10 };
static const uint8_t A_MCP9600[] = { 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67 };
static const uint8_t A_INA219[] = { 0x40, 0x41, 0x44, 0x45 };
static const uint8_t A_ADS[] = { 0x48, 0x49, 0x4A, 0x4B };

// L'ordine conta: a parita' di indirizzo vince il primo che risponde correttamente.
// ---------------------------------------------------------------- GoodWe SEMS+ (rete)
// I valori arrivano dal task SEMS (core 0); qui si leggono solo dalla memoria, senza bloccare.
static const ChannelDef SEMS_CHS[] = {
  {"pv", "PV power", "W", 0}, {"load", "House load", "W", 0}, {"grid", "Grid (+ export)", "W", 0},
  {"bat", "Battery (+ disch.)", "W", 0}, {"soc", "Battery charge", "%", 0},
  {"eprod", "PV today", "kWh", 2}, {"econs", "Load today", "kWh", 2}, {"eimp", "Import today", "kWh", 2},
  {"eexp", "Export today", "kWh", 2}, {"indep", "Independence today", "%", 1},
};
class DrvSems : public SensorDriver {
public:
  using SensorDriver::SensorDriver;
  bool begin() override { return true; }
  bool read(float* o) override {
    uint32_t fa, sa;
    if (!semsGet(addr, o, fa, sa)) return false;   // addr = indice dell'impianto
    // dato vecchio: dopo 3 intervalli (almeno 5 min) non si registra piu' come attuale
    uint32_t fmax = max<uint32_t>(3UL * cfg.sems.poll_s, 300), smax = max<uint32_t>(3UL * cfg.sems.stats_s, 900);
    if (fa > fmax) return false;
    if (sa > smax) for (int i = SEMS_E_PROD; i < SEMS_NCH; i++) o[i] = NAN;
    return true;
  }
  uint8_t nChannels() const override { return SEMS_NCH; }
  const ChannelDef& channel(uint8_t i) const override { return SEMS_CHS[i]; }
};
static bool probeNone(uint8_t) { return false; }
const DriverInfo SEMS_INFO = { "SEMS", "GoodWe SEMS+ solar plant (cloud, read-only)", K_NET, nullptr, 0, probeNone, mk<DrvSems> };

const DriverInfo DRIVERS[] = {
  { "SHT3x",    "Sensirion SHT30/31/35 temperature & humidity", K_TH,    A_SHT3X,   2, probeSHT3x,    mk<DrvSHT3x> },
  { "SHT4x",    "Sensirion SHT40/41/45 temperature & humidity", K_TH,    A_SHT4X,   3, probeSHT4x,    mk<DrvSHT4x> },
  { "AHT20",    "Aosong AHT20 temperature & humidity",          K_TH,    A_AHT20,   1, probeAHT20,    mk<DrvAHT20> },
  { "MCP9600",  "Microchip MCP9600/9601 thermocouple (type K)", K_TC,    A_MCP9600, 8, probeMCP9600,  mk<DrvMCP9600> },
  { "INA219",   "TI INA219 voltage & current",                  K_POWER, A_INA219,  4, probeINA219,   mk<DrvINA219> },
  { "ADS1115",  "TI ADS1115 4-channel 16-bit ADC",              K_ADC,   A_ADS,     4, probeADS1115,  mk<DrvADS1115> },
  { "BH1750",   "Rohm BH1750 light",                            K_LIGHT, A_BH1750,  2, probeBH1750,   mk<DrvBH1750> },
  { "VEML7700", "Vishay VEML7700 light",                        K_LIGHT, A_VEML,    1, probeVEML7700, mk<DrvVEML7700> },
};
const uint8_t N_DRIVERS = sizeof(DRIVERS) / sizeof(DRIVERS[0]);

const DriverInfo* driverByModel(const char* model) {
  for (uint8_t i = 0; i < N_DRIVERS; i++) if (!strcmp(DRIVERS[i].model, model)) return &DRIVERS[i];
  if (!strcmp(model, SEMS_INFO.model)) return &SEMS_INFO;
  return nullptr;
}
