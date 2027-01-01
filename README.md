# Sensorium

A multi-sensor I2C data logger for the ESP32 "Cheap Yellow Display" (CYD 2.8", ESP32-2432S028R).
Install it from the browser, plug in your sensors, and get live values, 24 h charts and CSV exports — with or without a network.

*The name is a tribute to the song "Sensorium" by Epica.*

> Status: **v0.6.4**. Tested to compile with arduino-esp32 3.3.13. Hardware testing in progress.

## What it does

- **Browser install** (Chrome/Edge, Web Serial): no IDE needed.
- **Guided hardware check**: board choice, display (colours, orientation, controller), backlight, touch calibration (with tap checks and "start over"), RGB LED colour by colour, light sensor (or "there is none"), I2C sensors with live values, WiFi (also extra networks), BOOT access mode. At the end: a JSON report and a **printable summary** (A4 / PDF) with passwords and QR codes to keep with the device.
- **Sensor auto-detection** on the I²C connector (CN1 on the CYD, see *Wiring* for other boards) with suggested settings.
- **Display**: auto-rotating pages, tap to change page. Layouts: live values + chart (default), 2 or 3 charts per page, or values then one chart per page.
- **Charts in the web page**: all channels stacked on the same time axis with a shared cursor, to spot correlations; last 24 h, whole log, or log + archive. The 24 h history is rebuilt from the log after a reboot.
- **Logging** to internal flash: CSV with timestamps, Excel-friendly export (`;` and decimal comma).
- **Web page** on the device: dashboard, charts, log download, settings, channel calibration and thresholds, config export/import.
- **Works offline**: access point mode with captive portal, time taken from your phone or browser.
- **Several WiFi networks**: up to 3 extra networks besides the main one; the device joins the strongest one available and looks again after 20 s offline.
- **BOOT button access screen**: hold BOOT 1.5–5 s and release; the display shows a QR to join the device network, then one with the page address. Two modes, chosen in the installer and in the settings: **field (closed, default)** shows only network and address; **lab (open)** also shows the admin password. The device network has its own password, separate from the admin one.
- **Forgotten admin password**: reset only over USB from the installer start page (settings and data kept). There is no reset from the device buttons.
- **REST API** (`/api/v1/...`) and a documented serial protocol (`docs/PROTOCOL.md`).
- Five colour themes (Prezioso by default, Ambra, Platino, Rame, Mono) plus a palette editor; custom logo upload (SVG/PNG, max 32 KB).
- Display rotation 0/90/180/270° (and mirrored), touch calibration from the setup, from the web page or by holding BOOT for 6 s. Flicker-free updates (changed parts drawn off-screen).
- **Network sources** ("net" firmware variant): besides I²C sensors, channels can come from the network. First one: **GoodWe SEMS+** (cloud, read-only), one account and up to 4 plants (e.g. an installer): PV, house load, grid, battery power and charge, today's energy totals and energy independence. Paste the address of a plant page from semsplus.goodwe.com and the plant ID is found automatically. A *Test login* button shows the portal's answer right away. Unofficial API, may change without notice. Logging in from the device closes the SEMS+ web page session; the phone app is not affected. The password is stored only as the hash the portal expects.
- **Two firmware variants**: *standard* (sensors only, smaller) and *net* (with network sources). Choose in the installer; switching between them by web update keeps settings and log. Building from the Arduino IDE gives the *net* variant; `-DSENSORIUM_SEMS=0` gives the standard one.
- **Firmware update from the web page** (System tab): upload the `-ota.bin` file. Only Sensorium firmware for the same board is accepted; settings and log are kept. If the new firmware reboots more than 3 times within 90 s of starting, the device goes back to the previous one. Signed updates are planned.
- English by default; one extra language file can be loaded (Italian included).

### Supported sensors

| Family | Chips | Notes |
|---|---|---|
| Temperature / humidity | SHT3x, SHT4x, AHT20 | dew point and absolute humidity computed |
| Thermocouples | MCP9600 / MCP9601 | type K, up to 8 on the same bus (0x60–0x67) |
| Light | BH1750, VEML7700 | |
| Voltage / current | INA219 | power and energy computed |
| Analog | ADS1115 | 4 channels; use gain/offset to convert to your unit (pH, 4–20 mA…) |

Coming next: BME280, MQTT with Home Assistant discovery, WebSocket live data, signed OTA updates, microSD logging, more boards.

## What people use it for

Sensorium is for when you only need to **observe**: measure, log, chart,
understand. It does not switch anything on or off.

- **Plants**: cacti and succulents in winter, greenhouses, cold frames, seed
  starting, grow tents.
- **Cellars and basements**: humidity creeping up, mould risk, the wine
  cellar, things stored downstairs.
- **Curing and drying**: cured meats and cheese, wood, resin, paint and
  varnish in the workshop (dew point vs. surface temperature).
- **Animals**: terrariums, vivariums, egg incubators, beehives, the chicken
  coop in winter.
- **Food and drink**: homebrew fermentation, sourdough proofing, fridge and
  freezer checks with a thermocouple.
- **Storage**: 3D-printer filament dry boxes, musical instruments, books,
  photos and archives.
- **Home and technical**: before/after an insulation job or new windows,
  electrical cabinets and racks, a radiator or a heat pump flow and return
  with thermocouples, a small solar panel with the INA219.
- **In the field**: on a power bank for remote logging, display and Wi-Fi off
  to save power, back on with a touch; download the data when you are home
  (planned, see the roadmap). A battery headless version that sleeps between
  samples and can be left days in a field with no coverage is planned too.
- **Education and research**: school and university labs, theses,
  preliminary studies, field biology. Plants and pH in the lab, a sealed
  logger on the sea bed or in a stream (offline: radio does not travel through
  water, you retrieve it and download). Within the limits described in
  "Accuracy and intended use", many studies do not need more.
- **Troubleshooting**: put it there for a few days and look at the chart.
  Sensorium was born this way, to find out why a polyurethane resin made
  bubbles.

## Hardware support

- **LCDWiki E32R28T / E32R28T-1** (orange, USB-C only, "2.8\" LCD Display
  ESP32-32E" on the back): chosen in the installer. No light sensor and no
  I²C connector: sensors go on the SPI connector (see *Wiring*), so the
  microSD cannot be used and the log stays in the internal flash.
- **ESP32-2432S028R (CYD 2.8")**, both versions: the original with micro-USB
  (ILI9341) and the newer one with micro-USB **and** USB-C (usually ST7789,
  inverted colours). The display controller is detected at runtime, and the
  installer checks colours and orientation with you. On the dual-USB version
  both ports go to the same USB-serial chip as far as we know; use whichever
  your cable fits.
- The CYD is a convenient, cheap and widely available board, **not the
  optimal hardware** for every job (for example long battery runs: it draws
  milliamps even in deep sleep). A dedicated Sensorium board may follow, in its own repository.
- **Other ESP32 boards (headless)**: planned. Same firmware, no display,
  configurable I²C pins, set up over serial or Wi-Fi.
- **Other boards with an ESP32 and a display**: added one by one, once the
  display controller and the pin mapping are known. Board reports are welcome:
  open an issue with the `@HW` line from the installer.

## Is Sensorium the right tool for you?

An honest comparison with well-known open-source firmwares, so you can tell
quickly whether you are in the right place. They are excellent projects:
for many jobs one of them is the better choice.

| | Sensorium | ESPHome | Tasmota | ESPEasy |
|---|:-:|:-:|:-:|:-:|
| Long-term log stored on the device, CSV export | ✅ | ❌ ¹ | 🟡 ² | 🟡 ³ |
| History charts in the device web page | ✅ | ❌ ¹ | 🟡 ² | ❌ |
| Works standalone, no server or Home Assistant | ✅ | 🟡 | ✅ | ✅ |
| No YAML, no compiling: one binary, set up from the browser | ✅ | ❌ | ✅ | ✅ |
| Web installer with guided hardware test (display, touch, sensors live) | ✅ | ❌ | ❌ | ❌ |
| Ready-made touch display UI, nothing to configure | ✅ | 🟡 | 🟡 | 🟡 |
| Automatic I²C sensor detection | ✅ | ❌ | ✅ | ❌ |
| Calibration (gain/offset) and thresholds per channel | ✅ | ✅ | 🟡 | ✅ |
| Stuck-sensor recovery, including power-cycling the sensors | ✅ | 🟡 ⁴ | 🟡 ⁴ | 🟡 ⁴ |
| Number of supported sensors and devices | 🟡 a few | ✅ hundreds | ✅ hundreds | ✅ hundreds |
| Supported boards | ❌ ESP32 CYD only (more planned) | ✅ ESP32 family, ESP8266, RP2040, nRF52, BK72xx, RTL87xx | ✅ ESP32 family, ESP8266 | ✅ ESP32 family, ESP8266 |
| Relays, lights, motors, switches (control) | ❌ not planned: it is a logger | ✅ | ✅ | ✅ |
| On-device automations / scripting | ❌ | ✅ | ✅ | ✅ |
| Home Assistant integration | 🕓 MQTT discovery | ✅ native API | ✅ | 🟡 |
| OTA updates | 🕓 | ✅ | ✅ | ✅ |
| Battery / deep sleep | 🕓 | ✅ | ✅ | ✅ |
| BLE, Zigbee, IR and other radios | ❌ | ✅ | ✅ | 🟡 |
| Maturity, community, years of field use | ❌ brand new | ✅ | ✅ | ✅ |

✅ yes · 🟡 partly, or with some work · ❌ no · 🕓 planned

1. Designed to let Home Assistant keep the history.
2. Possible with scripting (Berry / Scripter), not built in for sensor data.
3. Cache Controller stores samples on flash; CSV export through a helper page.
4. Can be built with automations or rules.

In short:

- You want a logger on the bench in ten minutes, with a display, charts and a
  CSV, without Home Assistant or a server: **Sensorium**.
- You want devices deeply integrated in Home Assistant, or to control things:
  **ESPHome**.
- You want to reflash off-the-shelf smart plugs, relays and lights, or you
  like rules and scripting on the device: **Tasmota**.
- You want a general-purpose sensor node with rules, also on ESP8266:
  **ESPEasy**.

Checked in November 2026 to the best of my knowledge. Projects evolve: if
something here is wrong or outdated, please open an issue and it will be fixed.

## Accuracy and intended use

Sensorium is a quick, cheap "lab-grade-ish" logger: good enough to understand
what is going on, not a certified measuring instrument.

- Accuracy is the accuracy of the sensor you plug in, nothing more. Typical
  datasheet figures: SHT3x/SHT4x about ±0.2 °C and ±2 %RH, AHT20 about
  ±0.3 °C and ±2 %RH, thermocouples with MCP9600 about ±0.5 °C typical
  plus the tolerance of the thermocouple itself (class 2 type K: ±2.5 °C).
  Check the datasheet of your exact part.
- Perfect for "how do temperature and humidity behave overnight in the
  workshop", trends, comparisons, finding the cause of a problem within a
  degree or half a degree.
- Not suitable when you need traceable calibration, legal metrology,
  certificates, or physics-experiment precision.
- Per-channel gain/offset lets you correct against a reference, but that does
  not turn it into a calibrated instrument.
- Alarms are informative only. Sensorium is not a safety device: do not use it
  to protect people, medical equipment or critical processes.

## Wiring

Use a JST 1.25 mm 4-pin cable from **CN1** to your sensor (or to a Qwiic/STEMMA QT adapter).
CN1 pin order is GND, IO22, IO27, 3.3V. Default: **SDA = IO27, SCL = IO22**. If your cable swaps them, enable *Swap SDA/SCL* in the settings.

Do **not** use the pin labelled IO21 on the P3 connector for I2C: on most CYD boards it drives the display backlight.

**LCDWiki E32R28T**: no I²C connector. Use the SPI connector: **SDA = IO27** (marked CS), **SCL = IO18** (marked SCK), and 3.3V / GND from the 3-pin port (3.3V, IO35, GND). The microSD shares those pins and cannot be used.

## Stuck sensors, sensor power and watchdog

Every sensor is checked on each sample: *ok*, *error* (answers but the data is wrong) or *missing* (does not answer at its address). A failing sensor is recovered in steps: bus unlock (9 clocks + STOP) and driver re-init, twice; then, if a **power pin** is configured, all sensors are switched off and on (at most once a minute). SDA and SCL are held low while the power is off, so the sensors are not half-powered through the pull-ups.

Network sources (SEMS+) show *waiting* until their first data arrives, with the reason next to them; they are not counted as errors and do not trigger the data watchdog.

Power pin options on the CYD 2.8": GPIO4, 16 or 17 (on the E32R28T: GPIO22, 16 or 17) (the RGB LED pins: solder a wire to the LED side, that colour of the LED is then unused) or GPIO1 (TX: the serial port is then disabled). A GPIO can supply a few mA, enough for most I2C sensor boards; for more, drive a P-MOSFET.

The **watchdog** (off by default) restarts the board if no sensor gives valid data for N minutes, or if the configured WiFi stays down for N minutes. It is separate from the internal hang watchdog, which is always on.

## Build from source

- Arduino IDE 2 or arduino-cli, **esp32 core 3.3.0 or newer**
- Libraries: **LovyanGFX** (1.2.x), **ArduinoJson** (7.x)
- Board: *ESP32 Dev Module*. Partition scheme: choose **Minimal SPIFFS (1.9MB APP with OTA)** — it is only used for the size check; the real table is `firmware/logger/partitions.csv` (two 1.625 MB OTA slots + 640 KB LittleFS) and is applied automatically.
- `./release.sh` builds the firmware and the merged image for the web installer.

## Web installer

Online: https://www.andreacolma.it/projects/sensorium/install/ (Chrome or Edge on a desktop computer).

`installer/` is a self-contained static site: copy the whole folder to any HTTPS web server (an `.htaccess` for Apache is included). ESP Web Tools and the QR code library are bundled in `installer/vendor/`, so the page makes no third-party requests. For testing, serve it from `localhost`:

```
cd installer && python3 -m http.server 8000   # then open http://localhost:8000
```

## Roadmap

See [docs/ROADMAP.md](docs/ROADMAP.md).

## More info

Project page, articles and updates: https://www.andreacolma.it/projects/sensorium

## Logo

`assets/` holds the logo in every theme. The wordmark is Allura (SIL Open Font License 1.1) converted to outlines with `tools/make_logo.py`, so it needs no font at runtime.

## License

Apache License 2.0 — see `LICENSE` and `NOTICE`. If you redistribute this project or a derivative, keep the `NOTICE` file.
