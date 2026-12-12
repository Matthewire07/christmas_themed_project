# Instructions for Claude in Chrome: build the "Naughty or Nice Choir" stage in Cirkit Designer

You are working in the user's Chrome, which is already logged in to Cirkit Designer (https://app.cirkitdesigner.com).
Build **one new project**: the Arduino board for the team's final build-day project, Santa's Naughty or Nice Choir.
(The webcam page, the choir and Claude run on the laptop and can't run in Cirkit. In the simulator **you** play the
laptop by typing its commands into the Serial Monitor.)

## Rules
* Free plan only. Never start a trial, enter payment details or accept an upgrade.
* Place the parts and draw the wires yourself, exactly as listed, then check every wire against the list.
* Report honestly. Quote any compile error exactly. If a part or feature can't be simulated, say so; don't claim
  something worked unless you saw it.
* Don't change the four existing projects.
* Work straight through without stopping to ask, then give the final report.

## 1. New project
* Name it **"Naughty or Nice Choir - Stage"**.
* Board: **Arduino UNO R4 WiFi**. Search the component library for "UNO R4". The code uses the R4's built-in
  12×8 LED grid, so the R4 is needed.
  **If Cirkit has no UNO R4 WiFi, stop here** and report which Arduino boards it does offer.

## 2. Parts
* Micro servo (SG90 / "Servo")
* RGB LED: an RGB LED module, or a common-cathode RGB LED
* 3 × **1 kΩ** resistors (the R4's pins only supply 8 mA, so not 220 Ω)
* 1 push button (optional; the code sends an event when it's pressed)

## 3. Wiring
| From | To |
|---|---|
| R4 5V | servo + (red) |
| R4 GND | servo − (brown), RGB LED − (common cathode), button's other side |
| R4 D9 | servo signal (orange) |
| R4 D3 | 1 kΩ → RGB **red** pin |
| R4 D5 | 1 kΩ → RGB **green** pin |
| R4 D6 | 1 kΩ → RGB **blue** pin |
| R4 D2 | push button (other side → GND) |

## 4. Code
* Open: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/hardware-build-day-starter-1/hardware-build-day-starter/sketches/choir_stage/choir_stage.ino
* Click **Raw** (or the copy-file button), copy **all** of it, and paste it into the code editor, replacing any default code.
* It needs the **ArduinoGraphics** and **Servo** libraries. `Arduino_LED_Matrix` comes with the R4 board. If the
  compile says a library is missing, add it through Cirkit's library manager and compile again.
* **Compile.** Expected size: about 72 KB (≈27 % of the R4's flash). Report pass/fail.

## 5. Simulate (you are the laptop)
Start the simulation and open the **Serial Monitor at 115200 baud**. Expect "LOG choir stage ready" after a
"HO HO HO" scroll on the LED grid. Then type each line below into the Serial Monitor's input and send it, one at a time:

| Send | What should happen |
|---|---|
| `SCAN` | RGB LED flashes red/green; the servo swings gently to and fro (about 60°–120°); a bar sweeps across the LED grid |
| `LED green` (a few seconds later) | Flashing stops, LED green, the LED grid shows a **smiley face** |
| `SERVO 155` | Servo moves to about 155° (the NICE card) |
| `SAY Jingle on, elf!` | After about a second the text scrolls across the LED grid, then the smiley returns, then a Christmas tree after about 4 s |
| `SCAN` | Scanning again |
| `LED red` | LED red, **angry face** on the grid |
| `SERVO 25` | Servo moves to about 25° (the NAUGHTY card); after about 4 s the grid shows the tree again |

If you can, press and hold the button for about half a second: the Serial Monitor should show `EVENT button`.
If Cirkit doesn't simulate the LED grid, or the Serial Monitor has no input box, say so and report what you could check.

**Save** the project and copy its share link.

## Final report
Project name · share link · board used · any part substitutions · compile result (pass/fail + exact error) ·
what each Serial command did in the simulation (LED colour, servo angle, LED grid) · anything you couldn't do.
