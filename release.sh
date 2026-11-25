#!/bin/bash
# Compila il firmware e prepara i binari per l'installer web.
# Uso: ./release.sh   (richiede arduino-cli con core esp32 >= 3.3 e le librerie LovyanGFX, ArduinoJson)
set -e
cd "$(dirname "$0")"
VER=$(grep -E "^#define FW_VERSION " firmware/logger/src/version.h | sed -E 's/.*"(.*)".*/\1/')
SLUG=$(grep -E "^#define PRODUCT_SLUG " firmware/logger/src/version.h | sed -E 's/.*"(.*)".*/\1/')
OUT=build/esp32
mkdir -p "$OUT" installer/firmware
# PartitionScheme=min_spiffs serve solo al controllo della dimensione (1,9 MB):
# la tabella vera e' firmware/logger/partitions.csv (slot app da 1,625 MB).
arduino-cli compile --fqbn esp32:esp32:esp32:PSRAM=enabled,PartitionScheme=min_spiffs,FlashSize=4M \
  --output-dir "$OUT" firmware/logger
SIZE=$(stat -c%s "$OUT/logger.ino.bin")
[ "$SIZE" -lt 1703936 ] || { echo "Firmware troppo grande per lo slot da 1,625 MB ($SIZE byte)"; exit 1; }
ESPTOOL=$(ls -d ~/.arduino15/packages/esp32/tools/esptool_py/*/ | tail -1)esptool
BOOTAPP=$(ls ~/.arduino15/packages/esp32/hardware/esp32/*/tools/partitions/boot_app0.bin | tail -1)
# immagine unica per ESP Web Tools: bootloader + partizioni + otadata + app (senza riempimento fino a 4 MB)
"$ESPTOOL" --chip esp32 merge-bin -o "installer/firmware/${SLUG}-esp32-${VER}.bin" \
  --flash-mode keep --flash-freq keep --flash-size 4MB \
  0x1000 "$OUT/logger.ino.bootloader.bin" 0x8000 "$OUT/logger.ino.partitions.bin" \
  0xe000 "$BOOTAPP" 0x10000 "$OUT/logger.ino.bin"
# binario della sola applicazione, per gli aggiornamenti OTA
cp "$OUT/logger.ino.bin" "installer/firmware/${SLUG}-esp32-${VER}-ota.bin"
# logo dell installer = logo del tema predefinito
cp assets/logo-prezioso.svg installer/logo.svg
cat > installer/manifest.json <<JSON
{
  "name": "Sensorium",
  "version": "${VER}",
  "home_assistant_domain": "",
  "new_install_prompt_erase": true,
  "new_install_improv_wait_time": 0,
  "builds": [
    { "chipFamily": "ESP32", "parts": [ { "path": "firmware/${SLUG}-esp32-${VER}.bin", "offset": 0 } ] }
  ]
}
JSON
# versione nei link di pagina, cosi' il browser non usa script o stili vecchi
sed -i -E "s/(wizard\.(js|css))(\?v=[^\"]*)?\"/\1?v=${VER}\"/g; s/manifest=\"manifest\.json[^\"]*\"/manifest=\"manifest.json?v=${VER}\"/" installer/index.html
echo "OK: installer/firmware/${SLUG}-esp32-${VER}.bin ($(stat -c%s installer/firmware/${SLUG}-esp32-${VER}.bin) byte)"
