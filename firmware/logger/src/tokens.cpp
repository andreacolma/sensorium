#include "tokens.h"
#include <Preferences.h>
#include <esp_random.h>

struct Tok { char tok[33]; char name[24]; uint32_t at; };
static Tok toks[TOK_MAX];

static void saveOne(int i) {
  Preferences p; p.begin("tok", false);
  char k[4] = {'t', (char)('0' + i), 0};
  p.putBytes(k, &toks[i], sizeof(Tok));
  p.end();
}

void tokensBegin() {
  Preferences p; p.begin("tok", true);
  for (int i = 0; i < TOK_MAX; i++) {
    char k[4] = {'t', (char)('0' + i), 0};
    if (p.getBytesLength(k) != sizeof(Tok) || p.getBytes(k, &toks[i], sizeof(Tok)) != sizeof(Tok)) memset(&toks[i], 0, sizeof(Tok));
    toks[i].tok[32] = 0; toks[i].name[23] = 0;
  }
  p.end();
}

bool tokensCheck(const char* token) {
  if (!token || strlen(token) != 32) return false;
  for (int i = 0; i < TOK_MAX; i++) {
    if (!toks[i].tok[0]) continue;
    // confronto a tempo costante
    uint8_t d = 0;
    for (int k = 0; k < 32; k++) d |= toks[i].tok[k] ^ token[k];
    if (!d) return true;
  }
  return false;
}

String tokensAdd(const char* name) {
  int slot = -1;
  for (int i = 0; i < TOK_MAX; i++) if (!toks[i].tok[0]) { slot = i; break; }
  if (slot < 0) return "";
  static const char* hex = "0123456789abcdef";
  for (int k = 0; k < 32; k++) toks[slot].tok[k] = hex[esp_random() & 15];
  toks[slot].tok[32] = 0;
  strlcpy(toks[slot].name, (name && name[0]) ? name : "app", sizeof(toks[slot].name));
  toks[slot].at = (uint32_t)time(nullptr);
  saveOne(slot);
  return String(toks[slot].tok);
}

void tokensToJson(JsonArray a) {
  for (int i = 0; i < TOK_MAX; i++) {
    if (!toks[i].tok[0]) continue;
    JsonObject o = a.add<JsonObject>();
    o["i"] = i; o["name"] = toks[i].name; o["at"] = toks[i].at;
  }
}

int tokensIndexOf(const char* token) {
  if (!token || strlen(token) != 32) return -1;
  int found = -1;
  for (int i = 0; i < TOK_MAX; i++) {
    if (!toks[i].tok[0]) continue;
    uint8_t d = 0;
    for (int k = 0; k < 32; k++) d |= toks[i].tok[k] ^ token[k];
    if (!d) found = i;
  }
  return found;
}

bool tokensRevoke(int i) {
  if (i < 0 || i >= TOK_MAX || !toks[i].tok[0]) return false;
  memset(&toks[i], 0, sizeof(Tok));
  saveOne(i);
  return true;
}
