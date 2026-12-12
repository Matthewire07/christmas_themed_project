# CBC Hardware Build Day: Claude gadget

This folder is a starter for a beginner hardware build day. Teams of two build a
small gadget on an **Arduino UNO R4 WiFi** with parts from a 37-in-1 sensor kit,
plus a servo, a distance sensor and a motion sensor, and the gadget reacts to
the world with Claude's help. The people you're helping are mostly beginners:
explain wiring step by step, one connection at a time, in plain words.

**Asked to set up this laptop, or something's missing?** Follow `SETUP.md`: it
installs everything and ends with `python check_setup.py --full`.

## How the pieces fit

```
sensors -> UNO R4 --USB cable--> bridge/bridge.py on the laptop --> claude -p
                 <-- SAY / SERVO / LED / BEEP commands <--
```

- `sketches/claude_gadget/claude_gadget.ino` runs on the board.
- `bridge/bridge.py` runs on the laptop. It asks Claude through Claude Code's
  non-interactive mode (`claude -p`) using this laptop's own Claude login.
- `bridge/personality.txt` is the gadget's character, with backup lines at the
  bottom. Teams edit it.
- `WIRING.md` says which part is on which pin.

### The Naughty or Nice Choir (this team's project)

**Read `ARDUINO_PLAN.md` first:** it says what the team is building and exactly
what the Arduino must do at each moment of the show.

```
laptop webcam -> web/index.html (MediaPipe face finder, masks, Web Audio choir)
    -- POST /api/choir {"event":"arrived","faces":N,"part":"Melody"} -->
bridge/bridge.py --choir (serves web/ on 127.0.0.1:8000, asks claude -p)
    -- SCAN, then LED / SERVO / SAY --> sketches/choir_stage on the UNO R4
```

- `web/index.html` is one file with no build step. It gives each face a stable ID
  (seen 0.4 s to arrive, missing 1.5 s to leave), so it posts once per new
  person, never per frame. With no bridge it picks verdicts locally.
- `bridge/personality_choir.txt` is the judge's character and backup lines.
  Choir verdicts use the same `claude -p` call, cooldown, cap and backup lines
  as board events; a person arriving during the cooldown gets an instant random
  verdict (LED and SERVO, no SAY) instead of a Claude call.
- `sketches/choir_stage/choir_stage.ino` is the starter sketch plus `SCAN`
  (flash red and green, a scan bar sweeping the grid, Santa's arm swinging
  gently between 60 and 120 degrees), a NICE smiley or NAUGHTY angry face on
  `LED green` / `LED red`, and a Christmas tree between people. A two-colour LED
  (D10/D11) flashes opposite the RGB LED while scanning and twinkles while
  waiting; the big sound sensor (A1) sends `EVENT loud level=<n>` once per cheer. The scan bar,
  swing and faces come from the team's Naughty or Nice Detector
  (`sketches/naughty_or_nice`, which also works on its own with the HC-SR04).

### Serial protocol (plain text lines, 115200 baud)

| Direction | Line | Meaning |
| - | - | - |
| board -> laptop | `EVENT <name> [key=value ...]` | something happened, e.g. `EVENT near distance=18` |
| board -> laptop | `LOG <text>` | debug text, printed by the bridge |
| board -> laptop | `EVENT loud level=<n>` | choir sketch: the room cheered or sang up (once per cheer) |
| laptop -> board | `SAY <text>` | scroll text on the LED grid (ASCII, up to 32 characters) |
| laptop -> board | `SERVO <0-180>` | move the servo |
| laptop -> board | `LED <colour>` | off, red, green, blue, yellow, purple or white |
| laptop -> board | `BEEP <ms>` | buzzer, only if a transistor-driven buzzer is fitted |
| laptop -> board | `SCAN` | choir sketch only: flash red and green, sweep the grid and swing the arm until the next `LED` |

Add new event names and `key=value` readings freely. Keep the line format.

## Rules for helping on this project

- **Read `WIRING.md` before writing or changing code, and keep it up to date.**
  You can't see the breadboard. When you tell the team how to wire something,
  update `WIRING.md` too. If the code's pins and `WIRING.md` disagree, or the
  board behaves as if a part is on another pin, ask the team which pin they used.
- **Upload with `python upload.py`** (Windows: `py upload.py`; Mac and Linux:
  `python3 upload.py`; another sketch:
  `python upload.py sketches/<name>`). It compiles, tells a running bridge to
  let go of the port, uploads, and the bridge reconnects by itself. Don't stop
  the bridge yourself, and don't run `arduino-cli upload` while it's running.
- **Never call the Anthropic API directly, and never ask for an API key.** Nobody
  has one. Claude is reached only through `bridge.py`, which runs `claude -p`.
- **Don't add `--bare` to the `claude -p` call.** Bare mode ignores the Claude
  login and needs an API key.
- **Events fire on changes, not states.** Send `EVENT near` once when someone
  arrives (the distance drops below a threshold), not on every loop while they
  stay; wait until they leave (with some hysteresis) before it can fire again.
  Each event can cost a Claude call, and the bridge caps them (20 in 10 minutes
  by default), so a sensor that fires all the time silences the gadget.
- Keep gadget lines short: about four words. The 12x8 grid scrolls slowly and
  the board can't do anything else while it scrolls.
- Before running a command that stops or kills a program, explain what it does
  in one line: the person approving it may be new to this.

## UNO R4 WiFi facts that catch people out

- **8 mA per pin.** The R4's I/O pins supply far less current than the older
  UNO R3 these sensor modules were designed for.
  - LEDs: put a 1k resistor in series on each colour unless the module already
    has resistors on its board.
  - Never drive a buzzer, motor or bare relay straight from a pin. Use a module
    with its own transistor driver, or power it from 5V.
  - Servos: signal wire to a pin, power from the 5V pin. A servo pushing a heavy
    load or its own end stop draws enough current to reset the board. Move it
    with the sketch's `moveServo()`, which keeps it between 10 and 170 degrees,
    moves it in small steps, and lets `restServo()` switch it off once it has
    arrived. Don't call `servo.write()` directly for big moves, and keep
    `restServo()` in `loop()`. Keep what it moves light (cardboard).
- **5V logic.** A 3.3V signal is not read reliably as HIGH on most digital pins.
  The HC-SR501 motion sensor outputs 3.3V: wire it to an analogue pin and treat
  `analogRead() > 400` as motion. It needs 30 to 60 seconds to settle after
  power-up, and its sensitivity screw is usually set too high.
- **Built-in 12x8 LED grid.** Use `Arduino_LED_Matrix` with `ArduinoGraphics`,
  and include `ArduinoGraphics.h` before `Arduino_LED_Matrix.h`. The font is
  ASCII only. `endText(SCROLL_LEFT)` blocks until the text has scrolled.
- **No campus Wi-Fi.** The board probably can't join eduroam (WPA2-Enterprise).
  That's fine: the laptop talks to Claude, not the board.

## Sensor notes

The 37-in-1 kit's contents vary by batch, so check what's in the box. Usually
there's a DHT11 temperature and humidity sensor, sound, light, touch, tilt,
shock, reed and Hall sensors, an IR receiver, a joystick, a button, RGB and
two-colour LEDs and a relay. The laser modules have been taken out. Most modules
have three pins: S (signal), + (5V) and - (GND).

- **HC-SR04 distance sensor:** use `pulseIn(echo, HIGH, 30000)` so a missed echo
  can't hang the loop. A reading of 0 means no echo, not "something touching
  it": ignore 0 and anything over 400 cm, and take the median of 3 to 5 readings.
- **DHT11:** needs the "DHT sensor library" and "Adafruit Unified Sensor"
  libraries: `arduino-cli lib install "DHT sensor library" "Adafruit Unified Sensor"`.
  Read it at most once every 2 seconds.
- **Touch, sound and motion modules** have a sensitivity screw. If one fires by
  itself, suggest turning the screw before changing the code.
- No magnet is included: the reed switch and Hall sensors need one (a fridge
  magnet, or a phone with a magnetic back, works).
- Don't use the flame sensor indoors. Relay: low-voltage loads only, never mains.

## Commands

```bash
python check_setup.py                                     # is this laptop ready? (Windows: py, Mac: python3)
python check_setup.py --full                              # also builds the sketch and asks Claude once
arduino-cli board list                                    # find the board's port
python upload.py                                          # compile + upload, pausing the bridge
python bridge/bridge.py                                   # start the bridge
python bridge/bridge.py --keyboard                        # test Claude with no board
python bridge/bridge.py --offline                         # no Claude Code: say the backup lines
python bridge/bridge.py --choir                           # choir: camera page on http://127.0.0.1:8000
python upload.py sketches/choir_stage                     # the choir's board sketch
python tests/test_bridge.py                               # the bridge's tests, no board needed (Mac and Linux; not unittest)
arduino-cli lib install "DHT sensor library" "Adafruit Unified Sensor"
```

If `arduino-cli` isn't found by name, the terminal was opened before it was
installed: `check_setup.py` prints where it is, and `upload.py` finds it anyway.
On Windows, type `py` wherever this says `python`; on Mac and Linux, type `python3`.
