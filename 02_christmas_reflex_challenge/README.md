# Project 2 — Christmas Reflex Challenge

Press **START**. The yellow "star" goes steady: *get ready*. After a random 1.5–5 s wait, the **RED** or **GREEN**
LED lights up, and the player must hit the **matching** button as fast as possible. The reaction time is measured with
`millis()` and printed to the Serial Monitor along with the session's best time. It's also shown as a rating on the
LEDs: 5 green flashes means under 250 ms, down to 1 flash for slower than 600 ms. Pressing early is a **false start**
(low buzz). The wrong colour, or no press within 2 s, is a **fail**. Then it resets for the next player.

## Christmas music
| Moment | Sound |
|---|---|
| START pressed | "Get ready" beep |
| Good reaction | **Deck the Halls**: "fa-la-la-la-la, la-la-la-la" |
| **New best time** | **Jingle Bells**: "jingle bells, jingle bells, jingle all the way!" |
| Wrong colour / too slow | Sad "wah-wah-wah-waaah" |
| False start | Harsh 150 Hz penalty buzz |

Sketch: [`02_christmas_reflex_challenge.ino`](02_christmas_reflex_challenge.ino) (no libraries).

## Component inventory
| Qty | Part | Notes |
|---|---|---|
| 1 | Arduino Uno + USB | |
| 3 | Tactile push buttons (12 mm are nicest) | START, RED, GREEN. Colour caps help |
| 1 | Red LED, 1 Green LED, 1 Yellow LED | |
| 3 | 220 Ω resistor | LEDs |
| 1 | Passive buzzer + 100 Ω resistor | |
| 1 | Breadboard + ~15 jumpers | |

No resistors are needed for the buttons: the sketch uses the Uno's **internal pull-ups** (`INPUT_PULLUP`).

## Pin mapping
| Arduino pin | Connects to | Via |
|---|---|---|
| D2 | START button (other leg → GND) | direct |
| D3 | RED button (other leg → GND) | direct |
| D4 | GREEN button (other leg → GND) | direct |
| D9 | Red LED anode | 220 Ω |
| D10 | Green LED anode | 220 Ω |
| D11 | Yellow "star" LED anode | 220 Ω |
| D8 | Passive buzzer + | 100 Ω |
| GND | LED cathodes, buzzer −, all button second legs | — |
| A0 | leave unconnected (random seed) | — |

## Power
Total about 60 mA at most, so USB power is fine. No external supply is needed.

## Physical assembly
1. 5V isn't needed. Just connect **GND** to the breadboard − rail.
2. Buttons straddle the breadboard's centre gap. For each button, connect one leg to its Arduino pin (D2/D3/D4) and the
   **diagonally opposite** leg to the − rail. Diagonal legs are always the switched pair, which avoids the classic
   "button always pressed" mistake.
3. Each LED: long leg → 220 Ω → its pin (D9 red, D10 green, D11 yellow). Short leg → − rail.
   Put the red LED beside the red button and the green LED beside the green button.
4. Buzzer: + → 100 Ω → D8; − → − rail.
5. Upload, open the Serial Monitor at 9600 baud, and press START.

## How it works
* A small `Button` struct gives **10 ms debouncing** (short enough for quick clicks in Cirkit's simulator) and fires a "pressed" event once per press. Holding a button can't
  cheat the game.
* The reaction time uses the moment the button contact **first closed**, not when the debounce confirmed it, so the
  debounce delay isn't added to the player's time. (This was a real bug, found and fixed in simulation: before the fix,
  a 289 ms press read as 314 ms.)
* A press during the random wait is a false start. So is a press that began before the light came on but was confirmed
  just after it.
* The random sequence is re-seeded from `micros()` when START is pressed (human timing), so wait times and colours
  can't be predicted.
* Everything is a `millis()` state machine. There is no `delay()`.
* The `State` type is defined at the very top of the sketch. The Arduino IDE inserts auto-generated function prototypes
  above the first function, and with `State` defined lower down, the real Arduino build failed with "'State' was not
  declared". That bug was found by compiling with arduino-cli and is now fixed.

## Verification status
* **Compiles:** yes, with arduino-cli 1.6.0, board "Arduino Uno": 6,512 B flash / 274 B RAM, no sketch warnings.
* **Simulated:** yes, in simavr ([`sim/scenario.txt`](sim/scenario.txt), [`sim/sim_log.txt`](sim/sim_log.txt)). Five rounds:
  correct press 289 ms after the green LED → "Reaction time: 289 ms" + new best + Jingle Bells; press during the wait →
  FALSE START + buzz; red lit + green pressed → "Wrong colour" + sad wah; no press → "Too slow" after 2 s; a 450 ms
  press → not a best, plays fa-la-la. Every tune was checked note by note. It returned to "Press START" after each round.

## Recreating it in Cirkit Designer
Add an Uno, 3 push buttons, 3 LEDs, 3 × 220 Ω, 1 × 100 Ω and a buzzer. Wire them per the table, paste the code,
compile and simulate (click the buttons in simulation). If Cirkit's button part has only 2 pins, wire pin↔button↔GND.

## Optional enhancement
A 16×2 LCD could display the times, but the plain `LiquidCrystal` library needs 6 extra wires, and the I²C version needs
an external library. The Serial Monitor (or a laptop screen facing the crowd) works fine.

**Difficulty:** ★★☆☆☆ (easy) · **Assembly time:** 25–40 min.
