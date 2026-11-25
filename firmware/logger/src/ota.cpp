#include "ota.h"
#include "version.h"
#include <Update.h>
#include <Preferences.h>
#include <esp_ota_ops.h>

#define OTA_TRIES 3
#define OTA_CONFIRM_MS 90000UL

static bool pending = false, rolledBack = false;
static uint8_t tries = 0;
static String rbFrom, newVer;
static bool active = false;
const char fwMarker[] __attribute__((used)) = FW_MARKER;

// ricerca del marcatore nel flusso caricato (anche a cavallo di due blocchi)
static const char MK[] = "@@SNSRM@";
static uint8_t mkPos = 0; static bool mkIn = false, mkDone = false; static String mkVal;
static void mkScan(const uint8_t* b, size_t n) {
  for (size_t i = 0; i < n && !mkDone; i++) {
    char c = (char)b[i];
    if (mkIn) {
      if (c == 0 || mkVal.length() > 60) { mkIn = false; mkVal = ""; mkPos = 0; continue; }
      mkVal += c;
      if (mkVal.endsWith("@@")) { mkVal.remove(mkVal.length() - 2); mkDone = true; }
      continue;
    }
    if (c == MK[mkPos]) { if (++mkPos == sizeof(MK) - 1) { mkIn = true; mkVal = ""; } }
    else mkPos = (c == MK[0]) ? 1 : 0;
  }
}

static void save() {
  Preferences p; p.begin("ota", false);
  p.putBool("pend", pending); p.putUChar("try", tries); p.putBool("rb", rolledBack); p.putString("from", rbFrom);
  p.end();
}

void otaBootCheck() {
  Preferences p; p.begin("ota", false);
  pending = p.getBool("pend", false); tries = p.getUChar("try", 0);
  rolledBack = p.getBool("rb", false); rbFrom = p.getString("from", "");
  p.end();
  if (!pending) return;
  tries++;
  Serial.printf("[ota] new firmware on trial, boot %u of %u\n", tries, OTA_TRIES);
  if (tries > OTA_TRIES) {
    const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
    esp_app_desc_t d;
    pending = false; tries = 0;
    if (other && esp_ota_get_partition_description(other, &d) == ESP_OK && esp_ota_set_boot_partition(other) == ESP_OK) {
      rolledBack = true; rbFrom = FW_VERSION;
      save();
      Serial.printf("[ota] rollback to %s\n", d.version);
      delay(100);
      ESP.restart();
    }
  }
  save();
}

void otaLoop() {
  if (pending && millis() > OTA_CONFIRM_MS) {
    pending = false; tries = 0; save();
    Serial.println("[ota] firmware confirmed");
  }
}

void otaToJson(JsonObject o) {
  const esp_partition_t* r = esp_ota_get_running_partition();
  o["slot"] = r ? r->label : "?";
  o["id"] = fwMarker;               // usa il marcatore, cosi' resta nel binario
  o["trial"] = pending;
  o["rolled_back"] = rolledBack;
  if (rolledBack) o["rb_from"] = rbFrom;
  o["max_kb"] = (uint32_t)(esp_ota_get_next_update_partition(nullptr) ? esp_ota_get_next_update_partition(nullptr)->size / 1024 : 0);
}

bool otaUploadStart(const uint8_t* b, size_t len, String& err) {
  newVer = "";
  if (len < 80) { err = "file too short"; return false; }
  // un file -ota.bin inizia con l'intestazione dell'immagine app (0xE9).
  // Il file "merged" dell'installer inizia con 0xFF (spazio prima del bootloader): non va bene qui.
  if (b[0] != 0xE9) { err = "not an app image: use the -ota.bin file, not the installer one"; return false; }
  uint16_t chip = b[12] | (b[13] << 8);
  if (chip != 0x0000) { err = "firmware for another chip (not ESP32)"; return false; }
  // descrittore dell'app: dopo 24 byte di intestazione e 8 del primo segmento
  mkPos = 0; mkIn = false; mkDone = false; mkVal = "";
  if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { err = Update.errorString(); return false; }
  active = true;
  Serial.println("[ota] upload started");
  return true;
}

bool otaUploadWrite(const uint8_t* buf, size_t len) {
  if (!active) return false;
  feedLoopWDT();
  mkScan(buf, len);
  if (Update.write((uint8_t*)buf, len) != len) { Update.abort(); active = false; return false; }
  return true;
}

bool otaUploadEnd(String& err) {
  if (!active) { err = "no upload"; return false; }
  active = false;
  // deve essere un firmware Sensorium per questa scheda: "sensorium@x.y.z@esp32"
  int a = mkVal.indexOf('@'), b = mkVal.lastIndexOf('@');
  if (!mkDone || a < 0 || mkVal.substring(0, a) != PRODUCT_SLUG || mkVal.substring(b + 1) != FW_BOARD) {
    Update.abort();
    err = mkDone ? "Sensorium firmware for another board" : "not a Sensorium firmware";
    return false;
  }
  newVer = mkVal.substring(a + 1, b);
  if (!Update.end(true)) { err = Update.errorString(); return false; }   // verifica anche l'integrita' dell'immagine
  pending = true; tries = 0; rolledBack = false; rbFrom = "";
  save();
  Serial.printf("[ota] done, %s on trial after reboot\n", newVer.c_str());
  return true;
}

void otaUploadAbort() { if (active) { Update.abort(); active = false; } }
const char* otaNewVersion() { return newVer.c_str(); }
