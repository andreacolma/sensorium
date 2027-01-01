/*
  Sensorium - data logger multi-sensore I2C per ESP32 "Cheap Yellow Display"
  (c) Andrea Colma - Apache License 2.0 - vedi LICENSE e NOTICE

  Scheda:   ESP32 Dev Module (CYD 2.8" ESP32-2432S028R)
  Core:     esp32 by Espressif >= 3.3.0
  Librerie: LovyanGFX, ArduinoJson 7
  Partizioni: partitions.csv in questa cartella (usato automaticamente)

  Il codice vero e' in src/. Questo file fa solo da direttore d'orchestra.
*/
#include "src/version.h"
#include "src/board.h"
#include "src/config.h"
#include "src/i18n.h"
#include "src/i2cbus.h"
#include "src/sensors.h"
#include "src/datalog.h"
#include "src/display.h"
#include "src/netmgr.h"
#include "src/web.h"
#include "src/serialproto.h"
#include "src/watchdog.h"
#include "src/ota.h"
#include "src/sems.h"
#include "src/events.h"
#include <esp_task_wdt.h>

static uint32_t lastSample = 0;
static time_t lastSec = 0;

void setup() {
  Serial.setRxBufferSize(8192);           // il collaudo guidato puo' inviare file di lingua di qualche KB
  Serial.begin(115200);
  delay(50);
  Serial.printf("\n%s %s\n", PRODUCT_NAME, FW_VERSION);
  otaBootCheck();                         // firmware appena aggiornato: conta gli avvii, torna indietro se non parte

  configBegin();                          // prima la configurazione: sceglie il profilo della scheda
  boardBegin();
  i2cPowerInit();                         // alimentazione dei sensori, se affidata a un GPIO
  wdBegin();
  i18nBegin();
  displayBegin();
  displaySplash();
  uint32_t splashAt = millis();
  i2cBegin();

  // sensori: rilevamento automatico se non ne sono configurati (o se richiesto)
  if (cfg.nSensors == 0 && cfg.sensors_auto) {
    Detected det[24];
    int n = sensorsDetect(det, 24);
    for (int i = 0; i < n && cfg.nSensors < MAX_SENSORS; i++) {
      if (!det[i].model[0]) continue;
      strlcpy(cfg.sensors[cfg.nSensors].model, det[i].model, sizeof(cfg.sensors[0].model));
      cfg.sensors[cfg.nSensors].addr = det[i].addr;
      cfg.nSensors++;
    }
    if (cfg.nSensors) configSave();
  }
  sensorsBuild();
  logBegin();

  netBegin();

  semsBegin();                            // GoodWe SEMS+, solo se attivo
  webBegin();
  eventsBegin();
  while (millis() - splashAt < 1500) delay(20);    // il logo resta visibile almeno 1,5 s
  uiBegin();

  // password mostrata anche sulla seriale, per chi usa la scheda senza display
  if (!cfg.setup_done) Serial.printf("[setup] AP %s  password %s\n", netApName(), adminPass);
  protoBegin();
  enableLoopWDT();
}

void loop() {
  protoLoop();
  netLoop();
  webLoop();
  eventsLoop();
  boardLoop();

  uint32_t ms = millis();
  if (ms - lastSample >= cfg.sample_s * 1000UL) {
    lastSample = ms;
    sensorsSample();
    logAccumulate();
    protoOnSample();
    uiNotifyData();
    webStreamSample();
  }
  time_t now = time(nullptr);
  if (now != lastSec) {
    lastSec = now;
    logTick(now);
    if (now % HIST_BUCKET == 0) uiNotifyGraph();
  }
  uiLoop();
  wdLoop();
  otaLoop();

  // tasto BOOT: 1,5-5 s e rilascio = schermata di accesso con i QR (con la schermata aperta, ogni pressione
  // passa al QR successivo); tenuto 6 s = calibrazione del touch (anche dalla pagina web)
  static uint32_t bootDown = 0;
  static bool bootLong = false;
  if (digitalRead(board->boot_btn) == LOW) {
    if (!bootDown) bootDown = ms;
    if (!bootLong && ms - bootDown > 6000) { bootLong = true; requestTouchCal = true; }
  } else {
    if (bootDown && !bootLong) {
      uint32_t held = ms - bootDown;
      if (held >= 1500 && held <= 5000) uiBootPress(true);
      else if (held > 40 && held < 1500) uiBootPress(false);
    }
    bootDown = 0; bootLong = false;
  }
  if (requestTouchCal) { requestTouchCal = false; touchCalibrateOnDevice(); }
  delay(2);
}
