# Christmas Arduino Build Competition: Four Projects

Four Arduino Uno gadgets. Each one has a complete sketch, a component inventory, a pin table, power notes,
beginner assembly steps, and simulation evidence.

| # | Project | One-liner | Folder |
|---|---|---|---|
| 1 | **Santa's Naughty or Nice Detector** | Walk up, get scanned, and a servo pointer delivers Santa's verdict | [01_naughty_or_nice_detector](01_naughty_or_nice_detector/) |
| 2 | **Christmas Reflex Challenge** | Random-delay light-and-button reaction game with false-start penalty | [02_christmas_reflex_challenge](02_christmas_reflex_challenge/) |
| 3 | **Grinch Cookie-Jar Alarm** *(original)* | Lift Santa's cookie and police lights and a siren go off, unless you know Santa's secret button | [03_grinch_cookie_alarm](03_grinch_cookie_alarm/) |
| 4 | **Jingle Spin Carousel** *(original)* | A stepper-driven spinning tree with orbiting LEDs; a crank sets speed, direction and music tempo | [04_jingle_spin_carousel](04_jingle_spin_carousel/) |

## Important: what was and wasn't done in Cirkit Designer
**Cirkit Designer could not be used from this session.** It ran in a cloud container whose network policy blocks
`app.cirkitdesigner.com`, and no computer or browser of yours was attached. So there are **no Cirkit Designer
project links**. Everything else was built and tested with real tools instead:

* **Compilation:** every sketch is compiled with `avr-gcc` against the official
  [ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr) (and the official Servo library) with the Arduino IDE's
  Uno flags. See [`tools/build.sh`](tools/build.sh). All four compile with no errors and use under 23 % of flash.
* **Simulation:** each compiled firmware was run in **simavr** (a cycle-accurate ATmega328P emulator) using a
  custom harness ([`tools/simharness.c`](tools/simharness.c)). The harness emulates the HC-SR04 echo, button presses
  and analog voltages, and records the LEDs, servo pulse widths, buzzer frequency, stepper coil activity and Serial
  output. Each project's `sim/` folder holds the scenario and the full log.
* Simulation found and fixed one real bug: the reflex game was adding the 25 ms debounce to every reaction time.
  It also found a simavr pull-up quirk, which was fixed in the harness, not the firmware.

**To finish in Cirkit Designer (about 10 min per project):** open four tabs, add the parts listed in each README, wire
them from its pin table, paste the `.ino` into the code editor, compile, and simulate. Then save and copy the share link.
I have not checked which of these parts Cirkit's simulator supports. HC-SR04, servo, LEDs, buttons, buzzer, LDR and
potentiometer are all standard Arduino parts. The 28BYJ-48 stepper is the one most likely to be "diagram only". The
Project 4 README gives an LED stand-in for that case.

## Status summary
| Project | Compiles (Uno) | Flash / RAM | Simulated (simavr) | Difficulty | Assembly time |
|---|---|---|---|---|---|
| 1 Naughty or Nice | ✅ | 7.3 KB / 362 B | ✅ verdicts, sweep, anti-retrigger | ★★★☆☆ | 45–60 min |
| 2 Reflex Challenge | ✅ | 6.0 KB / 299 B | ✅ success, false start, wrong colour, timeout | ★★☆☆☆ | 25–40 min |
| 3 Grinch Cookie Alarm | ✅ | 5.9 KB / 318 B | ✅ arm, alarm, debounce, Santa bypass | ★★☆☆☆ | 25–35 min |
| 4 Jingle Spin | ✅ | 6.0 KB / 531 B | ✅ coil sequence, speed, reverse, tempo (motor mechanics not simulated) | ★★★☆☆ | 60–90 min |

## Shopping / kit checklist (everything for all four)
Arduino Uno ×1 (projects are built one at a time) · breadboard · ~30 jumpers · HC-SR04 · SG90 servo ·
28BYJ-48 + ULN2003 · LDR · 10 kΩ potentiometer · 4–5 push buttons · LEDs (2 red, 2 green, 2 yellow, 1–2 blue) ·
220 Ω ×4 (per project max) · 100 Ω ×1 · 10 kΩ ×1 · **passive** buzzer · 470 µF capacitor · optional 4×AA pack.
All of these are in a standard Elegoo/Arduino starter kit.

## Comparison (5 = best; for "Technical difficulty", 5 = hardest)
| Criterion | 1 Naughty or Nice | 2 Reflex | 3 Grinch Cookie | 4 Jingle Spin |
|---|---|---|---|---|
| Visual impact | 4 | 3 | 3 | **5** |
| Interactivity | **5** | **5** | 4 | 4 |
| Technical difficulty (higher = harder) | 3 | 2 | 2 | 3.5 |
| Component availability | 5 | 5 | 5 | 4 |
| Likely to finish in a short workshop | 4 | **5** | **5** | 3 |
| Christmas theme / memorability | **5** | 3 | **5** | 4 |

## Recommendation
**Build Project 1, Santa's Naughty or Nice Detector.** It has the strongest Christmas story, it's instantly
understandable to judges and passers-by, and it combines a sensor, an actuator, lights and sound in one gadget, which
shows range. All its parts are kit-standard, and its logic is verified in simulation, including the anti-retrigger
behaviour. Its main risk is the servo browning out USB power. Bring the 470 µF capacitor (or a 4×AA pack).

**Fallback:** if time or parts go wrong, switch to **Project 3 (Grinch Cookie Alarm)**. It takes half the wiring, has
no motor, and draws the biggest laughs.

## Reproducing the verification
```bash
sudo apt-get install -y gcc-avr avr-libc simavr libsimavr-dev libelf-dev
git clone --depth 1 https://github.com/arduino/ArduinoCore-avr.git /tmp/core
git clone --depth 1 https://github.com/arduino-libraries/Servo.git /tmp/servo
CORE_DIR=/tmp/core SERVO_DIR=/tmp/servo tools/build.sh 01_naughty_or_nice_detector /tmp/b1
gcc -O2 tools/simharness.c -o /tmp/simharness -lsimavr -lelf
/tmp/simharness /tmp/b1/01_naughty_or_nice_detector.elf 01_naughty_or_nice_detector/sim/scenario.txt 30
```
