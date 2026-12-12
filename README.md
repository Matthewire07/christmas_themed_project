# Christmas Arduino Build Competition: Four Projects

Four Arduino Uno gadgets. Each one has a complete sketch, a component inventory, a pin table, power notes,
beginner assembly steps, and simulation evidence. **Every project plays traditional Christmas carols** (all public
domain) through its buzzer.

* **New to Arduino?** [UPLOADING_CODE.md](UPLOADING_CODE.md) explains how to get the code onto a real Uno (free Arduino IDE).
* **Building in Cirkit Designer with the Claude browser extension?** [EXTENSION_INSTRUCTIONS.md](EXTENSION_INSTRUCTIONS.md).
* **Kit is missing a part?** Send Claude the list of components that *are* available, and the design can be adapted or replaced.

## ⭐ Build Day (UNO R4 WiFi) — start here: Santa's Naughty or Nice Choir
The team's final project combines both teammates' ideas, inside the workshop kit at
[`hardware-build-day-starter-1/hardware-build-day-starter`](hardware-build-day-starter-1/hardware-build-day-starter/)
(see its README, section "The Naughty or Nice Choir"). **What the Arduino does, step by step:**
[`ARDUINO_PLAN.md`](hardware-build-day-starter-1/hardware-build-day-starter/ARDUINO_PLAN.md).


* **Laptop** ([`web/index.html`](hardware-build-day-starter-1/hardware-build-day-starter/web/index.html)): the webcam
  finds each face, gives it a NICE/NAUGHTY Christmas mask and name, and every judged person sings a part of a carol
  (NAUGHTY voices sing off-key).
* **Claude** (through `bridge/bridge.py --choir` and `bridge/personality_choir.txt`) is Santa's List judge.
* **Board** ([`sketches/choir_stage`](hardware-build-day-starter-1/hardware-build-day-starter/sketches/choir_stage/)) is
  the stage: while Claude decides, the RGB LED flashes, a scan bar sweeps the LED grid and Santa's arm swings; then a
  smiley or angry face, green or red light, the arm points at the verdict and Claude's line scrolls. The scan, swing
  and faces come from our Naughty or Nice Detector
  ([`sketches/naughty_or_nice`](hardware-build-day-starter-1/hardware-build-day-starter/sketches/naughty_or_nice/),
  which also works on its own with the HC-SR04 sensor; see its BUILD_GUIDE.md).

Run it: `python upload.py sketches/choir_stage`, then `python bridge/bridge.py --choir`, then open
http://127.0.0.1:8000 in Chrome or Edge. The original four projects below were designed for an UNO R3 and also compile
for the R4; on an R4, use 1 kΩ LED resistors and a transistor-driven buzzer.

| # | Project | One-liner | Folder |
|---|---|---|---|
| 1 | **Santa's Naughty or Nice Detector** | Walk up, get scanned, and a servo pointer delivers Santa's verdict. NICE = *Jingle Bells*, NAUGHTY = *God Rest Ye Merry Gentlemen* + sad trombone | [01_naughty_or_nice_detector](01_naughty_or_nice_detector/) |
| 2 | **Christmas Reflex Challenge** | Random-delay light-and-button reaction game with false-start penalty. Good round = *Deck the Halls* "fa-la-la", new record = *Jingle Bells* | [02_christmas_reflex_challenge](02_christmas_reflex_challenge/) |
| 3 | **Grinch Cookie-Jar Alarm** *(original)* | Lift Santa's cookie and police lights and a siren (with *Carol of the Bells*) go off, unless you know Santa's secret button (*We Wish You a Merry Christmas*) | [03_grinch_cookie_alarm](03_grinch_cookie_alarm/) |
| 4 | **Jingle Spin Carousel** *(original)* | A stepper-driven spinning tree with orbiting LEDs and a 4-carol playlist; a crank sets speed, direction and music tempo | [04_jingle_spin_carousel](04_jingle_spin_carousel/) |

## Cirkit Designer projects
These were built in Cirkit Designer by the Claude browser extension ([EXTENSION_INSTRUCTIONS.md](EXTENSION_INSTRUCTIONS.md))
and updated to the current code ([UPDATE.md](UPDATE.md)). All four compile in Cirkit with **exactly** the same sizes as
the arduino-cli builds below, and all four simulate:

| Project | Cirkit Designer link | Compile in Cirkit | Simulation in Cirkit (Serial Monitor evidence) |
|---|---|---|---|
| 1 Naughty or Nice | https://app.cirkitdesigner.com/project/099cda6a-c5b0-4e34-85f0-ab566facfcf2 | ✅ 7,118 B | ✅ scan → both NICE and NAUGHTY seen → "Next visitor" → re-armed at 100 cm |
| 2 Reflex Challenge | https://app.cirkitdesigner.com/project/a1962cc8-251e-4338-a98c-a5268db63a3b | ✅ 6,512 B | ✅ timeout, reaction time + new best, false start |
| 3 Grinch Cookie Alarm | https://app.cirkitdesigner.com/project/817e9486-5f85-4a8f-979e-f44aaf261098 | ✅ 6,256 B | ✅ arm, theft ×2 (counter 1→2), re-arm, Santa bypass, with Cirkit's LDR module |
| 4 Jingle Spin | https://app.cirkitdesigner.com/project/2b1cef55-9938-4fe7-9dac-a8ab21325f56 | ✅ 6,160 B | ✅ show on, full 4-carol playlist, motor turning, auto show-off |

**Cirkit simulator quirks (not code faults):** a quick mouse click on a button doesn't register, so press and hold for
about half a second. Project 3 must be reset with the light set to bright, because the light level resets on restart.
Project 4's page freezes above about 60 % crank, because the simulator can't keep up with fast stepping; a real Uno
has no problem. The simulator can't confirm sound, but every song was checked note by note in simavr.

Cirkit substitutions: "Piezo Speaker" for the buzzer, the "Photoresistor (LDR) Sensor" module for the plain LDR (no 10 kΩ),
and a "Trimmer Potentiometer" for the pot.

## How the code was verified (outside Cirkit)
* **Compilation:** every sketch is compiled with **arduino-cli 1.6.0** (the build engine inside Arduino IDE 2,
  including its automatic prototype generation, using Arduino's own `ctags`) for the Arduino Uno, against the official
  [ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr) and Servo library. All four compile with **no errors
  and no sketch warnings** and use under 23 % of flash. [`tools/build.sh`](tools/build.sh) is a simpler stand-alone
  avr-gcc build used for quick checks.
* **Simulation:** each compiled firmware was run in **simavr** (a cycle-accurate ATmega328P emulator) using a
  custom harness ([`tools/simharness.c`](tools/simharness.c)). The harness emulates the HC-SR04 echo, button presses
  and analog voltages, and records the LEDs, servo pulse widths, buzzer frequency, stepper coil activity and Serial
  output. Each project's `sim/` folder holds the scenario and the full log. Buzzer output is measured as exact
  pitches, and every song was checked **note by note** against the score.
* **Bugs found and fixed by this testing:** the reflex game added the 25 ms debounce to every reaction time; the reflex
  game failed to compile in the real Arduino IDE (`State` defined after the auto-inserted prototypes); the carousel's
  first show started on the wrong song; the cookie alarm briefly showed "place cookie" if Santa returned it mid-song.
  (A simavr pull-up quirk was also found, and fixed in the harness, not the firmware.)

## Status summary
| Project | Compiles (arduino-cli, Uno) | Flash / RAM | Simulated (simavr) | Difficulty | Assembly time |
|---|---|---|---|---|---|
| 1 Naughty or Nice | ✅ | 7.1 KB / 286 B | ✅ verdicts, sweep, anti-retrigger, both songs | ★★★☆☆ | 45–60 min |
| 2 Reflex Challenge | ✅ | 6.5 KB / 274 B | ✅ success, best, false start, wrong colour, timeout, all sounds | ★★☆☆☆ | 25–40 min |
| 3 Grinch Cookie Alarm | ✅ | 6.2 KB / 267 B | ✅ arm, alarm, debounce, Santa bypass, all sounds | ★★☆☆☆ | 25–35 min |
| 4 Jingle Spin | ✅ | 6.2 KB / 385 B | ✅ coil sequence, speed, reverse, playlist (motor mechanics not simulated) | ★★★☆☆ | 60–90 min |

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
Quick build with avr-gcc + simulation:
```bash
sudo apt-get install -y gcc-avr avr-libc simavr libsimavr-dev libelf-dev
git clone --depth 1 https://github.com/arduino/ArduinoCore-avr.git /tmp/core
git clone --depth 1 https://github.com/arduino-libraries/Servo.git /tmp/servo
CORE_DIR=/tmp/core SERVO_DIR=/tmp/servo tools/build.sh 01_naughty_or_nice_detector /tmp/b1
gcc -O2 tools/simharness.c -o /tmp/simharness -lsimavr -lelf
/tmp/simharness /tmp/b1/01_naughty_or_nice_detector.elf 01_naughty_or_nice_detector/sim/scenario.txt 30
```
Full Arduino IDE-equivalent build: install [arduino-cli](https://github.com/arduino/arduino-cli) and the `arduino:avr`
core (`arduino-cli core install arduino:avr`), then run `arduino-cli compile --fqbn arduino:avr:uno <project folder>`.
