#pragma once
#include <Arduino.h>

// Web server: pagina dell'interfaccia e API REST /api/v1/...
// Lettura libera; modifiche protette da password (utente "admin", password del dispositivo).
void webBegin();
void webLoop();
void webStreamSample();   // un messaggio ai client in ascolto su /api/v1/stream (a ogni campione)
extern bool requestTouchCal;
