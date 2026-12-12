# Project 3 (original) — The Grinch Cookie-Jar Alarm: "HO HO NO!"

Santa's cookie sits on a plate with a small hole in it, and a light sensor sits underneath. While the cookie covers the
sensor, the alarm is **ARMED** (green LED). Invite visitors to "try to steal Santa's cookie": the moment one is
lifted, **red and blue police lights flash, a siren wails**, and the "Grinches caught" counter goes up. The twist: the
*real* Santa knows the secret. Hold the hidden **SANTA button** (under the tablecloth) while taking the cookie, and it
plays **We Wish You a Merry Christmas** instead. Put the cookie back and it re-arms automatically.

It's funny, works with crowds (kids love setting it off, adults love finding the secret button), and it is cheap and
nearly impossible to wire wrongly.

Sketch: [`03_grinch_cookie_alarm.ino`](03_grinch_cookie_alarm.ino) (no libraries).

## Christmas music
| Moment | Sound |
|---|---|
| Alarm arms | Little sleigh-bell chime (C-E-G sparkle) |
| **Cookie stolen** | Police siren sweeps alternating with the **Carol of the Bells** "ding-a-ling" (B♭-A-B♭-G) |
| **Santa's secret button** | **We Wish You a Merry Christmas** |

## Component inventory
| Qty | Part | Notes |
|---|---|---|
| 1 | Arduino Uno + USB | |
| 1 | LDR / photoresistor (GL5528 or similar) | |
| 1 | 10 kΩ resistor | LDR voltage divider |
| 1 | Push button | Hidden "Santa" button |
| 1 Red, 1 Blue, 1 Green LED | 5 mm | Police lights + armed indicator |
| 3 | 220 Ω resistor | LEDs |
| 1 | Passive buzzer + 100 Ω resistor | |
| — | Paper plate / card with a 1 cm hole, a cookie (or a cardboard one) | |
| 1 | Breadboard + jumpers (longer wires for the hidden button are useful) | |

## Pin mapping
| Arduino pin | Connects to | Via |
|---|---|---|
| 5V | LDR leg 1 | — |
| A0 | LDR leg 2 **and** 10 kΩ to GND (divider midpoint) | — |
| D2 | Santa button (other leg → GND) | internal pull-up |
| D5 | Red LED anode | 220 Ω |
| D6 | Blue LED anode | 220 Ω |
| D7 | Green "armed" LED anode | 220 Ω |
| D8 | Passive buzzer + | 100 Ω |
| GND | 10 kΩ, LED cathodes, buzzer −, button | — |

## Power
About 60 mA, so USB is fine. Blue LEDs need about 3 V, and 220 Ω still gives them about 9 mA, which is bright enough.

## Physical assembly
1. **5V** → + rail, **GND** → − rail.
2. **LDR divider:** LDR from the + rail to a free row. In that same row, put a 10 kΩ resistor to the − rail, and a wire to **A0**.
   More light means a higher reading.
3. LEDs: long leg → 220 Ω → D5 (red), D6 (blue), D7 (green); short legs → − rail.
4. Buzzer: + → 100 Ω → D8; − → − rail.
5. Santa button: one leg → D2, the diagonally opposite leg → − rail. Use long wires so it can hide under the cloth.
6. Mount the LDR facing up under a hole in the plate. The cookie covers the hole.
7. **Power-up order:** power on with the sensor **uncovered**. The green LED blinks fast for 2 s while it measures the
   room's light. When the green LED blinks slowly, place the cookie. A steady green LED means armed.

## How it works
* **Self-calibration:** averages the room light for 2 s. "Covered" means the reading has moved at least 120 ADC counts
  (less in very dark or very bright rooms) away from the room level, **in either direction**. So it works with a
  **plain LDR + 10 kΩ** (darker = lower reading) **and** with the common 3/4-pin **"LDR sensor module"** (darker = higher
  reading on AO). Cirkit Designer's library only has the module, and the first version of this sketch worked
  backwards with it. That was found in Cirkit and fixed.
* **Using an LDR module instead:** VCC → 5V, GND → GND, AO → A0, and leave out the 10 kΩ.
* **300 ms time-debounce** on the light level, so a passing hand shadow or a bumped plate doesn't trigger it.
  This was checked in simulation: a 150 ms flicker was ignored.
* The alarm runs for **at least 4 s**, even if the thief panics and puts the cookie straight back. Pressing the Santa
  button also silences it.
* Non-blocking siren (600 → 1500 → 600 Hz sweep every 0.8 s) and non-blocking jingle.

## Verification status
* **Compiles:** yes, with arduino-cli 1.6.0, board "Arduino Uno": 6,256 B flash / 267 B RAM, no sketch warnings.
* **Simulated:** yes, in simavr with analog voltages fed to A0, for both a plain LDR ([`sim/scenario.txt`](sim/scenario.txt),
  [`sim/sim_log.txt`](sim/sim_log.txt)) and an LDR module with inverted readings
  ([`sim/scenario_ldr_module.txt`](sim/scenario_ldr_module.txt), [`sim/sim_log_ldr_module.txt`](sim/sim_log_ldr_module.txt)), with identical behaviour:
  calibration (room = 716), arm on cover, theft → alarm + police lights + siren sweep + counter, cookie returned at 2 s
  but the alarm held until 4 s then re-armed, 150 ms flicker ignored, Santa button + lift → We Wish You a Merry
  Christmas with no alarm, cookie returned during the song → re-armed straight after it. Every tune (chime, Carol
  motif, We Wish You) was checked note by note.

## Recreating it in Cirkit Designer
Add an Uno, photoresistor (LDR), 10 kΩ, push button, 3 LEDs, 3 × 220 Ω, 100 Ω and a buzzer. Wire them per the table.
In simulation, the LDR usually has a light-level slider: start bright, slide dark to "place the cookie", then slide
bright to "steal" it.

## Potential problems
* If you power up with the cookie already on the sensor, it calibrates to darkness and never arms. Press the Uno's
  RESET button with the sensor uncovered.
* Under strong direct spotlights a thin cookie may let light through. Use a thicker cookie or put a coin under it.

**Difficulty:** ★★☆☆☆ (easy) · **Assembly time:** 25–35 min.
