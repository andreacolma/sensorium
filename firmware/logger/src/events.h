#pragma once
// Eventi segnati ("finestra aperta", "cambiata la resina", "foto"...): fino a EV_MAX nomi dalla configurazione.
// Si segnano dal display (area di tocco), da un pulsante su GPIO (uno per evento), dalla pagina web o dalle app.
// Ogni evento scrive una riga nel log (colonna "event") e compare come linea verticale sui grafici.
#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"

#define EV_RING 32
struct EvMark { uint32_t t; char name[20]; };

void eventsBegin();                      // configura i pulsanti
void eventsLoop();                       // pulsanti e conferma degli eventi in attesa
int  eventsDefined();                    // quanti nomi definiti
int  eventsNth(int n);                   // indice del n-esimo evento definito (-1 se non c'e')
bool eventsMark(int i, bool undoable);   // undoable: resta annullabile per 10 s prima di essere scritto
bool eventsUndo();
int  eventsPendingIndex();               // evento in attesa di conferma (-1 nessuno)
int  eventsRecent(EvMark* out, int max, uint32_t since);   // dal piu' vecchio
void eventsSeed(uint32_t t, const char* name);             // dal CSV, all'avvio
void eventsToJson(JsonObject o);
