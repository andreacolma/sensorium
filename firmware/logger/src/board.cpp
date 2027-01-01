#include "board.h"
#include "config.h"
#include "display.h"

const BoardProfile BOARD_CYD28 = {
  "cyd28", "ESP32-2432S028R (CYD 2.8\")",
  14, 13, 12, 15, 2, -1, 21,
  240, 320,
  25, 32, 39, 33, 36,
  4, 16, 17,
  34,
  27, 22,
  0,
  -1, -1,
  26
};

// LCDWiki E32R28T / E32R28T-1 (PCB arancione, USB-C, ESP32-32E): stesso display e touch del CYD,
// LED rosso su IO22, niente LDR (IO34 = batteria), niente connettore I2C: I2C sul connettore SPI
// (IO27 + IO18, condivisi con la microSD, che quindi non si puo' usare). IO4 = amplificatore.
const BoardProfile BOARD_E32R28T = {
  "e32r28t", "LCDWiki E32R28T (2.8\" ESP32-32E, USB-C)",
  14, 13, 12, 15, 2, -1, 21,
  240, 320,
  25, 32, 39, 33, 36,
  22, 16, 17,
  -1,
  27, 18,
  0,
  4, 34,
  26
};

const BoardProfile* const BOARDS[] = { &BOARD_CYD28, &BOARD_E32R28T };
const int BOARD_COUNT = sizeof(BOARDS) / sizeof(BOARDS[0]);
const BoardProfile* board = &BOARD_CYD28;

bool boardSelect(const char* id) {
  for (int i = 0; i < BOARD_COUNT; i++)
    if (!strcmp(BOARDS[i]->id, id)) { board = BOARDS[i]; return true; }
  return false;
}

bool boardHasLdr() { return board->ldr >= 0 && cfg.ldr_ok; }

// --- bip: onda quadra a 2,7 kHz sull'uscita audio; il volume regola il duty (0-50%)
static uint8_t beepLeft = 0;
static bool beepOn = false, spkReady = false;
static uint32_t beepAt = 0;
static void spk(bool on) {
  if (board->spk < 0) return;
  if (!spkReady) { ledcAttach(board->spk, 2700, 8); spkReady = true; }
  if (board->amp_en >= 0) digitalWrite(board->amp_en, on ? LOW : HIGH);
  ledcWrite(board->spk, on ? (uint32_t)cfg.beep.vol * 128 / 100 : 0);
}
void boardBeep(uint8_t n) { if (board->spk < 0 || !n) return; beepLeft = n; beepOn = true; beepAt = millis(); spk(true); }
void boardLoop() {
  if (!beepLeft) return;
  uint32_t ms = millis();
  if (beepOn && ms - beepAt >= 90) { spk(false); beepOn = false; beepAt = ms; if (--beepLeft == 0) return; }
  else if (!beepOn && ms - beepAt >= 110) { spk(true); beepOn = true; beepAt = ms; }
}

// un pin del LED e' libero se non serve ad alimentare i sensori o a un pulsante evento
static bool ledFree(int pin) {
  if (pin < 0 || cfg.pwr_pin == pin) return false;
  for (int k = 0; k < EV_MAX; k++) if (cfg.ev.gpio[k] == pin) return false;
  return true;
}

void boardBegin() {
  if (ledFree(board->led_r)) pinMode(board->led_r, OUTPUT);
  if (ledFree(board->led_g)) pinMode(board->led_g, OUTPUT);
  if (ledFree(board->led_b)) pinMode(board->led_b, OUTPUT);
  ledSet(false, false, false);
  pinMode(board->tp_clk, OUTPUT); pinMode(board->tp_mosi, OUTPUT);
  pinMode(board->tp_cs, OUTPUT);  digitalWrite(board->tp_cs, HIGH);
  pinMode(board->tp_miso, INPUT); pinMode(board->tp_irq, INPUT);
  if (board->ldr >= 0) analogSetPinAttenuation(board->ldr, ADC_11db);
  if (board->batt >= 0) analogSetPinAttenuation(board->batt, ADC_11db);
  if (board->amp_en >= 0) { pinMode(board->amp_en, OUTPUT); digitalWrite(board->amp_en, HIGH); }   // amplificatore spento
  pinMode(board->boot_btn, INPUT_PULLUP);
}

bool boardPowerPinAllowed(int pin) {
  return pin == 1 || pin == board->led_r || pin == board->led_g || pin == board->led_b;
}
const char* boardPowerPinNote(int pin) {
  if (pin == board->led_r) return "LED R";
  if (pin == board->led_g) return "LED G";
  if (pin == board->led_b) return "LED B";
  if (pin == 1) return "TX (serial disabled)";
  return "";
}

void ledSet(bool r, bool g, bool b) {
  if (ledFree(board->led_r)) digitalWrite(board->led_r, r ? LOW : HIGH);
  if (ledFree(board->led_g)) digitalWrite(board->led_g, g ? LOW : HIGH);
  if (ledFree(board->led_b)) digitalWrite(board->led_b, b ? LOW : HIGH);
}

int ldrRead() {
  if (board->ldr < 0) return -1;
  // sul CYD la LDR tira verso massa con la luce: invertiamo per avere "piu' alto = piu' luce"
  return 4095 - analogRead(board->ldr);
}

static uint16_t xptXfer(uint8_t cmd) {
  for (int i = 7; i >= 0; i--) {
    digitalWrite(board->tp_mosi, (cmd >> i) & 1);
    digitalWrite(board->tp_clk, HIGH); delayMicroseconds(1);
    digitalWrite(board->tp_clk, LOW);  delayMicroseconds(1);
  }
  uint16_t v = 0;
  for (int i = 0; i < 16; i++) {
    digitalWrite(board->tp_clk, HIGH); delayMicroseconds(1);
    v = (v << 1) | digitalRead(board->tp_miso);
    digitalWrite(board->tp_clk, LOW);  delayMicroseconds(1);
  }
  return (v >> 3) & 0x0FFF;
}

TouchRaw touchReadRaw() {
  TouchRaw t = { false, 0, 0, 0 };
  // Comandi con PD=00 (spegnimento tra una conversione e l'altra), come la libreria del produttore e TFT_eSPI:
  // con PD=01 il controller dell'E32R28T misura la pressione ma restituisce X e Y fissi (~104).
  // La prima conversione dopo lo spegnimento non e' affidabile: si scarta.
  digitalWrite(board->tp_cs, LOW);
  uint16_t z1 = xptXfer(0xB0), z2 = xptXfer(0xC0);
  int z = (int)z1 + 4095 - (int)z2;
  if (z > 4095) z = 4095;
  if (z1 > 60 && z > 400) {
    xptXfer(0xD0); xptXfer(0x90);
    uint32_t sx = 0, sy = 0;
    for (int i = 0; i < 4; i++) { sx += xptXfer(0xD0); sy += xptXfer(0x90); }
    t.x = sx / 4; t.y = sy / 4; t.z = z; t.down = true;
  }
  xptXfer(0x90);  // ultima conversione con PD=00: il controller resta spento
  digitalWrite(board->tp_cs, HIGH);
  return t;
}

bool touchRead(int16_t& sx, int16_t& sy) {
  if (!cfg.touch.ok) return false;
  TouchRaw t = touchReadRaw();
  if (!t.down) return false;
  // calibrazione lineare a due punti per asse, su coordinate dello schermo ruotato
  float fx = (float)((int)t.x - cfg.touch.x0) / (float)(cfg.touch.x1 - cfg.touch.x0);
  float fy = (float)((int)t.y - cfg.touch.y0) / (float)(cfg.touch.y1 - cfg.touch.y0);
  if (cfg.touch.swap) { float tmp = fx; fx = fy; fy = tmp; }
  // i punti di calibrazione sono vicini ai bordi: negli angoli la lettura puo' uscire di poco dallo schermo.
  // Entro il 10% si riporta sul bordo (prima diventava un "rilascio" e spezzava le pressioni lunghe)
  if (fx < -0.1f || fx > 1.1f || fy < -0.1f || fy > 1.1f) return false;
  fx = constrain(fx, 0.0f, 1.0f); fy = constrain(fy, 0.0f, 1.0f);
  sx = (int16_t)(fx * (lcdWidth() - 1));
  sy = (int16_t)(fy * (lcdHeight() - 1));
  return true;
}
