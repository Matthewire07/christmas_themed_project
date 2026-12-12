# What the Arduino is for: Santa's Naughty or Nice Choir

**Claude: read this file before changing anything in `sketches/`, `bridge/` or
`web/`.** It explains what the team is building and the job the Arduino does in
it. Also read `CLAUDE.md` (the kit's rules) and `WIRING.md` (which part is on
which pin).

## The idea in one paragraph

People walk up to the laptop's webcam. Santa "scans" them, decides whether they
are **NICE** or **NAUGHTY**, gives them a Christmas mask and a silly name on
screen, and makes them sing in a choir. The **laptop** handles the camera,
masks, names, choir and Claude. The **Arduino (UNO R4 WiFi)** is Santa's
**stage**: a physical prop that reacts so the room can see the verdict. It shows
this with its LED grid, an RGB LED and a cardboard Santa arm on a servo that
points at a NICE card or a NAUGHTY card.

The project combines both teammates' ideas:

- **The choir** (webcam, masks, names, singing, Claude judging on the laptop):
  `web/index.html`, `bridge/bridge.py --choir` and `bridge/personality_choir.txt`.
- **The Naughty or Nice Detector** (scan bar, swinging arm, smiley and angry
  faces, Christmas tree, safe servo moves): now part of
  `sketches/choir_stage/choir_stage.ino`. The original stand-alone detector
  is still in `sketches/naughty_or_nice` as a backup, since it works with the
  HC-SR04 distance sensor and needs no webcam.

## What the Arduino must do (the show)

| Moment | Laptop sends | Arduino does |
| - | - | - |
| Waiting for people | (nothing) | Christmas tree on the LED grid, arm at rest (90 degrees, upright), servo switched off, **two-colour LED twinkles red and green** |
| Someone arrives, Santa is deciding | `SCAN` | RGB LED flashes red/green **with the two-colour LED always showing the opposite colour**, a **scan bar sweeps across the grid**, the **arm swings gently between 60 and 120 degrees** ("Santa is thinking") |
| Verdict: NICE | `LED green`, then `SERVO 155` (Claude picks 130 to 170) | Green on both LEDs, **smiley face** on the grid, arm points at the NICE card |
| Verdict: NAUGHTY | `LED red`, then `SERVO 25` (Claude picks 10 to 50) | Red on both LEDs, **angry face** on the grid, arm points at the NAUGHTY card |
| Claude's line | `SAY NICE! Lead the tune` | Face stays at least 1.2 s, then the line scrolls (blocks about 4 s), then the face comes back |
| After the verdict | (nothing) | About 4 s after the face appeared, back to the tree |
| Everyone has left | `LED off` | LED off, tree stays, two-colour LED twinkles again |
| The room cheers or sings up | (board sends `EVENT loud level=<n>`) | **Music note** on the grid for 2 s. The bridge treats it like a normal gadget event: Claude replies with a line ("LOUDER, ELVES!"), a yellow/blue/purple/white LED (never green or red, which mean a verdict) and the arm cheering at about 90. Fires once per cheer: the room must be quiet for 3 s before it can fire again, and a choir that sings loudly for a long time slowly becomes the new "normal" |
| Button pressed (optional) | (board sends `EVENT button`) | The bridge treats it like a normal gadget event: Claude replies with a line, LED and arm move |
| All the time | (nothing) | The **7-colour flash LED** on 5V changes colour by itself: Christmas atmosphere, no code |

Not every verdict gets a `SAY`. Someone arriving during Claude's 8-second
cooldown gets a quick random verdict (`LED` and `SERVO` only). The face alone
must still make it obvious which way they went.

## How the pieces talk

```
webcam -> web/index.html (finds faces, masks, choir)
   -- POST /api/choir {"event":"arrived","faces":N} -->
bridge/bridge.py --choir (serves the page on 127.0.0.1:8000, asks claude -p)
   -- SCAN, LED, SERVO, SAY over USB at 115200 baud -->
sketches/choir_stage on the UNO R4 WiFi
```

Commands are plain text lines. The full table is in `CLAUDE.md` under "Serial
protocol". The board must keep accepting the starter commands (`SAY`, `SERVO`,
`LED`, `BEEP`) as well as `SCAN`.

## Testing in Cirkit Designer

Cirkit Designer can't simulate the UNO R4 WiFi. `sketches/choir_stage_uno_sim` is a
test copy for the plain UNO (R3): the same code, but the LED grid is replaced by
`GRID: ...` lines in the Serial Monitor. It is only for Cirkit. **If you change
`choir_stage.ino`, make the same change in the test copy** (everything below its
`SerialGrid matrix;` line matches the real sketch, apart from `readCommands()`,
which also accepts commands without a newline). Upload `sketches/choir_stage` to
the real board, never the test copy.

## Hardware (what's in our kit)

UNO R4 WiFi, USB-C cable, a 45-in-1 sensor kit (we use its RGB LED, two-colour
LED, 7-colour flash LED and big sound sensor), breadboard, jumper wires,
resistors, a 9g micro servo, a multimeter, hardboard and cardboard.

- Servo signal to **D9**, power from 5V and GND.
- RGB LED R/G/B to **D3/D5/D6**, each **through a 1k resistor** (R4 pins only
  give 8 mA).
- Optional button to **D2**.
- Two-colour (red/green) LED module: R to **D10**, G to **D11**, each through a 1k resistor.
- 7-colour flash LED module: S to **5V** (no board pin), - to GND.
- Big sound sensor: A0 to **A1**, + to 5V, G to GND.
- No buzzer on the stage: the laptop does the singing. A buzzer, if used at all,
  must be a transistor-driven module (see the detector sketch).
- Cardboard Santa arm on the servo, NICE card at about 155 degrees (right),
  NAUGHTY card at about 25 degrees (left).

## Rules for changing the Arduino code

- Keep the arm light (cardboard). Move it only with `moveServo()` (10 to 170
  degrees, small steps), and keep `restServo()` in `loop()` so the servo
  switches off when it arrives. Never call `servo.write()` directly for big
  moves: a stalled servo can reset the board.
- Include `ArduinoGraphics.h` before `Arduino_LED_Matrix.h`. The grid font is
  ASCII only, and scrolling blocks, so keep lines to about four words.
- Don't block `loop()` anywhere else: the scan bar and swing run on `millis()`
  timers.
- If you change pins, update `WIRING.md` in the same change.
- The webcam page must keep working with no board and no bridge (it picks
  verdicts itself), and the bridge must keep working with no board.
- Never call the Anthropic API directly or ask for an API key. Claude is
  reached only through `bridge.py` running `claude -p`.

## How to check a change

```bash
python tests/test_bridge.py                               # bridge tests, no board needed
python bridge/bridge.py --choir --fake                    # whole show with canned replies (no Claude use)
python upload.py sketches/choir_stage                     # put the stage sketch on the board
python bridge/bridge.py --choir                           # the real thing: open http://127.0.0.1:8000
```

The page has a demo mode (`?demo` or the "Demo with pretend people" button) for
testing without a webcam. To test the board on its own, open a serial monitor
at 115200 baud and type `SCAN`, then `LED green`, `SERVO 155`,
`SAY Jingle on, elf!`, then `SCAN`, `LED red`, `SERVO 25`.

On Windows, type `py` instead of `python`. On a Mac, type `python3`.

## Status (12 December 2026)

- **Done and checked in an emulator / browser:** stage sketch (compiles for the
  R4; scan, swing, faces, tree all behave correctly in a logic test), bridge
  choir mode (all 14 tests pass), webcam page in demo mode (no errors).
- **Added: two-colour LED, 7-colour flash LED and big sound sensor.** Their
  logic is checked in a PC test harness: opposite colours while scanning,
  twinkling while waiting, one `EVENT loud` per cheer, ignoring short shouts
  and a long loud choir. Not yet compiled for the R4: `python upload.py
  sketches/choir_stage` compiles it before uploading.
- **Not yet tested on the real board:** the LED grid pictures, the servo
  angles against the cardboard cards, the sound sensor's sensitivity in the
  room, and a real webcam in the room.
- **Work on branch `claude/busy-allen-tdl1n5`.** It has both teammates' work.
