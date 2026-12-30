#pragma once
#include <Arduino.h>

// WiFi in modalita' stazione, con access point di emergenza (e captive portal) se non c'e' rete.
void netBegin();
void netLoop();
bool netConnected();
bool netIsAP();
String netIp();
const char* netSsid();
const char* netApName();
void netStartApTemp(uint32_t ms);   // rete propria accesa per ms (tasto BOOT)
const char* netHostname();
int  netRssi();
bool netTimeSynced();         // NTP riuscito almeno una volta
void netSetTime(uint32_t epoch, const char* source);
const char* netTimeSource();  // "ntp", "browser", "serial", ""
bool netTryConnect(const char* ssid, const char* pass, uint32_t timeoutMs);   // per il collaudo guidato
