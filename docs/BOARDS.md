# Boards, firmware families and profiles (design, decided 2026-12-08)

Not implemented yet. Goal: support more boards (ESP32-S3 in particular) without
a huge firmware and without running out of flash on the classic ESP32.

## Three levels

| Level | What it is | Who chooses |
|---|---|---|
| Chip family | one firmware for ESP32, one for ESP32-S3 | the installer, automatically (ESP Web Tools picks the build by chipFamily) |
| Variant (classic ESP32 only) | standard, or with network sources ("net") | the user, with one plain-language question |
| Board profile | pins, display, touch, onboard sensors, preset | detected by the firmware, confirmed by the user |

- **Classic ESP32** (CYD, 4 MB flash, 1.625 MB app slots): stays lean, keeps
  the standard / net choice.
- **ESP32-S3** (boards usually 8 or 16 MB flash): own partition table with
  3-4 MB app slots, **one full variant only**: all S3 boards, all S3 displays,
  network sources. No variant question.
- **Board profiles are data, not code**: a small file (pins, display type,
  touch, onboard sensors, recommended preset) written by the installer. A new
  board that uses an already supported display and sensors needs only a new
  profile, no new firmware. Code grows only for a new display or sensor type.

## What the user sees

1. **Install**: one button. Only on a classic ESP32 one question, in terms of
   use, not technical ones:
   > What do you want to record?
   > - Only the sensors connected to the board *(recommended)*
   > - Also data from the internet, e.g. a GoodWe solar plant
2. **Board detection**: after flashing, the firmware tries the known boards
   (onboard I2C chips at the board's pins, display ID on the CYDs). The
   installer shows a card with photo and name, "Is it this one?" with
   [Yes] / [No, I choose]. "I choose" opens a gallery with photos and the
   details that tell boards apart (connectors, screen shape), plus "Other
   ESP32 board without display" and "Other ESP32-S3 board without display".
3. **One-shot setup**: the profile brings the onboard sensors already enabled
   and named, the recommended preset, and the external sensor connection.
   An onboard RTC becomes the time source. Then the usual display and touch
   tests.

## First S3 board: Waveshare ESP32-S3-LCD-2.8C

ESP32-S3R8, 16 MB flash, 8 MB PSRAM, round 2.8" 480x480 display, QMI8658
IMU, PCF85063 RTC (rechargeable backup cell header), TF card, LiPo charger,
I2C on GPIO15 (SDA) / GPIO7 (SCL). Display controller, interface and touch to
be checked on the schematic before writing code.

Work needed:
- display driver (likely RGB parallel, S3 only);
- **round UI**: circular safe area, pages and charts redesigned for a circle
  (the longest part);
- onboard sensors as normal drivers: QMI8658 (vibration, tilt), PCF85063
  (time source), battery voltage;
- microSD logging (already in the roadmap) makes sense here first.

## Order of work

1. Infrastructure: chip families, S3 partition table, board profiles, board
   detection, CYD profiles for the boards already supported.
2. Waveshare ESP32-S3-LCD-2.8C.

No intermediate releases: build when a coherent set is ready.

## Website

- Gallery of supported devices (photo, name, display, onboard sensors, link to
  buy where useful).
- Form to request support for a specific board.
- Suggestion to donate the device you want supported, since a board must be
  in hand to be supported properly:
  - cheap boards: Amazon / AliExpress wish list, one person buys the item;
  - expensive boards: a shared collection with a goal per board (to choose:
    Open Collective with a fiscal host, where the board is bought and then
    reimbursed against the receipt). Check with an accountant before.
