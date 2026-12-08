#pragma once
// Nome del progetto: cambiarlo qui cambia AP, mDNS, intestazioni e pagina web.
#define PRODUCT_NAME   "Sensorium"
#define PRODUCT_SLUG   "sensorium"      // minuscolo, senza spazi: hostname, topic, file
#define FW_VERSION     "0.4.0"
#define FW_BOARD       "esp32"          // famiglia di chip della build
#define PROTO_VERSION  1                // versione del protocollo seriale @HW/@CMD/@EVT

// marcatore cercato nel file caricato via OTA: prodotto, versione e scheda
#define FW_MARKER "@@SNSRM@" PRODUCT_SLUG "@" FW_VERSION "@" FW_BOARD "@@"
extern const char fwMarker[];
