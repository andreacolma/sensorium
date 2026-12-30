#include "watchdog.h"
#include "config.h"
#include "sensors.h"
#include "netmgr.h"
#include <esp_system.h>

// sopravvive al riavvio software (non allo spegnimento)
RTC_NOINIT_ATTR static uint32_t wdMagic;
RTC_NOINIT_ATTR static uint8_t wdCode;
static const char* lastReason = "";
static uint32_t bootMs = 0, lastWifiMs = 0;

static const char* codeName(uint8_t c) { return c == 1 ? "no sensor data" : c == 2 ? "wifi down" : "unknown"; }

const char* wdLastReason() { return lastReason; }

const char* resetReasonName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "watchdog (hang)";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_EXT: return "reset pin";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    default: return "other";
  }
}

void wdBegin() {
  if (esp_reset_reason() == ESP_RST_SW && wdMagic == 0x5E75) lastReason = codeName(wdCode);
  wdMagic = 0;
  bootMs = lastWifiMs = millis();
  if (lastReason[0]) Serial.printf("[wd] riavvio precedente dal watchdog: %s\n", lastReason);
}

static void reboot(uint8_t code) {
  wdMagic = 0x5E75; wdCode = code;
  Serial.printf("[wd] riavvio: %s\n", codeName(code));
  Serial.flush();
  delay(100);
  ESP.restart();
}

void wdLoop() {
  uint32_t now = millis();
  if (netConnected() || cfg.ap_only || !cfg.ssid[0]) lastWifiMs = now;
  if (!cfg.wd.on) return;
  if (nSensorsI2c > 0) {                    // le fonti di rete non si aggiustano riavviando
    uint32_t ref = sensorsLastGoodMs > bootMs ? sensorsLastGoodMs : bootMs;
    if (now - ref > cfg.wd.data_min * 60000UL) reboot(1);
  }
  if (cfg.wd.wifi_min && now - lastWifiMs > cfg.wd.wifi_min * 60000UL) reboot(2);
}
