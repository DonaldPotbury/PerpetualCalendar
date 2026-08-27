# Build guide

## Mechanical arrangement

Use three annular rings on a common center, running in shallow printed or laser-cut guide channels. The face template is 300 mm diameter and leaves 4 mm clearance between rings.

| Ring | Outside / inside diameter | Labels | Suggested internal gear |
| --- | --- | ---: | --- |
| Day | 294 / 224 mm | 31 | 160 teeth, module 0.8 |
| Month | 216 / 156 mm | 12 | 120 teeth, module 0.8 |
| Weekday | 148 / 88 mm | 7 | 80 teeth, module 0.8 |

The listed gears are a starting point, not a requirement. Pair each ring’s internal gear with a printed pinion on its own 28BYJ-48 shaft. Choose a pinion large enough for good engagement and put a small amount of backlash into the outer guide. Whatever the final ratio is, measure its resulting output-shaft steps per *ring* revolution and enter that value in the corresponding `stepsPerRingRev` field in the firmware.

Keep the motor and gears behind the face. Add three radial windows or narrow pointers on a fixed bezel rather than trying to rotate the whole front panel. The SVG uses a top-center datum; set all three index positions to their first labels at that datum.

## Indexing magnets and Hall sensors

Embed one diametrically magnetized 3–5 mm neodymium magnet in the inner rim of each ring. Mount the matching Hall sensor on the fixed chassis, directly behind its ring and away from the other magnets. Rotate the three sensor locations a few degrees apart so the magnets cannot pass a neighboring sensor.

The supplied firmware assumes:

- the Hall sensor pulls its output **LOW** when the index magnet is present;
- index = Day 1, January, and Monday;
- forward motor rotation advances the labels in their normal order; and
- a 28BYJ-48 needs `4096` half-steps per motor output-shaft revolution before external gearing.

If a ring moves the wrong way, swap the `forward` argument in `moveToSlot()` calls or reverse the IN1–IN4 order for that motor. Do not reverse only two wires; the ULN2003 step sequence uses all four coils.

During homing, the motor first clears an already-active magnet, then finds its leading edge. The corresponding ring’s `homeOffsetSteps` value lets you move from this repeatable edge to the exact visual center of the index label. Use positive or negative offsets as required.

## Wiring

Use a separate 5 V supply for the three ULN2003 boards. Tie its negative terminal to ESP32 GND. The ESP32 is only a logic source; do not draw motor current from its 5 V/USB pin.

| Function | ESP32 GPIO | Notes |
| --- | ---: | --- |
| Day ULN2003 IN1–IN4 | 13, 14, 16, 17 | 4 outputs |
| Month ULN2003 IN1–IN4 | 18, 19, 21, 22 | 4 outputs |
| Weekday ULN2003 IN1–IN4 | 23, 25, 26, 27 | 4 outputs |
| Day Hall output | 32 | `INPUT_PULLUP` |
| Month Hall output | 33 | `INPUT_PULLUP` |
| Weekday Hall output | 34 | input-only; fit an external 10 kΩ pull-up to 3.3 V |

For common A3144 modules: VCC to 3.3 V, GND to GND, OUT to the listed GPIO. If using bare open-collector sensors, add the pull-up resistors. Never feed a 5 V sensor output into ESP32 GPIO.

## Calibration

1. With power off, place every ring so the first label is at the top pointer.
2. Position its magnet over its Hall sensor and record the direction the motor must turn to advance the label order.
3. Upload the firmware and observe the homing cycle.
4. If the first label does not finish at the pointer, adjust that ring’s `homeOffsetSteps` by small amounts, upload, and retry.
5. Command a full cycle and measure the accumulated alignment error. Update `stepsPerRingRev` (one value per ring) until the label returns exactly to the pointer.

The 31-position day ring is the most sensitive: one display position is roughly one thirty-first of a revolution. A ring that is off by only 31 steps over a full revolution will visibly drift by about one day division.

## Power and reliability

- Give the 5 V motor supply 2 A or more, with a 470–1000 µF electrolytic capacitor near the ULN2003 boards.
- Use a 100 nF ceramic capacitor at the ESP32 supply and keep sensor wires away from motor wiring.
- The sketch releases motor coils after each move. The rings must be mechanically low-friction and not back-drive under their own weight.
- Re-home at boot and after any detected move failure. An optional daily re-home can be added if vibration is a concern.
