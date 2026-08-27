# Change log

## 2026-08-27 — Initial perpetual-calendar implementation

### Added

- ESP32 firmware in `firmware/PerpetualCalendar.ino`.
  - Drives independent day (31-position), month (12-position), and weekday (7-position) rings with three 28BYJ-48 steppers and ULN2003 drivers.
  - Homes every ring using an active-low Hall-effect index sensor and an embedded ring magnet.
  - Uses absolute, rounded slot positions to distribute fractional motor steps across each ring revolution.
  - Retrieves local time from `pool.ntp.org`, applies the configurable POSIX `TIME_ZONE` rule, re-syncs every 15 minutes, and only moves rings when the date changes.
  - Releases motor coils after movement and reports missing or permanently asserted Hall sensors over serial.
- A static, 300 mm printable face template at `mechanical/calendar-face.svg`.
  - Includes all 31 days, 12 months, and 7 weekdays on concentric rings.
  - Marks a fixed top pointer/index datum and shows the intended center label.
- `docs/build-guide.md`, including the bill of materials, proposed ring and gear dimensions, magnet/sensor placement, GPIO wiring, calibration procedure, and power/reliability notes.

### Changed

- Expanded `README.md` from a title-only file into the project overview and quick-start guide.
  - Documents the three display rings, required electronics, project layout, and firmware configuration.
  - Clarifies that the controller uses NTP (Network Time Protocol).

### Verification

- Confirmed `mechanical/calendar-face.svg` is well-formed XML with `xmllint`.
- Ran `git diff --check` with no whitespace errors.
- Firmware has not been compiled against an ESP32 board in this workspace because Arduino CLI is not installed.
