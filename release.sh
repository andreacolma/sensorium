#!/bin/bash
# Compila il firmware e prepara i binari per l'installer web.
# Uso: ./release.sh   (richiede arduino-cli con core esp32 >= 3.3 e le librerie LovyanGFX, ArduinoJson)
set -e
cd "$(dirname "$0")"
VER=$(grep -E "^#define FW_VERSION " firmware/logger/src/version.h | sed -E 's/.*"(.*)".*/\1/')
SLUG=$(grep -E "^#define PRODUCT_SLUG " firmware/logger/src/version.h | sed -E 's/.*"(.*)".*/\1/')
ESPTOOL=$(ls -d ~/.arduino15/packages/esp32/tools/esptool_py/*/ | tail -1)esptool
BOOTAPP=$(ls ~/.arduino15/packages/esp32/hardware/esp32/*/tools/partitions/boot_app0.bin | tail -1)
mkdir -p installer/firmware
# due varianti: standard (senza fonti di rete) e "net" (con GoodWe SEMS+)
build() {   # $1 = suffisso nel nome ("" o "-net"), $2 = valore di SENSORIUM_SEMS
  local OUT=build/esp32$1 NAME="${SLUG}-esp32$1-${VER}"
  mkdir -p "$OUT"
  # PartitionScheme=min_spiffs serve solo al controllo della dimensione (1,9 MB):
  # la tabella vera e' firmware/logger/partitions.csv (slot app da 1,625 MB).
  arduino-cli compile --fqbn esp32:esp32:esp32:PSRAM=enabled,PartitionScheme=min_spiffs,FlashSize=4M \
    --build-path "$OUT/tmp" --build-property "compiler.cpp.extra_flags=-DSENSORIUM_SEMS=$2" \
    --output-dir "$OUT" firmware/logger
  local SIZE=$(stat -c%s "$OUT/logger.ino.bin")
  [ "$SIZE" -lt 1703936 ] || { echo "Firmware$1 troppo grande per lo slot da 1,625 MB ($SIZE byte)"; exit 1; }
  # immagine unica per ESP Web Tools: bootloader + partizioni + otadata + app (senza riempimento fino a 4 MB)
  "$ESPTOOL" --chip esp32 merge-bin -o "installer/firmware/${NAME}.bin" \
    --flash-mode keep --flash-freq keep --flash-size 4MB \
    0x1000 "$OUT/logger.ino.bootloader.bin" 0x8000 "$OUT/logger.ino.partitions.bin" \
    0xe000 "$BOOTAPP" 0x10000 "$OUT/logger.ino.bin" >/dev/null
  # binario della sola applicazione, per gli aggiornamenti OTA
  cp "$OUT/logger.ino.bin" "installer/firmware/${NAME}-ota.bin"
  cat > "installer/manifest$1.json" <<JSON
{
  "name": "Sensorium$1",
  "version": "${VER}",
  "home_assistant_domain": "",
  "new_install_prompt_erase": true,
  "new_install_improv_wait_time": 0,
  "builds": [
    { "chipFamily": "ESP32", "parts": [ { "path": "firmware/${NAME}.bin", "offset": 0 } ] }
  ]
}
JSON
  echo "OK: installer/firmware/${NAME}.bin (app $SIZE byte)"
}
build "" 0
build "-net" 1
# logo dell installer = logo del tema predefinito
cp assets/logo-prezioso.svg installer/logo.svg
# versione nei link di pagina, cosi' il browser non usa script o stili vecchi
sed -i -E "s/(wizard\.(js|css))(\?v=[^\"]*)?\"/\1?v=${VER}\"/g; s/manifest=\"manifest\.json[^\"]*\"/manifest=\"manifest.json?v=${VER}\"/" installer/index.html
