# App API (WiFi)

For the companion apps. Classic ESP32 boards talk to the apps over WiFi only;
Bluetooth (BLE) will exist only on ESP32-S3 boards, with the same data model.
API version: `1` (independent from the firmware version: apps read `api` and `caps`).

## Discovery

mDNS service `_sensorium._tcp`, port 80, TXT records: `id`, `name`, `fw`,
`variant` (standard/net), `board`, `api`.

## Endpoints

| Method | Path | Auth | What |
|---|---|---|---|
| GET | `/api/v1/info` | no | identity (id, name, fw, variant, board), time, uptime, sample period, `caps`, channels |
| POST | `/api/v1/pair` | admin password in body | `{"pass":"…","name":"Andrea's phone"}` → `{"token":"<32 hex>","id","name"}`. After 5 wrong passwords: 60 s pause (HTTP 429). Up to 4 apps (HTTP 409 when full) |
| GET | `/api/v1/apps` | yes | paired apps: index, name, pairing date (never the token) |
| POST | `/api/v1/apps/revoke` | yes | `{"i":0}` revokes one app |
| GET | `/api/v1/stream` | no | Server-Sent Events: `event: data` with `{"t":epoch,"ch":[…]}` at every sample, `: ping` every 15 s. Up to 3 listeners (HTTP 503 when busy) |
| GET | `/api/v1/log.csv?since=<epoch>` | no | log lines from that time on, plus header lines; `&f=old` for the archive |
| GET | `/api/v1/history` | no | last 24 h per channel (chart buckets) |
| GET | `/api/v1/state` | no | current values |

"Auth: yes" accepts either the admin login (HTTP Basic, user `admin`) or
`Authorization: Bearer <token>` from pairing. Tokens are revoked from the web
page (System → Paired apps). Reading data is free on the local network, as in
the web page; changing settings needs auth.

`caps.events` becomes `true` when event marks are implemented (read and mark
from the app).
