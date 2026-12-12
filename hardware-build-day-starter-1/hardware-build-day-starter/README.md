# CBC Hardware Build Day starter kit

> **Our team's project: Santa's Naughty or Nice Choir.** What we're building and
> what the Arduino does in it: [`ARDUINO_PLAN.md`](ARDUINO_PLAN.md). Claude: read
> that file before changing the code.

Everything a team needs to make an Arduino gadget that reacts to the world with
Claude's help, without an API key.

## How the Claude part works

Claude does two jobs on the day:

1. **Builder.** Open Claude Code in this folder and ask for what you want.
   Claude Code writes the Arduino code, uploads it to the board, reads what the
   board prints and fixes bugs. `CLAUDE.md` tells it the hardware facts and the
   wiring rules, and `WIRING.md` tells it what's on which pin.
2. **Brain.** While the gadget runs, `bridge/bridge.py` on the laptop listens to
   the board over the USB cable. When the board reports an event (a button press,
   someone getting close), the bridge asks Claude through Claude Code's
   non-interactive mode (`claude -p`), which uses the laptop's normal Claude
   login. Claude replies with a short line, a servo angle and an LED colour, and
   the bridge sends those back to the board.

```
sensors -> UNO R4 --USB--> bridge.py --> claude -p (your Claude login)
                 <-- SAY / SERVO / LED <--
```

Each reply takes about 2 to 3 seconds with the default fast model (Haiku). The
bridge waits 8 seconds between questions and asks Claude at most 20 times in any
10 minutes, so a sensor that fires all the time can't use up anyone's limit.
Past that, the gadget says the backup lines at the bottom of
`bridge/personality.txt`. Building with Claude Code uses far more of the limit
than the gadget does, so go easy on Claude on the morning of the event.

## Before the day (at home, on good Wi-Fi, 10 to 30 minutes)

Claude Code needs a **paid Claude plan** (Pro or Max). The free plan doesn't
include it, and neither does Northumbria's Claude for Education licence. If you
still have Claude Console API credits, Claude Code can use those instead: log in
with `claude auth login --console`. No paid plan, or only a Chromebook or iPad?
Come anyway: you'll be teamed with someone who has one, and you'll be the Maker.
Do "Doing it by hand" below if your laptop can.

1. **Install Claude Code and log in.** Open Terminal (Mac: press Cmd and Space,
   type Terminal) or PowerShell (Windows: press Start, type PowerShell), paste
   the line for your laptop and press Enter:
   - Mac or Linux: `curl -fsSL https://claude.ai/install.sh | bash`
   - Windows: `irm https://claude.ai/install.ps1 | iex`

   Then type `claude`, press Enter and log in. Windows needs Windows 10 (1809)
   or newer. (The official instructions: https://code.claude.com/docs/en/setup)
2. **Let Claude Code do the rest.** Save this zip in your Downloads folder, then
   paste this into Claude Code:

   > Set me up for Hardware Build Day. Unzip hardware-build-day-starter.zip from
   > my Downloads into my home folder, then follow SETUP.md inside it.

   It installs whatever's missing (Python, Arduino CLI, the UNO R4 board package
   and libraries), asking before each step. Then it proves it all works by
   building the gadget's code and asking Claude one question. You're done when
   it says **All good!**

Nothing needs `pip install`: the serial library comes with this folder, in
`bridge/vendor`.

### Doing it by hand

For anyone without Claude Code, or who'd rather do it themselves:

1. **Python 3.9 or newer.**
   - Windows: install the "Python install manager" from the Microsoft Store (or
     python.org), then type `py install default`. Use `py` wherever this README
     says `python`.
   - Mac: type `python3` in Terminal. If a window offers the command line
     developer tools, click Install. Use `python3` wherever this README says
     `python`.
   - Ubuntu: it's already there. Also run `sudo usermod -aG dialout $USER`, then
     log out and back in, so you're allowed to use the USB port.
2. **Arduino CLI** from https://arduino.github.io/arduino-cli (put it in a folder
   on your PATH), then, once:
   ```bash
   arduino-cli core update-index
   arduino-cli core install arduino:renesas_uno
   arduino-cli lib install ArduinoGraphics Servo "DHT sensor library" "Adafruit Unified Sensor"
   ```
   On Windows, close and reopen PowerShell after installing anything. The board
   package needs about 1 GB free.
3. **This folder**, unzipped into your home folder.
4. **Check it:** `python check_setup.py` prints OK, FIX or NOTE for each item.
   With Claude Code, `python check_setup.py --full` also builds the gadget's
   code and asks Claude one question.

## On the day

On Windows, type `py` wherever this README says `python`; on a Mac or Linux,
type `python3`.

1. Plug in the UNO R4 with the taped USB-C cable (some cables only charge).
2. Open Claude Code in this folder and ask, for example: *"Upload the starter
   sketch, then make the LED matrix scroll our team name: SPARE PARTS."*
3. Start the bridge: `python bridge/bridge.py`. Press the button: Claude's reply
   scrolls across the board's LED grid.
4. Make it yours:
   - rewrite the character and the backup lines in `bridge/personality.txt`
   - add sensors (and add them to `WIRING.md`), and send their readings in the
     events, e.g. `EVENT near distance=18`
   - ask Claude Code to add new behaviours

To upload new code, ask Claude Code or run `python upload.py`. It pauses the
bridge while it uploads, and the bridge reconnects by itself.

Every line the gadget says is also printed in big letters in the bridge window.
For demos, zoom the terminal in (Ctrl and +, or Cmd and + on a Mac).

**Testing without a board:** `python bridge/bridge.py --keyboard` lets you type
events and see what Claude would send back. `--fake` uses canned replies instead
of Claude, for testing wiring.

### No Claude Code on your laptop?

You can still build a whole gadget:

1. Your teammate's laptop runs Claude Code. If nobody in the team has it, ask a
   helper.
2. Free Claude (claude.ai in your browser) can still write code: describe what
   you want, paste its sketch into `sketches/claude_gadget/claude_gadget.ino`,
   and run `python upload.py` to send it to the board.
3. Run the bridge with `python bridge/bridge.py --offline`. It needs no Claude at
   all: the gadget says the backup lines from `bridge/personality.txt`, so write
   good ones (free Claude can help with those too).

## The Naughty or Nice Choir

Our project: the laptop webcam gives everyone a NICE or NAUGHTY Christmas mask
and a character name, and each person adds a voice to a carol. Claude is Santa's
List judge, and the board is the stage: while Claude decides, the LED flashes
red and green, a scan bar sweeps the LED grid and Santa's cardboard arm swings to
and fro; then the LED goes green or red, the grid shows a smiley (NICE) or angry
(NAUGHTY) face, the arm points at the verdict and the grid scrolls Claude's line.

1. Upload the stage sketch: `python upload.py sketches/choir_stage`
2. Start the bridge with the camera page: `python bridge/bridge.py --choir`
3. Open http://127.0.0.1:8000 in Chrome or Edge, allow the camera and click
   **Start the choir**.

No board? The page still works: the bridge says "No board yet" and carries on.
No bridge? Open the page any other way and it picks verdicts itself. Add
`?demo` to the address for pretend people, `?debug` for the face boxes and
`?mask=santa` (or reindeer, snowman, devilelf, coal, grump) to try a mask on.
`python bridge/bridge.py --choir --fake` tests the whole thing without Claude.

## Safety rules for the R4 (these are borrowed boards)

- Unplug the board before you move wires.
- R4 pins only supply 8 mA. LEDs need a 1k resistor in series unless the module
  already has resistors. Never drive a buzzer, motor or bare relay straight from
  a pin.
- Keep what the servo moves light: a stalled servo resets the board. The starter
  code keeps it between 10 and 170 degrees, moves it gently and switches it off
  once it arrives. Keep that when you change the code.
- The motion sensor outputs 3.3V: wire it to an analogue pin (A0 in the sketch).
- Relay: low voltage only. No flame sensor indoors.

## Troubleshooting

| Problem | Fix |
| - | - |
| The board doesn't show up | Use a taped cable: some cables only charge. Then `arduino-cli board list`. |
| `Couldn't open ... port` | Another program is using it: close any serial monitor, or upload with `python upload.py`. |
| The bridge says `Waiting for the board to come back` | The board reset or was unplugged. It reconnects by itself once the board is back. |
| `Claude problem: Not logged in` | Run `claude` once in a terminal and log in. |
| `Claude problem: ... limit` | That account hit its usage limit. The gadget uses backup lines; run the bridge on a teammate's laptop to get Claude back. |
| `cap reached` | The gadget asked Claude 20 times in 10 minutes. A sensor is probably firing by itself: fix that, or raise the cap with `--max-calls 30`. |
| Nothing scrolls | Check the bridge shows `-> SAY ...`; if not, check the event arrived (`event: ...`). |
| The code runs but nothing happens | Check `WIRING.md` against the real wires and tell Claude which pins you used. |
| Random "motion" events | Set `MOTION_SENSOR_CONNECTED` to true only once the sensor is wired; turn its sensitivity screw down; adjust `MOTION_THRESHOLD`. |
| Button fires constantly | Unplug and replug the board with the button *not* pressed: it learns "not pressed" at startup. |
| The board keeps resetting | The servo is overloaded: make what it moves lighter. |

## Fair use

Each person runs the bridge on their own laptop with their own Claude account.
Don't share a login, run the bridge for someone else's account, or run one
account for the whole room: Anthropic's terms don't allow sharing account logins.

## For organisers: what's been tested

- `bridge.py` was tested end to end against a simulated board, including a real
  Claude Code call (2 to 3 seconds, reply within the length limit, plain ASCII),
  the cooldown, the call cap and backup lines, offline mode on a laptop with no
  Claude Code, pausing for an upload and reconnecting, and the logged-out
  fallback. Run `python tests/test_bridge.py`
  (Linux or macOS) to repeat it, or add `--real` to include a real Claude call.
- The sketch compiles for a real UNO R4 WiFi (Arduino CLI 1.6.0, board package
  renesas_uno 1.6.0, with the ArduinoGraphics, Servo and DHT libraries): it uses
  24% of the flash and 26% of the memory. It hasn't been uploaded to a real
  board yet: do that once on a borrowed R4 before the day.
- `check_setup.py --full` was run on Linux with Python 3.9 (what Macs come with)
  and 3.13, with no Python packages installed: a real compile and a real Claude
  reply. `upload.py` finds Arduino CLI even when it isn't on PATH.
- Salman ran the kit on an Apple silicon Mac with Python 3.9.6 and 3.15: the
  setup check, the build, the Claude test, the bridge tests, an upload with no
  board and keyboard mode all worked. Setup took about 10 minutes with Apple's
  command line developer tools already installed, and 20 to 30 minutes on a
  brand-new Mac.
- SETUP.md's Mac and Linux install commands were also run as written on Linux.
  Muhammad ran the one-prompt setup on Windows too, and it worked.
