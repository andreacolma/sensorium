# Sensorium roadmap

Rough order, not a promise. Items further down are further away.

## Next (v1 scope)

- WebSocket live stream (in addition to REST)
- MQTT + Home Assistant discovery
- Signed online OTA, daily update check with privacy-friendly install counting (no IDs)
- microSD logging (optional)
- BME280 driver
- ESP32-S3 board profile (larger displays)

## Later

- Battery mode (deep sleep, battery voltage measurement)

## Far future (keep in mind while designing)

### Companion app (Android / iOS)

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

### Remote nodes over WireGuard

Reach nodes on remote sites through a WireGuard tunnel (much lighter than
OpenVPN and a good fit for a microcontroller).

- Existing libraries: `WireGuard-ESP32-Arduino` (ciniml) targets arduino-esp32
  2.x; it does not build on 3.x as is (old `tcpip_adapter` API), forks ported to
  `esp_netif` exist. Needs evaluation, or a small port of our own.
- Requirements: correct time before the handshake (NTP is already there), a
  peer config (private key, peer public key, endpoint, allowed IPs, keepalive)
  set from the web UI / installer, keys never exported in config backups.
- RAM and flash cost to measure on the CYD (no PSRAM).
- mDNS does not cross the tunnel: the companion app adds remote nodes by
  tunnel IP.
- Alternative for read-only remote data: MQTT over TLS to a broker, no VPN.
