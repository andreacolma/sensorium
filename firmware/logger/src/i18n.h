#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Testi del display. Inglese di default nel firmware; un solo file di lingua
// alla volta in /lang.json, sezione "disp". La pagina web usa la sezione "web".
const char* T(const char* key);
void i18nBegin();
bool i18nInstall(JsonVariantConst lang);  // salva /lang.json e lo carica
void i18nRemove();                         // torna all'inglese
const char* i18nCode();                    // "en" o il codice del file caricato
