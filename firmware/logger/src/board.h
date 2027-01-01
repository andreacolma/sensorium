#pragma once
#include <Arduino.h>

// Profili scheda: ESP32-2432S028R ("CYD" 2.8") e sosia compatibili.
// La scheda si sceglie nell'installazione guidata (cfg.board).
struct BoardProfile {
  const char* id;
  const char* name;
  // display SPI
  int8_t lcd_sclk, lcd_mosi, lcd_miso, lcd_cs, lcd_dc, lcd_rst, lcd_bl;
  uint16_t width, height;              // in orientamento nativo (portrait)
  // touch XPT2046 (bit-bang, bus separato)
  int8_t tp_clk, tp_mosi, tp_miso, tp_cs, tp_irq;
  // periferiche
  int8_t led_r, led_g, led_b;          // LED RGB, attivi bassi
  int8_t ldr;                          // fotoresistenza (ADC)
  int8_t i2c_a, i2c_b;                 // pin del connettore CN1 (default SDA=a, SCL=b)
  int8_t boot_btn;
  int8_t amp_en;                       // abilitazione amplificatore audio (attiva bassa), -1 = assente
  int8_t batt;                         // ADC tensione batteria, -1 = assente
  int8_t spk;                          // uscita altoparlante (PWM verso l'amplificatore), -1 = assente
};

extern const BoardProfile BOARD_CYD28;
extern const BoardProfile BOARD_E32R28T;
extern const BoardProfile* board;
extern const BoardProfile* const BOARDS[];
extern const int BOARD_COUNT;

// sceglie il profilo per id; false (e profilo invariato) se l'id non esiste
bool boardSelect(const char* id);
bool boardHasLdr();
// bip non bloccanti: n impulsi brevi con il volume della configurazione (boardLoop li porta avanti)
void boardBeep(uint8_t n);
void boardLoop();

void boardBegin();
// pin utilizzabili per alimentare i sensori su questa scheda (LED RGB, TX seriale)
bool boardPowerPinAllowed(int pin);
const char* boardPowerPinNote(int pin);
void ledSet(bool r, bool g, bool b);
int  ldrRead();                        // 0..4095, piu' alto = piu' luce

// Touch resistivo XPT2046
struct TouchRaw { bool down; uint16_t x, y, z; };
TouchRaw touchReadRaw();
// coordinate schermo (dopo calibrazione); false se non toccato o non calibrato
bool touchRead(int16_t& sx, int16_t& sy);
