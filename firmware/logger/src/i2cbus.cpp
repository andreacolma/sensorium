#include "i2cbus.h"
#include "board.h"
#include "config.h"

uint32_t i2cRecoveries = 0;
uint32_t i2cPowerCycles = 0;

static void pwrSet(bool on) { digitalWrite(cfg.pwr_pin, (on == cfg.pwr_high) ? HIGH : LOW); }

void i2cPowerInit() {
  if (cfg.pwr_pin < 0) return;
  if (cfg.pwr_pin == 1) { Serial.flush(); Serial.end(); }     // TX usato come alimentazione: niente seriale
  pinMode(cfg.pwr_pin, OUTPUT);
  pwrSet(true);
  delay(30);                                                    // tempo di avvio dei sensori
}

bool i2cPowerCycle() {
  if (cfg.pwr_pin < 0) return false;
  int sda = i2cSda(), scl = i2cScl();
  Wire.end();
  // SDA e SCL basse durante lo spegnimento: altrimenti i pull-up tengono il sensore semi-alimentato
  pinMode(sda, OUTPUT); digitalWrite(sda, LOW);
  pinMode(scl, OUTPUT); digitalWrite(scl, LOW);
  pwrSet(false);
  uint32_t t0 = millis();
  while (millis() - t0 < cfg.pwr_off_ms) { feedLoopWDT(); delay(20); }
  pinMode(sda, INPUT); pinMode(scl, INPUT);
  pwrSet(true);
  delay(30);
  i2cBegin();
  i2cPowerCycles++;
  return true;
}

bool i2cBusStuck() {
  // a bus fermo le linee devono stare alte (pull-up); se una resta bassa qualcuno la tiene
  return digitalRead(i2cSda()) == LOW || digitalRead(i2cScl()) == LOW;
}

int i2cSda() { return cfg.i2c_swap ? board->i2c_b : board->i2c_a; }
int i2cScl() { return cfg.i2c_swap ? board->i2c_a : board->i2c_b; }

void i2cBegin() {
  Wire.begin(i2cSda(), i2cScl(), (uint32_t)cfg.i2c_khz * 1000UL);
  Wire.setTimeOut(50);
}

void i2cRecover() {
  int sda = i2cSda(), scl = i2cScl();
  Wire.end();
  pinMode(sda, INPUT_PULLUP);
  pinMode(scl, OUTPUT_OPEN_DRAIN);
  digitalWrite(scl, HIGH);
  delayMicroseconds(20);
  for (int i = 0; i < 9 && digitalRead(sda) == LOW; i++) {
    digitalWrite(scl, LOW);  delayMicroseconds(20);
    digitalWrite(scl, HIGH); delayMicroseconds(20);
  }
  pinMode(sda, OUTPUT_OPEN_DRAIN);
  digitalWrite(sda, LOW);  delayMicroseconds(20);
  digitalWrite(sda, HIGH); delayMicroseconds(20);
  i2cBegin();
  i2cRecoveries++;
}

bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

int i2cScan(uint8_t* found, int max) {
  int n = 0;
  for (uint8_t a = 0x08; a < 0x78 && n < max; a++) { feedLoopWDT(); if (i2cPresent(a)) found[n++] = a; }
  return n;
}

bool i2cWrite(uint8_t addr, const uint8_t* data, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(data, n);
  return Wire.endTransmission() == 0;
}

bool i2cRead(uint8_t addr, uint8_t* data, size_t n) {
  if (Wire.requestFrom(addr, (uint8_t)n) != n) return false;
  for (size_t i = 0; i < n; i++) data[i] = Wire.read();
  return true;
}

bool i2cWriteRead(uint8_t addr, const uint8_t* w, size_t nw, uint8_t* r, size_t nr) {
  Wire.beginTransmission(addr);
  Wire.write(w, nw);
  if (Wire.endTransmission(false) != 0) return false;
  return i2cRead(addr, r, nr);
}

bool i2cCmd16(uint8_t addr, uint16_t cmd) {
  uint8_t b[2] = { (uint8_t)(cmd >> 8), (uint8_t)cmd };
  return i2cWrite(addr, b, 2);
}

bool i2cReadReg16(uint8_t addr, uint8_t reg, uint16_t& val) {
  uint8_t b[2];
  if (!i2cWriteRead(addr, &reg, 1, b, 2)) return false;
  val = ((uint16_t)b[0] << 8) | b[1];
  return true;
}

bool i2cWriteReg16(uint8_t addr, uint8_t reg, uint16_t val) {
  uint8_t b[3] = { reg, (uint8_t)(val >> 8), (uint8_t)val };
  return i2cWrite(addr, b, 3);
}

uint8_t crc8Sensirion(const uint8_t* d, size_t n) {
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
  }
  return crc;
}
