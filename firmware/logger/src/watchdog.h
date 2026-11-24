#pragma once
#include <Arduino.h>

// Watchdog generale, spento di default (cfg.wd): riavvia se nessun sensore da' dati validi
// per wd.data_min minuti, o se il WiFi configurato resta scollegato per wd.wifi_min minuti.
// Indipendente dal watchdog del loop (sempre attivo), che interviene solo se il firmware si blocca.
void wdBegin();
void wdLoop();
const char* wdLastReason();     // motivo dell'ultimo riavvio fatto dal watchdog ("" se nessuno)
const char* resetReasonName();  // motivo dell'ultimo riavvio secondo l'ESP32
