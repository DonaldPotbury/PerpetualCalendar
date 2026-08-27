# Perpetual Calendar

An ESP32-controlled perpetual calendar with three independently rotating, concentric display rings:

| Ring | Positions | Home/index position |
| --- | ---: | --- |
| Outer | 31 days (1–31) | 1 |
| Middle | 12 months | January |
| Inner | 7 weekdays | Monday |

Each ring is driven by a 28BYJ-48 stepper through a ULN2003 board and has one small magnet embedded near its inside edge. A fixed Hall-effect sensor detects that magnet, giving the controller a repeatable index position. The controller connects to Wi-Fi, obtains local time with NTP, and advances the rings when the displayed date changes.

## Project contents

- `firmware/PerpetualCalendar.ino` — ESP32 Arduino firmware.
- `mechanical/calendar-face.svg` — 300 mm printable front-face/layout drawing. It is a visual template; use it as a guide when modeling or laser-cutting rings.
- `docs/build-guide.md` — bill of materials, geometry, wiring, calibration, and assembly notes.

## Hardware

- ESP32 development board
- 3 × 28BYJ-48 5 V steppers and ULN2003 driver boards
- 3 × digital Hall-effect switches (A3144-style, open collector) and 3 × 3–5 mm neodymium magnets
- A regulated 5 V supply rated for at least 2 A (power motors from this supply, **not** from the ESP32 USB rail)
- Shared ground between the ESP32, Hall sensors, and motor supply

The example uses 4096 half-steps per output-shaft revolution. Measure and set each ring’s `stepsPerRingRev` value for your assembled ring/gear ratio before final use; the calibration workflow is in the build guide.

## Firmware setup

1. Open `firmware/PerpetualCalendar.ino` in Arduino IDE with the ESP32 board package installed.
2. Fill in `WIFI_SSID`, `WIFI_PASSWORD`, and `TIME_ZONE`.
3. Confirm the GPIO assignments against your board and wiring.
4. Upload. On boot, every ring homes to its Hall sensor, then moves to today’s date.

The firmware re-synchronizes NTP every 15 minutes and checks the date every 10 seconds. It only moves a ring when its required position changes.

> `NTP` is the Network Time Protocol; it is the correct acronym for the date/time service.
