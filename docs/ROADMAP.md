# Sensorium roadmap

Rough order, not a promise. Items further down are further away.

## Next (v1 scope)

Done in v0.4.2, from the first real-user test (v0.4.1, Windows): board
choice in the installer (CYD and LCDWiki E32R28T profiles), touch calibration
with "Start over", tap checks and saving only after the free test (also on the
device), per-colour LED test saved in the config, "no light sensor" answer and
detection, flash log duration estimate, help for cables and the CH340 driver.
Still open: photos of the boards in the installer (for now the board step identifies them by the code and silkscreen printed on the back; photos only of boards we own), status colours chosen
among the working LED colours (the firmware has no LED status yet).

Done in v0.5.0: BOOT access screen (1.5-5 s: QR of the device network, then of the
page address; admin password shown only in "lab (open)" mode, "field (closed)" is
the default), choice in the web settings and in the installer, separate AP
password (network only) from the admin password, admin password reset over USB from
the installer start page (configuration kept), printable summary (A4, black logo,
QR codes, warning, optional WiFi password with confirmation), extra WiFi networks
in the installer, display flicker fix (changed parts drawn off-screen and pushed in
one go). BOOT held 6 s still starts the touch calibration on the device.
Note for upgrades: the device network (AP) now has its own password, shown on the
setup screen, with BOOT and in the summary.
Fixed after v0.5.0 (in the next build): on the BOOT access screen the "admin password
required" line wraps instead of being cut off.

- Display idle: after N minutes without touches (0 = never) the backlight goes
  off or down to a set % (choice: off / dim to X%). The first touch only wakes
  the display, it does not change page; BOOT also wakes it. Decided: option
  "wake on warning/alarm" (the display turns on by itself and shows the page with
  that channel when a channel enters warning or alarm). Settings in the web
  page (Display) and in the installer presets. Page lock already exists:
  "Page every (s)" = 0 keeps the current page (touch still changes it)

- Experience details (decided 2026-12-31):
  - display: trend arrow next to each value (last 10-15 min); today's min/max
    under the value; "big value" page (one channel full screen); night dimming
    by time window (useful on boards without a light sensor); progress bar on
    the display during web OTA updates (no other toasts)
  - status page can be left out of the page rotation (option)
  - web page: title and favicon with the device name and palette; "?" help next
    to the less obvious settings (gain/offset, thresholds, watchdog...); clear
    placeholders ("waiting for the first data", "device not reachable for 2 min");
    "About" section (version, uptime, credits, link to the project page)
  - alarm beep from the speaker: optional, adjustable volume
  - event marks: up to 5 events with custom names, edited in the web page
    (e.g. "window opened", "resin changed", "photo"). When at least one event is
    defined, a marked touch area appears in a corner of every page (an "!" in a
    circle, drawn with lines: no image in memory); a press of about 1 s there
    opens the list of the named events as big buttons (cancel included); with a
    single event defined it marks it directly. Touches elsewhere work as usual.
    Optional external button on a free GPIO (e.g. IO35 on the E32R28T port or
    on the CYD): a press does the same as the touch area. The on-screen area is
    a separate option: with a GPIO button it can be turned off (marks only from
    the button), so the screen stays clean. A short confirmation
    on screen with "undo" for 10 s. The mark is written in the log (CSV column
    "event") and drawn as a vertical line on the display and web charts; also
    from the web page/API and, later, from the apps and external buttons (same
    idea as "mark" on the dive recorder)
  - not doing: tap ripple (MCU load), animated boot (memory, boots in a moment),
    installable web app (native apps planned), chart image download (in the apps),
    use-case icons (image memory taken from the log), hidden tribute (only if
    agreed with the band)

- Companion apps, phase 1 (in the sources, next build): mDNS discovery with TXT
  records, /api/v1/info with API version and capabilities, pairing with the admin
  password -> per-app token (max 4, revocable in the web page), live stream
  (Server-Sent Events), incremental log sync (?since=epoch). See docs/APP-API.md.
  Decided: BLE only on ESP32-S3 boards; classic ESP32 boards use WiFi only.
  Event marks API when the events are implemented
- WebSocket live stream (in addition to REST; SSE already covers the apps)
- MQTT + Home Assistant discovery
- Signed OTA (manual upload from the web page exists since v0.3.2, unsigned), online update, daily update check with privacy-friendly install counting (no IDs)
- microSD logging (optional)
- BME280 driver
- Headless profile for any ESP32 board: no display, I2C pins set in the
  config, LED/LDR optional, setup over serial (installer) or AP
- More CYD-style boards: table of display controller, SPI and touch pins,
  backlight, LED, I2C connector per board, selected at install time
- ESP32-S3 family and board profiles: see [BOARDS.md](BOARDS.md) (decided,
  not implemented). First S3 board: Waveshare ESP32-S3-LCD-2.8C (round).

## Later

- More network sources on the same model as GoodWe SEMS+ (v0.4.0): local
  GoodWe UDP, Shelly, Modbus TCP meters, another Sensorium node.
- SEMS+: verify the portal certificate (CA in firmware), history backfill
  with `statistics`, monthly and yearly totals.

### Battery and field use

Two levels, from simple to extreme.

**1. Power bank mode (CYD, display kept)**
- Display off after a timeout, back on with a touch. Logging never stops.
- Wi-Fi on/off switch on the display (and in the web page). With Wi-Fi off
  the node only measures and logs.
- Back home: switch Wi-Fi on, download the CSV.
- Watch out: many power banks switch themselves off below a minimum load
  (often 50-100 mA). With display and Wi-Fi off the CYD may fall under it.
  Recommend power banks with a low-current / always-on mode, or an optional
  "keep-alive" load pulse; to be measured.

**2. Field logger (headless, on battery, no coverage)**
- Left in a field for days: wake every 1-10 min, measure, store, deep sleep.
  Wi-Fi off the whole time.
- A push button wired to a GPIO (RTC-capable, ext0 wake-up) wakes the node with
  Wi-Fi on: AP or home network, download everything, then back to sleep mode.
- Samples buffered in RTC memory and written to flash in batches (fewer flash
  writes, shorter wake time).
- Timekeeping: the ESP32 internal RC clock drifts a lot during deep sleep.
  Support an I2C RTC (DS3231, also on Qwiic/STEMMA QT boards), or a 32 kHz
  crystal where the board has one; otherwise timestamps are corrected when
  time comes back (NTP / browser) and flagged as estimated.
- The CYD is not a good deep-sleep board (USB-serial chip, regulator, LEDs:
  milliamps in sleep). For long field runs use a bare ESP32 board with a
  low-quiescent regulator. Rough idea, to be measured: ~1 s awake every
  10 min plus ~10-20 uA in sleep is months on a 2000 mAh cell; on a CYD the
  same cell lasts days.
- Battery voltage measurement (ADC divider or INA219) logged as a channel,
  low-battery stop before the cell is damaged.

### Research and education

- CSV metadata header for traceability: node name, firmware version, sensor
  model and address per channel, calibration gain/offset, sample and log
  interval, time source. A file must explain itself months later.
- Candidate drivers for water and field work: MS5837 (depth/pressure +
  temperature, I2C), Atlas Scientific EZO circuits (pH, ORP, dissolved oxygen,
  conductivity, I2C mode), DS18B20 waterproof probes (1-Wire, not I2C).
- pH: temperature compensation and two/three-point calibration wizard;
  document probe drift and biofouling in long immersions.
- Guide: sealed enclosure, desiccant, condensation, offline retrieval.

#### Requested by a marine biologist (first real research user)

- **Analog sensor profiles** (salinity first, then pH, ORP, generic 0-3.3 V
  or 4-20 mA): a user-defined channel on an ADS1115 input with name, unit,
  multi-point calibration (2-3 standard solutions, linear or polynomial),
  optional temperature compensation from another channel, and a formula
  preset. Profiles are files: saved, exported, shared, reused on other nodes.
  Calibration wizard: "put the probe in solution A, press capture".
  - Salinity: conductivity probe, temperature-compensated (about 2 %/°C),
    converted to practical salinity (PSS-78). Seawater is about 50 mS/cm: use
    a high-range (K=10) probe and a board with AC excitation. Probes in the
    same water need galvanic isolation, or they disturb each other (EC + pH).
- **Capture sessions** for short surveys: start / stop, or a fixed burst of
  N seconds at a higher rate (e.g. 1-10 Hz). Each capture gets a number, a
  time and an optional label; saved with a capture-id column (or one CSV per
  capture), listed and downloadable separately. Continuous logging can go on
  at the normal rate in the meantime.
- **External button**, because the touch screen is unusable underwater:
  configurable GPIO, debounced. Short press: start / stop capture; long press:
  mark an event.
- **Feedback through a clear housing**: the display stays visible, so it is
  the main feedback. A dedicated "capture" page: large REC indicator,
  capture number, elapsed time, live values in large digits, battery, time.
  Touch locked while in the field (water and pressure can cause false
  touches); unlock with the button. An extra LED on a configurable GPIO (and
  the buzzer where the board has one) as a secondary signal.
  - Through a sealed enclosure without holes: a reed switch or Hall sensor
    inside, operated by a magnet outside.
- **Both kinds of profile are wanted**: calibration profiles for the analog
  sensors and vertical profiles below.
- **RTC mandatory in this mode**: underwater and in the field there is no
  NTP, so timestamps come from a battery-backed RTC (DS3231 or the board's
  own, e.g. PCF85063). Without a valid RTC time the capture mode warns
  clearly and marks the data as "time not reliable".
- **Vertical profiles (CTD-style)**, with a depth sensor (MS5837): a capture
  during descent / ascent, plotted as salinity and temperature vs depth.
- **Export for comparison with other instruments** (the researchers do the
  matching themselves; e.g. a Suunto dive computer, others may use other
  instruments): raw capture with timestamp, pressure, depth, temperature,
  conductivity, salinity; plus the profile binned by pressure (e.g. every
  0.5 or 1 dbar) with the number of samples per bin. Plain CSV, clear
  headers with units, metadata header. No import or comparison in Sensorium.
- **Bluetooth LE for field work** (on a boat, far from any network): AP mode
  works but is slow to use, so the companion app talks BLE:
  - status at a glance: battery, RTC time, free storage, last capture;
  - start / stop / label captures, mark events;
  - list captures and download them to the phone (small files);
  - set the clock from the phone (RTC);
  - change the most common settings.
  - Notes: BLE adds code and RAM, so it fits the ESP32-S3 family first (and
    S3 supports the faster 2M PHY); on the classic ESP32 to be evaluated
    against the 1.625 MB slot.
  - Users have both iPhone and Android, and Web Bluetooth does not work in
    Safari on iPhone: native apps for both, from one cross-platform codebase.
- **Spectral light: AS7343 driver** (ams-OSRAM, I2C 0x39, about 380-1000 nm,
  13 light channels + flicker; Qwiic/STEMMA QT breakouts from SparkFun,
  Adafruit, Pimoroni). Column headers carry each channel's centre wavelength
  for the exact sensor model (e.g. "F3 480nm"); AS7343 and TCS3448 are kept
  as separate drivers/models, never mixed in one column (their channel
  centres differ; normalising between sensors is up to the researchers).
  Log the raw counts of every channel together with gain and integration
  time, so the data can be compared later; optional
  normalised values. Notes for the guide: the readings are relative unless
  the sensor is calibrated; the clear housing changes the spectrum (many
  plastics cut UV), so calibrate with the housing on; a diffuser may be
  needed. Readings tied to captures and to button events, so a photo taken at
  that moment (phone/camera clock set from the same time) can be matched.
  The newer TCS3448 (address 0x59) could share the driver.

#### Hardware for field research

The dive hardware (wrist or belt unit, housing, custom board) is a separate
project, outside Sensorium. Sensorium provides the firmware functions above
(captures, profiles, Hall buttons, RTC, BLE, export) so that hardware can use
them.

### Dedicated Sensorium board

Separate repository (`sensorium-board`): KiCad sources, Gerbers, BOM and
pick-and-place, with links to order it ready-made. Firmware stays here, the
board becomes one more board profile.

- Low-quiescent regulator, battery charger and fuel gauge, RTC with backup,
  microSD, two or more Qwiic/STEMMA QT connectors, switched sensor power,
  wake/Wi-Fi button. Fits a standard sealed enclosure.
- Real RTC, temperature compensated (TCXO), so time stays right in the cold
  and over long runs. Candidates: DS3231SN (about ±2 ppm 0-40 °C),
  RV-3032-C7 (lower backup current). To be compared on datasheet and bench.
- Generous RTC backup cell: CR2450 (about 600 mAh), holder on the top side.
  At about 1 uA backup current that is decades; check the cell's rated
  temperature range (lithium coin cells lose capacity well below 0 °C) and
  pick one rated for -30/-40 °C.
- Cold use in general: Li-ion cells must not be charged below 0 °C, so the
  charger needs an NTC cut-off; for very cold sites consider LiFePO4 or a
  lithium primary cell (Li-SOCl2) instead of Li-ion.
- All components on the top side (single-side assembly).
- Two variants:
  - **Basic**: headless, lowest cost, field logger.
  - **Low-power with e-paper display** (about 1.5-2.9"): the screen keeps the
    last values, min/max, battery and time with zero power between updates,
    readable in sunlight. Refresh only when values change enough or every
    N minutes (a full e-paper refresh costs a few seconds and some mA);
    partial refresh where the panel supports it. Touch not needed: one or two
    buttons for page / Wi-Fi.
- Firmware: an e-paper UI is a separate, minimal page set (no animations,
  no charts at every sample), sharing the same sensor, log and config core.


### Users, roles and maintainers

Not a backdoor: every extra access is explicit, visible on the device and
revocable by the owner.

- Roles: **owner** (the customer, full control), **maintainer** (whoever
  services the device for the owner: config, sensors, firmware update, logs;
  cannot see or change the owner's password, cannot remove the owner),
  later **viewer** (read-only).
- No shared passwords: the owner never types or knows the maintainer's
  credentials, and the maintainer never knows the owner's password.
- **Handover ("affidamento") and acceptance**, two-sided consent:
  1. The owner presses "Hand over to a maintainer" (web page or display).
     The device shows a one-time code and QR, valid for about 10 minutes.
  2. The maintainer scans it with the app (or types it in the portal) and
     accepts. The maintainer's public key and name/company go to the device:
     directly on the LAN, or through the relay.
  3. The device shows "Maintained by: <name>, since <date>" (with a key
     fingerprint), and so does the owner's page.
- The maintainer logs in by key (challenge signed with their private key,
  then a session token). One key per maintainer, valid on all the devices
  handed over to them.
- End of the relationship, from either side: the owner presses "Revoke"
  (works locally, no portal needed), or the maintainer "Releases" the device.
  Handing over to a new maintainer replaces the old one.
- Email from the portal to both parties: a **summary** on handover (who,
  which devices, since when), a **notice** on revocation or release, which
  can be one-sided (unpaid fees, maintainer closing down). The notice to the
  owner says the device is no longer maintained and what to do next; the
  device page shows it too, so an owner without email still finds out.
- The portal adds the comfortable part: list of handed-over devices, bulk
  view, notification of revocations. Revocations are applied by the device at
  its next contact.
- The same handover flow, later, for transferring ownership (device sold or
  given away).
- Crypto: one key pair per device and per maintainer (ECDSA P-256, mbedTLS on
  the ESP32), same code as signed OTA.
- On-device access log: who logged in (role, local or remote, time).
- Recovery without backdoors: no recovery from the device buttons (see the BOOT QR
  item: closed means closed); reset over USB from the installer; per-device recovery
  code shown once at setup; optional owner key
  (challenge signed with the owner's private key), sharing the signing code
  with signed OTA.

## Far future (keep in mind while designing)

### Publishing to open environmental networks

Optional, opt-in support for publishing to existing citizen-science networks
(Sensor.Community, openSenseMap). Sensorium does not run a public network of
its own: its relay ("Sensorium Online", working name) stays for private and
professional use.

- Opt-in sharing, channel by channel; location rounded on request (privacy).
- Drivers needed: particulate sensors on I2C (Sensirion SPS30 / SEN5x,
  Plantower PMSA003I), UV (e.g. LTR390).
- Siting guide (height, shade, airflow, distance from walls).

### Companion app (Android / iOS)

Priority raised by field research: downloading data and operating the node
over Bluetooth LE on a boat (see "Research and education").

Open the app, it finds every Sensorium node on the local network, shows all
values together and lets the user build a simple dashboard across nodes.

- Discovery via mDNS/DNS-SD: nodes already advertise `_sensorium._tcp` with
  TXT records `fw` and `id`. Android: NsdManager. iOS: Bonjour, which needs
  `NSBonjourServices` (`_sensorium._tcp`) and the local-network permission
  prompt.
- Data via the existing REST API (`/api/v1/state`, `/api/v1/history`), later
  the WebSocket stream.
- Nodes not reachable by mDNS (other subnet, behind a VPN) are added by
  IP/hostname by hand, or imported from a node that knows its peers.
- Dashboard layout stored in the app; optional export/import as JSON.
- Likely stack: one cross-platform codebase (Flutter or similar).

Things to respect in the firmware from now on, so the app is cheap to build later:

- Keep `/api/v1/*` stable and versioned (`PROTO_VERSION`); add fields, don't rename.
- Add more TXT records when useful (`name`, `api`), keep them short.
- Read-only endpoints should be able to answer without admin login (optionally
  protected by a read token), and send CORS headers.

### Remote access through a relay (working name "Sensorium Online", final name to choose)

Reach a node from outside without VPN, open ports or port forwarding, in the
spirit of TeamViewer: the node only makes outgoing connections.

Idea
- The node publishes its data to a relay server at regular intervals
  (outgoing HTTPS). The phone app reads from the relay, never from the node.
- Default relay: andreacolma.it (free). The relay URL is a setting, so the
  service can move, or someone can run their own relay. The public docs and
  UI present the official relay; self-hosting is possible (Apache 2.0) but
  not advertised.
- Enrolment: a "Remote access" switch on the node. The node registers itself
  with the relay using its device id and a random secret. The display / web UI
  shows a QR code (relay URL + device id + key) to scan in the app. Option: the
  QR is encrypted with a user password.
- Privacy by design: values are end-to-end encrypted with a key derived from
  the pairing secret, so the relay stores blobs it cannot read. The relay still
  sees metadata for statistics: active devices, firmware versions, traffic,
  last seen.
- Remote commands later (config change, power-cycle sensors, reboot): the
  relay queues them, the node picks them up on its next push and answers on
  the following one. No inbound connection ever.

Traffic estimate (to verify)
- A full TLS handshake costs about 5-6 KB; the payload is small
  (8 channels in compact JSON is about 250-300 bytes).
- Push every 10 min with the buffered samples: 144 requests/day x ~6 KB
  = about 0.9 MB/day, about 26 MB/month per node. TLS session resumption and
  compact/binary payloads cut this a lot.
- 1000 nodes: about 26 GB/month in, under 2 requests/s on average. Fine on
  ordinary PHP/MySQL hosting.
- Live view on demand: when the app is open the relay can ask the node
  (on its next contact) to push faster for a few minutes.
- Alternative transport if a VPS is available: one persistent MQTT-over-TLS
  connection per node, much lower overhead per message.

- Maintainer access through the portal: see "Users, roles and maintainers".

To decide
- Business model: free tier on the official relay; paid above a
  threshold of nodes or traffic (retention, push rate, alerts by email/push).
- Data retention on the relay (e.g. 7 days free), rate limits, abuse
  protection, account or no-account model.
- GDPR / privacy policy for the official relay (simpler with end-to-end
  encryption), including maintainer and customer data (names, emails,
  handovers). The portal runs on andreacolma.it; "Sensorium Online" as a
  service, and when and how to charge for it, to be decided later.

### Remote nodes over WireGuard (dropped)

Considered and set aside in favour of the relay above. Notes kept for
reference: `WireGuard-ESP32-Arduino` targets arduino-esp32 2.x and does not
build on 3.x as is; forks ported to `esp_netif` exist.
