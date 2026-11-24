# Serial protocol (v1)

115200 baud, one JSON object per line. Lines that do not start with `@` are plain log text.

| Direction | Prefix | Content |
|---|---|---|
| device → PC | `@HW ` | hardware description, sent at boot and on `{"cmd":"hw"}` |
| device → PC | `@EVT ` | events and command replies, always with an `evt` field |
| PC → device | `@CMD ` | commands, always with a `cmd` field |

Most commands reply with `{"evt":"ack","cmd":"<cmd>","ok":true|false}`.

## Commands

| cmd | parameters | reply / effect |
|---|---|---|
| `hw` | – | `@HW {...}` |
| `time` | `epoch` (UTC seconds) | sets the clock if NTP has not synced yet |
| `pattern` | `p`: `corners`, `bars`, `target` (+`x`,`y`), `white`, `black`, `none` | ack with `w`,`h` (current rotation) |
| `display` | `ctrl` (`ili9341`/`st7789`), `inv`, `bgr`, `rot` (0–7, 4–7 mirrored) | applied live, shows the test pattern |
| `backlight` | – | dims and restores the backlight |
| `touch` | `on` | streams `{"evt":"touch","x","y","z"[,"sx","sy"]}` on release |
| `led` | `c`: `r`, `g`, `b`, `off` | |
| `ldr` | `on` | streams `{"evt":"ldr","v":0..4095}` every 200 ms |
| `scan` | – | `{"evt":"scan","found":[{"addr","model","desc","kind"}]}` |
| `sensors` | `sensors`: `[{"model","addr"}]`, `auto` | saves, rebuilds channels, `{"evt":"channels","ch":[...]}` |
| `live` | `on` | streams `{"evt":"live","ch":[...]}` after every sample |
| `config_get` | – | `{"evt":"config","cfg":{...}}` (no secrets) |
| `config_set` | `cfg`: partial config | merged and saved; ack has `reboot` if a restart is needed |
| `sensor_power` | – | switches the sensors off and on through the power pin (ack `ok:false` if none) |
| `touch_cal` | – | runs the 4-target calibration on the display (blocking, up to ~2 min) |
| `theme_get` | – | `{"evt":"theme","theme":{"id","pal","themes"}}` |
| `lang_set` | `lang`: language file | stored as `/lang.json` |
| `lang_reset` | – | back to English |
| `wifi` | `ssid`, `pass` [, `static`, `ip`, `gw`, `mask`, `dns`] | `{"evt":"wifi","ok","ip","mask","gw","rssi","host"}` |
| `ap` | – | access point only; ack has `ap` and `pass` |
| `done` | – | marks setup as complete, leaves test mode; ack has `pass` |
| `password` | – | ack has `pass` (USB access = physical access) |
| `reboot`, `factory_reset` | – | |

## Channel ids

`<model>_<addr hex>_<suffix>`, lower case, e.g. `sht4x_44_t`, `mcp9600_60_tc`. Ids are stable across reboots and are the keys of the `ch` section of the configuration.
