#pragma once
#include <Arduino.h>

// Display con LovyanGFX configurato a runtime (ILI9341 o ST7789) dal profilo scheda.
bool displayBegin();                 // inizializza secondo cfg.disp; "auto" = legge l'ID del controller
void displayApply();                 // riapplica inversione/BGR/rotazione/luminosita' da cfg.disp
const char* displayController();     // "ILI9341", "ST7789" o "none"
const char* displayDetectMethod();   // "id", "config", "fallback"
uint32_t displayRawId();
int16_t lcdWidth();
int16_t lcdHeight();
void displaySetBrightness(uint8_t b);
void uiBootPress(bool longPress);    // tasto BOOT: lunga = schermata di accesso (QR), breve = pagina successiva della schermata

// modalita' di test pilotate dal collaudo guidato
enum TestPattern : uint8_t { TP_NONE, TP_BARS, TP_CORNERS, TP_TARGET, TP_WHITE, TP_BLACK };
void displayShowPattern(TestPattern p, int16_t tx = 0, int16_t ty = 0);
void displayBacklightTest();         // dissolvenza giu' e su (bloccante ~2 s)
bool displayInTest();
void displayEndTest();

// schermata di avvio con il logo; calibrazione del touch guidata sul display (bloccante, max ~2 min)
void displaySplash();
bool touchCalibrateOnDevice();

// interfaccia normale
void uiBegin();
void uiLoop();                       // chiamare spesso; gestisce pagine, touch, aggiornamenti
void uiNotifyData();                 // nuovi valori disponibili
void uiNotifyGraph();                // nuovo punto nello storico
void uiEventMarked(const char* name, bool undoable);   // conferma a schermo di un evento segnato
void displayOtaProgress(int pct);    // barra di avanzamento dell'aggiornamento (0-100; -1 = fine/errore)
