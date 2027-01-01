#pragma once
#define WIFI_EXTRA 3
#define EV_MAX 5
#include <Arduino.h>
#include <ArduinoJson.h>
#include "theme.h"
#include "features.h"

#define MAX_SENSORS   12
#define MAX_CHANNELS  64

struct SensorCfg { char model[12]; uint8_t addr; };

struct ChannelCfg {               // personalizzazioni per canale, indicizzate per id
  char id[24];
  char name[24];                  // vuoto = nome predefinito del driver
  float cal_g = 1, cal_o = 0;     // valore = grezzo * cal_g + cal_o
  float wl = NAN, wh = NAN;       // soglie di attenzione (NaN = disattivata)
  float al = NAN, ah = NAN;       // soglie di allarme
  bool log = true;
};

struct Config {
  int  v = 1;
  char name[32] = "";
  char lang[8] = "en";
  // rete
  char ssid[33] = "", pass[65] = "";
  // reti Wi-Fi aggiuntive: si sceglie la piu' forte tra principale e queste (l'IP statico vale solo per la principale)
  struct { char ssid[33]; char pass[65]; } wnet[WIFI_EXTRA] = {};
  uint8_t nWnet = 0;
  bool ap_only = false;
  bool st_ip = false;
  char ip[16] = "", gw[16] = "", mask[16] = "", dns[16] = "";
  char ntp[48] = "pool.ntp.org";
  char tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";
  // scheda (profilo pin) e risultati del collaudo guidato
  char board[12] = "cyd28";
  bool qr_open = false;           // QR del tasto BOOT con la password di amministrazione ("laboratorio"); false = "campo"
  uint8_t led_ok = 7;             // colori del LED RGB visti al collaudo: bit0 rosso, bit1 verde, bit2 blu
  bool ldr_ok = true;             // false: sensore di luce assente o non funzionante
  // bus I2C
  bool i2c_swap = false;
  uint16_t i2c_khz = 50;
  int8_t   pwr_pin = -1;          // GPIO che alimenta i sensori (-1 = non usato)
  bool     pwr_high = true;       // true: sensori accesi con il pin alto
  uint16_t pwr_off_ms = 1000;     // durata dello spegnimento
  // watchdog generale (spento di default): riavvia se non arrivano dati o se il WiFi resta giu'
  struct { bool on = false; uint16_t data_min = 10, wifi_min = 0; } wd;
  // GoodWe SEMS+ (fonte di rete, solo lettura). pwd = base64(md5 esadecimale della password):
  // la password in chiaro non viene mai salvata.
  // Un account (es. installatore) e fino a SEMS_MAX_PLANTS impianti.
  struct SemsPlant { char id[40]; char name[16]; };
  struct { bool on = false; char account[64] = ""; char pwd[48] = "";
           SemsPlant plants[SEMS_MAX_PLANTS]; uint8_t nPlants = 0;
           uint16_t poll_s = 60, stats_s = 300; } sems;
  // campionamento
  uint16_t sample_s = 2;
  uint16_t log_s = 60;
  // display
  struct { char ctrl[10] = "auto"; uint8_t inv = 0, bgr = 0, rot = 1, page_s = 8, bright = 200, layout = 0; bool verified = false;
           // inattivita': dopo idle_min minuti senza tocchi si spegne (idle_mode 0) o scende a idle_bright (idle_mode 1)
           uint8_t idle_min = 0, idle_mode = 0, idle_bright = 20;
           bool wake_alarm = true;          // si riaccende da solo (e mostra il canale) su attenzione/allarme
           // notte: luminosita' ridotta tra night_from e night_to (ore locali)
           bool night_on = false; uint8_t night_from = 22, night_to = 7, night_bright = 30;
           bool status_rot = true;          // la pagina di stato entra nel giro automatico
         } disp;
  // layout: 0 = values + chart, 1 = 2 charts per page, 2 = 3 charts per page, 3 = classic (values pages, then one chart per page),
  //         4 = big value (one channel per page)
  // eventi segnati: fino a EV_MAX nomi; un GPIO per evento (segna direttamente); area di tocco sullo schermo
  struct { char names[EV_MAX][20] = {}; int8_t gpio[EV_MAX] = { -1, -1, -1, -1, -1 }; bool area = true; } ev;
  // bip di allarme dall'altoparlante
  struct { bool on = false; uint8_t vol = 50; } beep;
  struct { int16_t x0 = 0, x1 = 4095, y0 = 0, y1 = 4095; bool swap = false, ok = false; uint8_t rot = 1; } touch;
  // tema colori: id di un tema predefinito oppure "custom" (usa pal)
  char theme[12] = "prezioso";
  Palette pal = { { 0x151513, 0x201F1B, 0x302D27, 0xE9E1CF, 0xA39A86, 0xC9A96A, 0xE7D3A0, 0xB8924F, 0xC9A96A } };
  // sensori e canali
  SensorCfg sensors[MAX_SENSORS]; uint8_t nSensors = 0;
  bool sensors_auto = true;       // se true, ad ogni avvio rileva i sensori
  ChannelCfg ch[MAX_CHANNELS]; uint8_t nCh = 0;
  bool setup_done = false;
};

extern Config cfg;
extern char adminPass[16];
extern char apPass[16];           // password della rete propria (AP): solo accesso alla rete, non all'amministrazione
void configNewAdminPassword();     // nuova password di amministrazione casuale (dalla seriale)
extern char deviceId[8];          // ultime 4 cifre esadecimali del MAC, es. "A1B2" (nome della rete)
extern char deviceUid[13];        // MAC completo, 12 cifre esadecimali: identifica il dispositivo (app)

void configBegin();               // monta LittleFS, carica config, genera password
bool configSave();
void configToJson(JsonDocument& doc, bool secrets);
// unisce i campi presenti nel JSON nella configurazione; ritorna true se serve un riavvio
bool configFromJson(JsonVariantConst j);
ChannelCfg* chCfg(const char* id, bool create);
void configFactoryReset();
