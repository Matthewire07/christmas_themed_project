# Project 4 (original) — Jingle Spin: the Dancing Christmas Tree Carousel

A small Christmas tree (card cone, 3D print, or a mini tree with ornaments) sits on a stepper motor in the middle of a
ring of 4 coloured LEDs. Press the big button and the show starts: the tree turns, the lights chase around the base in
step with it, and a **Christmas playlist** plays. Visitors work the **"magic crank"** (a potentiometer knob):
centre = pause, right = clockwise, left = anticlockwise, and the further you turn, the faster it goes. **The music tempo
follows the speed**, so cranking it hard gives chipmunk-speed Jingle Bells, which is very memorable. When idle, the
LEDs run a slow "attract mode" chase to draw people over.

## Christmas music
A playlist of traditional carols plays during the show, moving on to the next one after each song:
1. **Jingle Bells** (full chorus)
2. **We Wish You a Merry Christmas**
3. **Deck the Halls**
4. **O Christmas Tree**

The tempo follows the crank: a quarter note lasts 300 ms when slow and 140 ms at full speed. The music pauses when the
tree pauses. Each new show carries on with the next song, so repeat visitors hear something different.

Sketch: [`04_jingle_spin_carousel.ino`](04_jingle_spin_carousel.ino) (no libraries; drives the stepper directly).

## Component inventory
| Qty | Part | Notes |
|---|---|---|
| 1 | Arduino Uno + USB | |
| 1 | 28BYJ-48 5 V stepper motor | In most Arduino starter kits |
| 1 | ULN2003 driver board | Usually sold with the 28BYJ-48 |
| 1 | 10 kΩ potentiometer (rotary) | The "magic crank": add a big knob |
| 1 | Push button (big arcade-style if possible) | Start/stop |
| 4 | LEDs: red, green, yellow, blue | Ring around the base |
| 4 | 220 Ω resistor | |
| 1 | Passive buzzer + 100 Ω resistor | |
| — | Card disc + cone tree, hot glue / Blu-Tack | Glue the disc onto the motor shaft |
| — | Optional: 5 V supply (4×AA ≈ 6 V also works) for the motor | See Power |

## Pin mapping
| Arduino pin | Connects to | Via |
|---|---|---|
| D8 | ULN2003 IN1 | direct |
| D9 | ULN2003 IN2 | direct |
| D10 | ULN2003 IN3 | direct |
| D11 | ULN2003 IN4 | direct |
| 5V (or external 5 V) | ULN2003 + (VCC) | — |
| GND | ULN2003 − (GND) | — |
| — | 28BYJ-48 plug → ULN2003 white socket | keyed connector |
| D2 | Start button (other leg → GND) | internal pull-up |
| A0 | Potentiometer middle pin (wiper) | — |
| 5V / GND | Potentiometer outer pins | — |
| D4 / D5 / D6 / D7 | Red / Green / Yellow / Blue LED anodes | 220 Ω each |
| D3 | Passive buzzer + | 100 Ω |
| GND | LED cathodes, buzzer − | — |

## Power
* The 28BYJ-48 draws about **240 mA** while stepping. Together with the LEDs and buzzer that's about 300 mA. That's OK
  from a good USB port, but if the Uno resets or the motor stutters, power the **ULN2003 board from a separate 5 V
  supply** (or 4×AA) and **connect that supply's GND to the Arduino GND**.
* The sketch **switches the motor coils off whenever the tree is paused or the show is off**, so the motor doesn't get
  hot sitting still.
* Never connect the motor directly to Arduino pins. Always go through the ULN2003.

## Physical assembly
1. **5V** → + rail, **GND** → − rail.
2. Plug the motor into the ULN2003 board. Wire IN1–IN4 → D8–D11. Wire the board's + → + rail and − → − rail
   (or to an external 5 V supply, with a shared GND).
3. **Pot:** outer legs to + and − rails, middle leg → A0.
4. **Button:** one leg → D2, the diagonal leg → − rail.
5. **LEDs:** each long leg → 220 Ω → D4, D5, D6, D7 in order (red, green, yellow, blue); short legs → − rail.
   Place them in a circle, in that order, around the motor. That way the chase visibly "orbits" with the tree.
6. **Buzzer:** + → 100 Ω → D3, − → − rail.
7. **Mechanism:** hot-glue a card disc (≈8 cm) onto the motor's flattened shaft and stand the tree on it. Keep it light
   (under 100 g): the 28BYJ-48 is geared, so it's strong but slow (about 12 rpm max). That's ideal for a
   gently spinning display.
8. Upload, centre the knob, press the button, and turn the knob.

## How it works
* **Half-step drive** (8-phase sequence) straight to the ULN2003, timed with `micros()`, without the Stepper library
  (which blocks). The step interval runs from 6 ms (slow) to 1.2 ms (≈12 rpm, a safe maximum for the 28BYJ-48).
* The pot has a **dead zone** around the centre, so "pause" is easy to find.
* The LED chase position comes from the motor step count. It moves in the same direction and at the same speed as the tree.
* The music is a non-blocking note sequencer (the `TunePlayer` class, with songs stored in flash memory). Its tempo is
  linked to motor speed, and it pauses when the tree pauses.
* The show auto-stops after 60 s, ready for the next visitor.

## Verification status
* **Compiles:** yes, with arduino-cli 1.6.0, board "Arduino Uno": 6,160 B flash / 385 B RAM, no sketch warnings.
* **Simulated:** yes, in simavr, with the coil outputs measured ([`sim/scenario.txt`](sim/scenario.txt), [`sim/sim_log.txt`](sim/sim_log.txt)):
  attract chase while idle; button starts the show; half crank ≈ 3.9 ms per step (calculated 3.93 ms); full crank
  ≈ 1.28 ms per step; anticlockwise reverses the coil sequence and the LED chase (D7→D6→D5→D4); centre stops stepping
  and releases the coils; the show starts with Jingle Bells (checked note by note) and moves on to the next carol when
  a song ends; button stops the show.
* **Not simulated:** the physical motor's torque and its mechanical load. Simulators generally don't model the
  28BYJ-48 + ULN2003 mechanically. If Cirkit Designer can't simulate this motor, put 4 LEDs (with 220 Ω) on D8–D11 to
  stand in for the coils (the real ULN2003 board has those LEDs built in) and you'll see the step pattern.

## Potential problems
* The motor stutters or hums without turning: IN1–IN4 are in the wrong order (check D8→IN1 … D11→IN4), or the supply is too weak.
* The tree wobbles: centre the disc carefully and keep the weight low.

**Difficulty:** ★★★☆☆ (moderate; the mechanics take the time) · **Assembly time:** 60–90 min including the tree and base.
