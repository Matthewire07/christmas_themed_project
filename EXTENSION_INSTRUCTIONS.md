# Instructions for Claude in Chrome: build all four projects in Cirkit Designer

You are working in the user's Chrome, which is already logged in to Cirkit Designer (https://app.cirkitdesigner.com)
and GitHub. Build the four Arduino Uno projects below. **Use one new browser tab per project.** Work through them in
order and don't stop between projects to ask permission. Only stop if a login, payment or subscription prompt appears,
or if something can't be done.

## Rules
* Use the **free** plan only. Never start a trial, enter payment details, or accept an upgrade. Skip or close any upsell pop-up.
* Don't rely on Cirkit's AI to do the wiring. Place the parts and draw the wires yourself, exactly as listed. If you do
  use the AI, **check every wire against the list afterwards**.
* Get each sketch from GitHub: open the `.ino` link, click **Raw** (or the copy-file button), copy **all** of the text,
  and paste it into the project's code editor, replacing any default code.
* After wiring and code: **compile/verify**, then **run the simulation**. Report honestly. If a compile error appears,
  quote it exactly. If a part can't be simulated, say so and don't claim the simulation worked.
* **Save** each project with the given name and copy its **share link** if one is offered.
* Choose a **passive** buzzer if Cirkit offers both passive and active. Resistor values must be exactly as listed.
* "GND" wires: every listed GND connection must go to an Arduino GND pin (using a breadboard ground rail is fine).

Code folder (branch `claude/busy-allen-tdl1n5`):
https://github.com/Matthewire07/christmas_themed_project/tree/claude/busy-allen-tdl1n5

---

## Tab 1: "Santa's Naughty or Nice Detector"
Code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/01_naughty_or_nice_detector/01_naughty_or_nice_detector.ino

Parts: Arduino Uno · HC-SR04 ultrasonic sensor · SG90 servo · red LED · green LED · 2× 220 Ω resistor · 1× 100 Ω resistor ·
passive buzzer · (optional) 470 µF capacitor across the servo's 5V/GND.

Wiring:
| From | To |
|---|---|
| Uno 5V | HC-SR04 VCC, servo + (red) |
| Uno GND | HC-SR04 GND, servo − (brown), red LED cathode, green LED cathode, buzzer − |
| Uno D9 | HC-SR04 TRIG |
| Uno D10 | HC-SR04 ECHO |
| Uno D6 | servo signal (orange) |
| Uno D4 | 220 Ω → red LED anode |
| Uno D5 | 220 Ω → green LED anode |
| Uno D8 | 100 Ω → buzzer + |
| Uno A0 | nothing (leave unconnected) |

Simulation test: set the HC-SR04 distance to under 50 cm. Expected: the LEDs flash, the servo sweeps, and after about
3.5 s the Serial Monitor shows "VERDICT: NICE" or "VERDICT: NAUGHTY". Set the distance above 80 cm to reset.

## Tab 2: "Christmas Reflex Challenge"
Code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/02_christmas_reflex_challenge/02_christmas_reflex_challenge.ino

Parts: Arduino Uno · 3 push buttons (START, RED, GREEN) · red, green and yellow LEDs · 3× 220 Ω · 1× 100 Ω · passive buzzer.
No button resistors (the code uses internal pull-ups).

Wiring:
| From | To |
|---|---|
| Uno D2 | START button, other side → GND |
| Uno D3 | RED button, other side → GND |
| Uno D4 | GREEN button, other side → GND |
| Uno D9 | 220 Ω → red LED anode |
| Uno D10 | 220 Ω → green LED anode |
| Uno D11 | 220 Ω → yellow LED anode |
| Uno D8 | 100 Ω → buzzer + |
| Uno GND | all LED cathodes, buzzer −, buttons' other sides |

Simulation test: click START, wait for the red or green LED, then click the matching button. The Serial Monitor shows "Reaction time: … ms".

## Tab 3: "Grinch Cookie-Jar Alarm"
Code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/03_grinch_cookie_alarm/03_grinch_cookie_alarm.ino

Parts: Arduino Uno · photoresistor (LDR) · 10 kΩ resistor · 1 push button · red, blue and green LEDs · 3× 220 Ω · 1× 100 Ω · passive buzzer.
(If Cirkit only has an "LDR/photoresistor module" with an analog output pin: VCC → 5V, GND → GND, AO → A0, and skip the 10 kΩ. The sketch works with either.)

Wiring:
| From | To |
|---|---|
| Uno 5V | LDR leg 1 |
| Uno A0 | LDR leg 2 **and** one end of the 10 kΩ |
| Uno GND | other end of the 10 kΩ |
| Uno D2 | push button, other side → GND |
| Uno D5 | 220 Ω → red LED anode |
| Uno D6 | 220 Ω → blue LED anode |
| Uno D7 | 220 Ω → green LED anode |
| Uno D8 | 100 Ω → buzzer + |
| Uno GND | all LED cathodes, buzzer − |

Simulation test: start with the LDR bright (calibration takes 2 s), then make it dark: the green LED goes steady (armed).
Make it bright again: the alarm sounds with red/blue flashing.

## Tab 4: "Jingle Spin Carousel"
Code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/04_jingle_spin_carousel/04_jingle_spin_carousel.ino

Parts: Arduino Uno · 28BYJ-48 stepper motor · ULN2003 driver board · 10 kΩ potentiometer · 1 push button ·
red, green, yellow and blue LEDs · 4× 220 Ω · 1× 100 Ω · passive buzzer.

Wiring:
| From | To |
|---|---|
| Uno D8 / D9 / D10 / D11 | ULN2003 IN1 / IN2 / IN3 / IN4 |
| Uno 5V | ULN2003 VCC (+), potentiometer outer pin 1 |
| Uno GND | ULN2003 GND (−), potentiometer outer pin 2 |
| ULN2003 motor output | 28BYJ-48 |
| Uno A0 | potentiometer middle pin (wiper) |
| Uno D2 | push button, other side → GND |
| Uno D4 / D5 / D6 / D7 | 220 Ω → red / green / yellow / blue LED anodes |
| Uno D3 | 100 Ω → buzzer + |
| Uno GND | all LED cathodes, buzzer − |

If the 28BYJ-48 or ULN2003 isn't in Cirkit's library, or can't be simulated: put 4 extra LEDs (each with a 220 Ω
resistor to GND) on D8–D11 instead, and report this substitution.
Simulation test: click the button, then turn the potentiometer away from the middle. The motor (or D8–D11 LEDs) steps,
the D4–D7 LEDs chase, and the buzzer plays.

---

## Final report (give this to the user at the end)
For each of the four projects: project name · share link · compile result (pass/fail + exact error) · simulation result
(what you observed, or "not simulatable: <part>") · any wiring you could not make or parts you substituted.
