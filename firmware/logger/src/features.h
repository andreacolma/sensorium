#pragma once
// Funzioni attivabili in compilazione. Le release ufficiali escono in due varianti:
//   standard: SENSORIUM_SEMS=0          (sensorium-esp32-x.y.z.bin)
//   net:      SENSORIUM_SEMS=1          (sensorium-esp32-net-x.y.z.bin, con le fonti di rete)
// Compilando dall'IDE senza flag si ottiene la variante completa.
#ifndef SENSORIUM_SEMS
#define SENSORIUM_SEMS 1
#endif
#if SENSORIUM_SEMS
#define FW_VARIANT "net"
#else
#define FW_VARIANT "standard"
#endif
#define SEMS_MAX_PLANTS 4
