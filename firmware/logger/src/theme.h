#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Temi colore condivisi da display e pagina web. Un tema e' 9 colori (36 byte).
enum PalKey : uint8_t { P_BG, P_SURFACE, P_LINE, P_TEXT, P_MUTED, P_RING, P_WAVE1, P_WAVE2, P_ACCENT, P_COUNT };
struct Palette { uint32_t c[P_COUNT]; };

extern const char* const PAL_KEYS[P_COUNT];     // "bg", "surface", ...
extern const char* const THEME_IDS[];           // "prezioso", "ambra", ...
extern const char* const THEME_NAMES[];         // nomi leggibili
extern const uint8_t N_THEMES;

const Palette& themePalette();                  // tema attivo (predefinito o personalizzato)
const Palette* themeById(const char* id);
uint16_t themeColor565(PalKey k);
void themeToJson(JsonObject o);                 // {"id","pal":{...},"themes":[{"id","name"}]}
String hexColor(uint32_t c);
bool parseHexColor(const char* s, uint32_t& out);
String logoSvg(const Palette& p);               // logo predefinito con i colori del tema
