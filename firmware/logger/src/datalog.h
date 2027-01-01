#pragma once
#include <Arduino.h>
#include <FS.h>

// Log CSV su LittleFS: una riga per intervallo di log (media dei campioni).
// Se cambiano i canali loggati, il file corrente diventa l'archivio e se ne apre uno nuovo.
#define LOG_FILE  "/log.csv"
#define LOG_OLD   "/log_old.csv"

void logBegin();
void logAccumulate();           // dopo ogni sensorsSample()
void logTick(time_t now);       // chiamare ogni secondo
void logClear();
void logEventRow(const char* name, uint32_t t);   // riga con un evento segnato
size_t logSize();

// storico in RAM per grafici (display e web): 288 punti x 5 min = 24 h
#define HIST_POINTS  288
#define HIST_BUCKET  300
#define HIST_CH      8
int  histIndexOf(const char* chId);           // -1 se il canale non e' nello storico
int  histChannelCount();
const char* histChannelId(int h);
// restituisce i punti del canale h, dal piu' vecchio al piu' recente; NaN = mancante
int  histGet(int h, float* out, uint32_t& lastBucket);
void histRebuild();              // dopo sensorsBuild()
void histSeed();                 // ricarica le ultime 24 h dal CSV (all'avvio)
float histAt(int h, int back);   // valore di "back" intervalli fa (0 = in corso)
bool histMinMaxSince(int h, uint32_t since, float& mn, float& mx);

// copia del file con conversione per Excel italiano (; e virgola decimale)
bool logStream(Print& out, bool old, bool excel);
bool logStreamSince(Print& out, bool old, uint32_t since);
