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
  0
};

const BoardProfile* board = &BOARD_CYD28;

void boardBegin() {
  if (cfg.pwr_pin != board->led_r) pinMode(board->led_r, OUTPUT);
  if (cfg.pwr_pin != board->led_g) pinMode(board->led_g, OUTPUT);
  if (cfg.pwr_pin != board->led_b) pinMode(board->led_b, OUTPUT);
  ledSet(false, false, false);
  pinMode(board->tp_clk, OUTPUT); pinMode(board->tp_mosi, OUTPUT);
  pinMode(board->tp_cs, OUTPUT);  digitalWrite(board->tp_cs, HIGH);
  pinMode(board->tp_miso, INPUT); pinMode(board->tp_irq, INPUT);
  analogSetPinAttenuation(board->ldr, ADC_11db);
  pinMode(board->boot_btn, INPUT_PULLUP);
}

bool boardPowerPinAllowed(int pin) { return pin == 4 || pin == 16 || pin == 17 || pin == 1; }
const char* boardPowerPinNote(int pin) {
  switch (pin) {
    case 4: return "LED R"; case 16: return "LED G"; case 17: return "LED B";
    case 1: return "TX (serial disabled)"; default: return "";
  }
}

void ledSet(bool r, bool g, bool b) {
  if (cfg.pwr_pin != board->led_r) digitalWrite(board->led_r, r ? LOW : HIGH);
  if (cfg.pwr_pin != board->led_g) digitalWrite(board->led_g, g ? LOW : HIGH);
  if (cfg.pwr_pin != board->led_b) digitalWrite(board->led_b, b ? LOW : HIGH);
}

int ldrRead() {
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
  digitalWrite(board->tp_cs, LOW);
  uint16_t z1 = xptXfer(0xB1), z2 = xptXfer(0xC1);
  int z = (int)z1 + 4095 - (int)z2;
  if (z > 4095) z = 4095;
  if (z1 > 60 && z > 400) {
    uint32_t sx = 0, sy = 0;
    for (int i = 0; i < 4; i++) { sx += xptXfer(0xD1); sy += xptXfer(0x91); }
    t.x = sx / 4; t.y = sy / 4; t.z = z; t.down = true;
  }
  xptXfer(0x90);  // power down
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
  sx = (int16_t)(fx * (lcdWidth() - 1));
  sy = (int16_t)(fy * (lcdHeight() - 1));
  return sx >= 0 && sy >= 0 && sx < lcdWidth() && sy < lcdHeight();
}
