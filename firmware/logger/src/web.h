#pragma once
#include <Arduino.h>

// Web server: pagina dell'interfaccia e API REST /api/v1/...
// Lettura libera; modifiche protette da password (utente "admin", password del dispositivo).
void webBegin();
void webLoop();
extern bool requestTouchCal;
