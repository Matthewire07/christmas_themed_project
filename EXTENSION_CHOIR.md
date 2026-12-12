# Instructions for Claude in Chrome: build the "Naughty or Nice Choir" stage in Cirkit Designer

You are working in the user's Chrome, which is already logged in to Cirkit Designer (https://app.cirkitdesigner.com).
Build **one new project**: a test version of the Arduino board for the team's build-day project, Santa's Naughty
or Nice Choir. (The webcam page, the choir and Claude run on the laptop and can't run in Cirkit. In the simulator
**you** play the laptop by typing its commands into the Serial Monitor.)

**Why the plain UNO:** the real build uses an UNO R4 WiFi, but Cirkit can't simulate the R4 (checked: only its
drawing-only part exists). So this project uses the regular **Arduino UNO (R3)** and a test copy of the code,
`choir_stage_uno_sim.ino`. It is identical to the real sketch except that the R4's built-in LED grid is
replaced by lines printed in the Serial Monitor (for example `GRID: smiley face (NICE)`).

## Rules
* Free plan only. Never start a trial, enter payment details or accept an upgrade.
* Place the parts and draw the wires yourself, exactly as listed, then check every wire against the list.
* Report honestly. Quote any compile error exactly. If a part or feature can't be simulated, say so; don't claim
  something worked unless you saw it.
* Don't change the four existing projects.
* Work straight through without stopping to ask, then give the final report.

## 1. New project
* Name it **"Naughty or Nice Choir - Stage (UNO test)"**.
* Board: **Arduino UNO** (the regular simulated UNO R3; not a "Diagramming Parts" board).

## 2. Parts
* Micro servo (SG90 / "Servo")
* RGB LED: a common-cathode RGB LED, or an RGB LED module
* 3 × **220 Ω** resistors (fine for the UNO R3 in this test; the real R4 build uses 1 kΩ)
* 1 push button

## 3. Wiring
| From | To |
|---|---|
| UNO 5V | servo + (red) |
| UNO GND | servo − (brown), RGB LED − (common cathode), button's other side |
| UNO D9 | servo signal (orange) |
| UNO D3 | 220 Ω → RGB **red** pin |
| UNO D5 | 220 Ω → RGB **green** pin |
| UNO D6 | 220 Ω → RGB **blue** pin |
| UNO D2 | push button (other side → GND) |

## 4. Code
* Open: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/hardware-build-day-starter-1/hardware-build-day-starter/sketches/choir_stage_uno_sim/choir_stage_uno_sim.ino
* Click **Raw** (or the copy-file button), copy **all** of it, and paste it into the code editor, replacing any default code.
* It needs only the **Servo** library (no LED-grid libraries). If the compile says it's missing, add it through
  Cirkit's library manager and compile again.
* **Compile.** Expected size: about 8–10 KB (24–30 %) of program storage, depending on Cirkit's library versions. Report pass/fail.

## 5. Simulate (you are the laptop)
Start the simulation and open the **Serial Monitor at 115200 baud**. At start-up expect, within about 2 seconds:
`GRID scrolls:    HO HO HO`, then `GRID: Christmas tree`, then `LOG choir stage ready (Cirkit UNO test copy)`.

Type each line below into the Serial Monitor's input and send it, one at a time, waiting about 2–3 seconds between
lines (if there's a line-ending setting, choose "Newline"; it also works with none):

| Send | What should happen |
|---|---|
| `SCAN` | Serial shows `GRID: scan bar sweeping`; the RGB LED flashes red/green; the servo swings gently to and fro between about 60° and 120° |
| `LED green` | Flashing stops, LED **green**; Serial shows `GRID: Christmas tree` then `GRID: smiley face (NICE)` |
| `SERVO 155` | Servo moves smoothly to about 155° (the NICE card). About 4 s after `LED green`, Serial shows `GRID: Christmas tree` (the face's time is up) unless SAY came first |
| `SAY Jingle on, elf!` | Serial shows `GRID scrolls:    Jingle on, elf!` (the board is busy for ~7 s while the real grid would scroll). If SAY was sent **within 4 s of `LED green`** (as the laptop does: it sends LED, SERVO and SAY together), `GRID: smiley face (NICE)` comes back after the scroll, then the tree 4 s later; if sent later, the face has already timed out and it goes straight to `GRID: Christmas tree`. Both are correct |
| `SCAN` | Scanning again (scan bar line, flashing, swing) |
| `LED red` | LED **red**; Serial shows `GRID: angry face (NAUGHTY)` |
| `SERVO 25` | Servo moves to about 25° (the NAUGHTY card); about 4 s later Serial shows `GRID: Christmas tree` |
| *(button)* press and hold about half a second | Serial shows `EVENT button` (at most once every 3 s) |

If the Serial Monitor has no input box, say so and report what you could check (the start-up lines and the button).

**Save** the project and copy its share link.

## Final report
Project name · share link · board used · any part substitutions · compile result (pass/fail + size or exact error) ·
what each Serial command did in the simulation (Serial lines shown, LED colour, servo angle) · anything you couldn't do.
