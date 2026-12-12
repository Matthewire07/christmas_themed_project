# Project 1 — Santa's Naughty or Nice Detector

A visitor walks up and the machine "scans" them: red and green LEDs flash faster and faster,
beeps rise in pitch, and a servo pointer sweeps across a printed dial. Then it gives its
verdict. The pointer slams to **NAUGHTY** or **NICE**, the matching LED lights up, and a
Christmas song plays (see below). It only re-arms once
the visitor has stepped away, so one person can't keep re-triggering it by standing in front.

Sketch: [`01_naughty_or_nice_detector.ino`](01_naughty_or_nice_detector.ino) (needs only the built-in `Servo` library).

## Christmas music
| Moment | Song |
|---|---|
| Scanning | Rising "scanner" blips, 600 Hz → 2 kHz |
| **NICE** | **Jingle Bells**: "Jingle bells, jingle bells, jingle all the way… oh what fun it is to ride in a one-horse open sleigh!" (~8 s) |
| **NAUGHTY** | **God Rest Ye Merry Gentlemen** (minor key, ominous), then a sad-trombone "wah-wah-wah-waaah" (~9 s) |

The verdict stays on screen until its song finishes. All the songs are traditional carols in the public domain.

## Component inventory
| Qty | Part | Notes |
|---|---|---|
| 1 | Arduino Uno + USB cable | |
| 1 | HC-SR04 ultrasonic sensor | 5 V version |
| 1 | SG90 micro servo | Glue a card arrow to the horn |
| 1 | Red LED (5 mm) | NAUGHTY |
| 1 | Green LED (5 mm) | NICE |
| 2 | 220 Ω resistor | LED current limit (~14 mA each) |
| 1 | **Passive** buzzer | Must be passive: an active buzzer can only make one pitch, so no tunes |
| 1 | 100 Ω resistor | In series with buzzer (optional, protects the pin and softens the volume) |
| 1 | 470 µF electrolytic capacitor (≥10 V) | Across servo 5 V/GND (strongly recommended) |
| 1 | Breadboard + ~15 jumper wires | |
| — | Card for the NAUGHTY/NICE dial | Printed semicircle: NAUGHTY on the left (≈25°), NICE on the right (≈155°) |

## Pin mapping
| Arduino pin | Connects to | Via |
|---|---|---|
| 5V | HC-SR04 VCC, servo red wire, breadboard + rail | — |
| GND | HC-SR04 GND, servo brown wire, LED cathodes, buzzer −, breadboard − rail | — |
| D9 | HC-SR04 TRIG | direct |
| D10 | HC-SR04 ECHO | direct |
| D6 | SG90 signal (orange) | direct |
| D4 | Red LED anode (long leg) | 220 Ω |
| D5 | Green LED anode (long leg) | 220 Ω |
| D8 | Passive buzzer + | 100 Ω |
| A0 | **leave unconnected** | used as a random-noise seed |

## Power
* HC-SR04 ≈ 15 mA, LEDs ≈ 28 mA and buzzer ≈ 20 mA are all fine from USB.
* The **SG90 can pull 500–700 mA in bursts** when it moves quickly. That can reset the Uno on a weak USB port
  (the symptom is the sketch restarting and printing "Ready" when the servo moves). Fixes, in order:
  1. Put the 470 µF capacitor across the servo's 5 V and GND (stripe = −).
  2. Use a powered USB hub or a 7–12 V barrel jack supply.
  3. Best: power the servo from 4×AA (≈6 V) or a separate 5 V supply. **Connect that supply's GND to the Arduino GND.**

## Physical assembly (beginner steps)
1. Put the breadboard next to the Uno. Run a wire from **5V** to the red (+) rail and from **GND** to the blue (−) rail.
2. **Ultrasonic sensor:** plug it into the breadboard edge facing outwards. Wire VCC→+ rail, GND→− rail, TRIG→D9, ECHO→D10.
3. **Red LED:** long leg to one end of a 220 Ω resistor, other end of the resistor to **D4**. Short leg to the − rail.
4. **Green LED:** same again, but to **D5**.
5. **Buzzer:** + leg (often marked, or the longer leg) through the 100 Ω resistor to **D8**; − leg to the − rail.
6. **Servo:** brown→− rail, red→+ rail, orange→**D6** (male-to-male jumpers push into the servo socket).
   Put the 470 µF capacitor across the + and − rails near the servo, with the stripe on −.
7. **Dial:** upload the sketch first. On power-up the servo goes to 90°, so fit the arrow pointing straight up.
   Draw NAUGHTY on the left and NICE on the right.
8. Upload the sketch, open the Serial Monitor (9600 baud) and walk towards the sensor (within 50 cm).

## How it works
* **Idle:** pings every 60 ms. It needs **3 readings in a row under 50 cm** before it triggers,
  which filters out random echoes. In the simulation, a 100 ms blip was correctly ignored.
* **Scanning (3.5 s):** flash rate speeds up from 180 ms to 60 ms, the beep pitch rises from 600 Hz to 2 kHz,
  and the servo sweeps between 25° and 155°.
* **Verdict:** `random()` is re-seeded from `micros()` at the moment of the verdict (so it changes with visitor timing),
  then the servo, LED and a non-blocking tune play for 5 s.
* **Wait-for-clear:** the visitor must be further than **80 cm for 1.5 s** before it re-arms. This stops repeated triggers.
* Nothing uses `delay()`. The only blocking call is `pulseIn()`, which has a 25 ms timeout.

## Verification status
* **Compiles:** yes, with **arduino-cli 1.6.0** (the engine behind Arduino IDE 2), board "Arduino Uno", including the
  IDE's automatic prototype step: 7,118 B flash (22 %), 286 B RAM, no warnings in the sketch.
  This was not compiled inside Cirkit Designer, because Cirkit was unreachable from this session.
* **Simulated:** yes, in **simavr** (an ATmega328P emulator) running the compiled firmware, with an emulated HC-SR04.
  Scenario and full log: [`sim/scenario.txt`](sim/scenario.txt), [`sim/sim_log.txt`](sim/sim_log.txt).
  Verified: blip ignored; real visitor triggers scan; servo sweep; rising beeps; NAUGHTY (servo ≈24°) and NICE verdicts;
  both songs checked **note by note** against the score; no re-trigger while the visitor stays close; re-arm after stepping back.
* **Not simulated:** acoustic behaviour of the real HC-SR04 (soft clothing absorbs ultrasound) and servo current draw.

## Recreating it in Cirkit Designer
1. New project → add **Arduino Uno**, **HC-SR04**, **SG90 servo** (or "Servo"), **2 LEDs** (set colours red/green),
   **2 × 220 Ω resistors**, **1 × 100 Ω resistor**, **buzzer** (choose a passive/piezo buzzer if offered), **electrolytic capacitor**.
2. Wire exactly as the pin table above.
3. Paste the `.ino` into the code editor → Verify/Compile → run the simulation. In Cirkit's simulator, the HC-SR04 distance
   is usually set by clicking the sensor during simulation (check what your version offers).

## Potential problems
* Readings are flaky at under 3 cm and on fluffy jumpers. Mount the sensor at chest height.
* If the verdict seems biased, it isn't: in testing, consecutive visitors got NAUGHTY then NICE. With only 2 outcomes, streaks happen.
* **Optional display:** a 16×2 I²C LCD would need the external `LiquidCrystal_I2C` library, so it was left out (as you asked).
  The Serial Monitor shows every verdict.

**Difficulty:** ★★★☆☆ (moderate) · **Assembly time:** 45–60 min including the dial.
