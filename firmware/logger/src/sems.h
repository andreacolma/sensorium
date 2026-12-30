#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "features.h"

// GoodWe SEMS+ (cloud), sola lettura. Un task sul core 0 interroga il portale e tiene in memoria
// gli ultimi valori; il driver "SEMS+" li consegna al campionamento come un sensore qualsiasi.
// API non ufficiale: GoodWe puo' cambiarla senza preavviso.

enum SemsCh : uint8_t {
  SEMS_PV, SEMS_LOAD, SEMS_GRID, SEMS_BAT, SEMS_SOC,          // istantanei (W, %)
  SEMS_E_PROD, SEMS_E_CONS, SEMS_E_IMP, SEMS_E_EXP, SEMS_INDEP, // totali di oggi (kWh, %)
  SEMS_NCH
};

void semsBegin();                          // avvia il task se abilitato
// copia gli ultimi valori dell'impianto p (NaN se mancano)
bool semsGet(uint8_t p, float* out, uint32_t& flowAgeS, uint32_t& statsAgeS);
void semsToJson(JsonObject o);             // stato per pagina web e @HW
void semsPasswordToPwd(const char* password, char* out, size_t outLen);   // base64(md5 hex)
// prova il login (account/password vuoti = quelli salvati); out = esito leggibile
bool semsTestLogin(const char* account, const char* password, char* out, size_t n, char* fp, size_t fpn);
void semsPlantStatus(uint8_t p, char* out, size_t n);   // ultimo stato dell'impianto (o dell'account)
