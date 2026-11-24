#pragma once
#include <Arduino.h>
#include <Wire.h>

// Bus I2C sul connettore CN1 con recupero dai blocchi (9 clock + STOP) e reinizializzazione.
void i2cBegin();
void i2cRecover();
bool i2cPresent(uint8_t addr);
int  i2cScan(uint8_t* found, int max);          // ritorna il numero di indirizzi che rispondono
bool i2cWrite(uint8_t addr, const uint8_t* data, size_t n);
bool i2cRead(uint8_t addr, uint8_t* data, size_t n);
bool i2cWriteRead(uint8_t addr, const uint8_t* w, size_t nw, uint8_t* r, size_t nr);
bool i2cCmd16(uint8_t addr, uint16_t cmd);
bool i2cReadReg16(uint8_t addr, uint8_t reg, uint16_t& val);   // big-endian
bool i2cWriteReg16(uint8_t addr, uint8_t reg, uint16_t val);
uint8_t crc8Sensirion(const uint8_t* d, size_t n);
int  i2cSda();
int  i2cScl();
extern uint32_t i2cRecoveries;
extern uint32_t i2cPowerCycles;
void i2cPowerInit();             // accende i sensori (se e' configurato un pin) prima del primo uso del bus
bool i2cPowerCycle();            // spegne e riaccende i sensori; false se non c'e' un pin configurato
bool i2cBusStuck();              // SDA o SCL tenute basse a riposo
