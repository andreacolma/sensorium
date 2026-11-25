#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Aggiornamento del firmware caricando il file -ota.bin dalla pagina web.
// Protezione dai firmware che non partono: dopo l'aggiornamento il nuovo firmware e' "in prova";
// se si riavvia piu' di 3 volte prima di restare acceso 90 s, si torna al firmware precedente.
void otaBootCheck();               // prima cosa nel setup()
void otaLoop();                    // nel loop(): conferma il firmware dopo 90 s
void otaToJson(JsonObject o);
// gestione dell'upload (chiamate dal server web)
bool otaUploadStart(const uint8_t* first, size_t len, String& err);
bool otaUploadWrite(const uint8_t* buf, size_t len);
bool otaUploadEnd(String& err);
void otaUploadAbort();
const char* otaNewVersion();
