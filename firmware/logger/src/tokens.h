#pragma once
// Token per le app abbinate: l'app si abbina una volta con la password di amministrazione e poi usa
// "Authorization: Bearer <token>". Fino a TOK_MAX app, revocabili una per una dalla pagina web.
#include <Arduino.h>
#include <ArduinoJson.h>

#define TOK_MAX 4

void tokensBegin();
bool tokensCheck(const char* token);                 // true se il token e' valido
String tokensAdd(const char* name);                  // nuovo token ("" se pieno)
void tokensToJson(JsonArray a);                      // nome e data di abbinamento (mai il token)
bool tokensRevoke(int i);
int tokensIndexOf(const char* token);                // posizione del token (-1 se non valido)
