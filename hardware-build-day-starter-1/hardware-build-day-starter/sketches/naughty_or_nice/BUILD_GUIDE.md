# Santa's Naughty or Nice Detector: Build Day guide (UNO R4 WiFi)

Walk up, and Santa's machine scans you: the LED grid sweeps, the RGB LED flashes red and green, and a card arrow on
the servo swings back and forth. Then the verdict: a **smiley face, green light, arrow on NICE**, or an **angry face,
red light, arrow on NAUGHTY**. With the laptop bridge running, **Claude plays Santa** and scrolls a cheeky verdict line
across the grid ("Coal for you, elf!"). Without it, the grid scrolls "NICE!" or "NAUGHTY!" itself. It re-arms once
the visitor steps back.

## Parts (all from the build-day kit)
UNO R4 WiFi + USB-C cable · HC-SR04 distance sensor · 9g micro servo · RGB LED module · 3 × 1 kΩ resistors (brown-black-red) ·
breadboard + jumper wires · cardboard (dial and arrow). Optional: a transistor-driven buzzer module for music.

## Wiring, one connection at a time (unplug the USB cable first!)
1. **Power rails:** board **5V** → breadboard **+** rail. Board **GND** → breadboard **−** rail.
2. **Distance sensor:** push it into the breadboard facing outwards.
   VCC → + rail · GND → − rail · **TRIG → D10** · **ECHO → D11**.
3. **Servo:** brown → − rail · red → + rail · **orange → D9**.
4. **RGB LED module:** − pin → − rail. For each colour pin, plug a **1 kΩ resistor** into the breadboard, then:
   **R → resistor → D3** · **G → resistor → D5** · **B → resistor → D6**.
   (If the module has tiny resistors printed R1–R3 on it, the 1 kΩ are still safe; they just make it dimmer.)
5. Check every wire against `WIRING.md`, then plug the USB cable back in.

## Cardboard
* Cut a semicircle dial (about 12 cm). Write **NAUGHTY** on the left and **NICE** on the right.
* Upload the code first: the arrow rests at 90° (straight up), so fit a light card arrow on the servo horn pointing up.
  Keep it light: a heavy arrow can stall the servo and reset the board.
* Mount the distance sensor at chest height, facing where visitors stand. Decorate the box as Santa's machine!

## Upload and run (in a terminal, inside the `hardware-build-day-starter` folder)
On Windows type `py` instead of `python3`.
```bash
python3 upload.py sketches/naughty_or_nice
```
```bash
python3 bridge/bridge.py --personality bridge/santa_personality.txt
```
Or simply ask Claude Code: *"Upload sketches/naughty_or_nice, then start the bridge with bridge/santa_personality.txt."*
No Claude available? `python3 bridge/bridge.py --personality bridge/santa_personality.txt --offline` uses the backup lines.
The board also works on its own with no laptop at all (USB power bank or charger).

## How it behaves
| Stage | Grid | RGB | Servo | Laptop |
|---|---|---|---|---|
| Waiting | Christmas tree with a twinkling star | off | centre (then switched off) | |
| Someone within 50 cm (3 readings in a row) | sweeping scan bar | red/green flashing, speeding up | swings between 30° and 150° | `LOG visitor detected` |
| Verdict (after 3.5 s) | smiley or angry face | green or red | 150° (NICE) or 30° (NAUGHTY) | `EVENT verdict result=...` → Claude |
| After 4 s | scrolls Claude's line (or "NICE!"/"NAUGHTY!" after 6 s if no line arrived) | | | |
| Re-arm | tree again | off | centre | waits until the visitor is over 80 cm away for 1.5 s |

One Claude call per visitor, so the bridge's limit of 20 calls in 10 minutes is plenty.

## Music (optional)
The R4's pins only supply 8 mA, so **never wire a bare buzzer to a pin**. If a helper gives you a **transistor-driven
buzzer module**, wire S → D8, + → 5V, − → GND, and change `BUZZER_CONNECTED = false` to `true` at the top of the
sketch. NICE then plays *Jingle Bells*, NAUGHTY plays *God Rest Ye Merry Gentlemen* + a sad trombone, and the scan
beeps. The scroll waits for the song to finish.

## What was tested
* **Compiles for the UNO R4 WiFi** with the R4 board package, ArduinoGraphics and Servo: 29 % of flash, 29 % of RAM.
  (Built with a newer ARM compiler than the IDE's; I couldn't download the IDE's own here.)
* **The program logic was simulated** on an emulated Uno, with a logging stand-in for the LED grid
  ([`sim/scenario.txt`](sim/scenario.txt), [`sim/sim_log.txt`](sim/sim_log.txt)). Six visitors were checked: the
  scan, NICE (green, servo to 149°) and NAUGHTY (red, servo moving left) verdicts, the `EVENT verdict` line, a `SAY`
  line from the "bridge" scrolled at the right time, the fallback scroll when no line came, no re-trigger while a
  visitor stays close, and re-arming after they leave. The servo moves in small steps and is switched off at rest.
* **Not tested on a real R4** (none available here): the real LED grid drawing, and the servo, sonar and buzzer
  timing on the R4's chip. Do a quick test as soon as you have the board.

## Troubleshooting
| Problem | Fix |
|---|---|
| Never triggers | Check TRIG/ECHO aren't swapped (D10/D11). Stand 20–40 cm in front; soft jumpers absorb ultrasound. |
| Triggers with nobody there | Something within 50 cm in front of the sensor (a wall, table edge). Aim it into open space. |
| Board resets when the servo moves | The arrow is too heavy or hits something; make it lighter. |
| No Claude line, only "NICE!" | Check the bridge window shows `event: verdict ...` and `-> SAY ...`. Claude replies take 2–3 s; the board waits up to 6 s. |
| RGB colours wrong | R/G/B wires swapped on D3/D5/D6. |
