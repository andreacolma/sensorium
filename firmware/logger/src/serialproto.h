#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Protocollo seriale per l'installer web e per chi usa la modalita' headless.
//   dispositivo -> PC:  "@HW {json}"  descrizione dell'hardware (all'avvio e su richiesta)
//                       "@EVT {json}" eventi e risposte ai comandi
//   PC -> dispositivo:  "@CMD {json}" con campo "cmd"
// Tutte le altre righe sono log leggibili.
void protoBegin();
void protoLoop();
void protoSendHw();
void hwToJson(JsonDocument& doc);
void protoEvt(JsonDocument& doc);
bool protoLiveActive();
void protoOnSample();          // chiamata dopo ogni campionamento
