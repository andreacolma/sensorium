# Sensorium roadmap

Rough order, not a promise. Items further down are further away.

## Next (v1 scope)

- WebSocket live stream (in addition to REST)
- MQTT + Home Assistant discovery
- Signed online OTA, daily update check with privacy-friendly install counting (no IDs)
- microSD logging (optional)
- BME280 driver
- Headless profile for any ESP32 board: no display, I2C pins set in the
  config, LED/LDR optional, setup over serial (installer) or AP
- More CYD-style boards: table of display controller, SPI and touch pins,
  backlight, LED, I2C connector per board, selected at install time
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

### Remote access through a relay ("Sensorium Cloud")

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

To decide
- Business model: free tier on the official relay; paid above a
  threshold of nodes or traffic (retention, push rate, alerts by email/push).
- Data retention on the relay (e.g. 7 days free), rate limits, abuse
  protection, account or no-account model.
- GDPR / privacy policy for the official relay (simpler with end-to-end
  encryption).

### Remote nodes over WireGuard (dropped)

Considered and set aside in favour of the relay above. Notes kept for
reference: `WireGuard-ESP32-Arduino` targets arduino-esp32 2.x and does not
build on 3.x as is; forks ported to `esp_netif` exist.
