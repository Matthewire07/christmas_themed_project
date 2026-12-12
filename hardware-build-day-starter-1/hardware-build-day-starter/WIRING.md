# Wiring

Claude can't see your breadboard, so this file is how it knows what's plugged in
where. Claude Code reads it before writing code and updates it when you change
the wiring. If something doesn't work, check this table against the real wires
first.

## Current build: Santa's Naughty or Nice Choir, the stage (`sketches/choir_stage`)

Picture of all of this: [wiring_diagram.png](wiring_diagram.png). Building it for the first time? Follow
[WIRING_STEP_BY_STEP.docx](WIRING_STEP_BY_STEP.docx): one picture per part, in order. If you change a pin, update
the table below and the picture (or ask Claude to redraw it).

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Servo (9g), Santa's arm | orange (signal) | D9 | red to 5V, brown to GND |
| RGB LED module | R | D3 through a 1k resistor | - to GND |
| RGB LED module | G | D5 through a 1k resistor | |
| RGB LED module | B | D6 through a 1k resistor | |
| Button module (optional) | S | D2 | + to 5V, - to GND |
| Two-colour LED module (red/green) | R | D10 through a 1k resistor | - to GND |
| Two-colour LED module (red/green) | G | D11 through a 1k resistor | |
| 7-colour flash LED module | S | none: S to **5V** (it changes colour by itself) | - to GND |
| Big sound sensor | A0 (analogue out) | A1 | + to 5V, G to GND; D0 not used |
| Built-in LED grid | n/a | on the board | n/a |

Notes on the new parts:

- **RGB LED never lights?** If the module's shared pin is marked `+` (or V/VCC) rather than `-`,
  it is "common anode": put that pin on the **+ rail** and set `RGB_COMMON_ANODE = true` in the sketch.

- **Two-colour LED:** the labels vary. The middle pin is usually one colour and `S` the other: if
  red and green come out the wrong way round, swap the D10 and D11 wires. Use the 1k resistors even
  if you're not sure whether the module has its own.
- **7-colour flash LED:** it has its own little chip, so it goes on 5V, not on a board pin (a pin
  only gives 8 mA). If its middle pin is marked `+`, connect that to 5V too.
- **Big sound sensor:** keep it a little away from the laptop speakers, or it will hear the choir.
  If it fires by itself, turn the screw on its blue box until it only reacts to a cheer, or raise
  `LOUD_MARGIN` in the sketch. If it isn't plugged in yet, set `SOUND_SENSOR_CONNECTED = false`:
  an empty pin reads random noise.

Cardboard: the arm rests at 90 (straight up). Put the **NICE** card at about 155 degrees (right) and the
**NAUGHTY** card at about 25 degrees (left). While scanning, the arm swings between 60 and 120 degrees.

Cirkit Designer test copy (`sketches/choir_stage_uno_sim`, plain UNO R3, simulator only): same pins,
220 ohm resistors instead of 1k, and the LED grid's pictures appear as `GRID: ...` lines in the Serial Monitor.

## Alternative: the stand-alone Naughty or Nice Detector (`sketches/naughty_or_nice`)

Same servo and RGB wiring as above, plus:

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Distance sensor (HC-SR04) | TRIG | D10 | VCC to 5V, GND to GND |
| Distance sensor (HC-SR04) | ECHO | D11 | (same sensor) |
| Buzzer (optional) | S | D8, **only** a transistor-driven buzzer module; then set `BUZZER_CONNECTED = true` | + to 5V, - to GND |

Its NICE card is at about 150 degrees and its NAUGHTY card at about 30 degrees.

## Starter sketch pins (`sketches/claude_gadget`)

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Button module | S | D2 | + to 5V, - to GND |
| Motion sensor (HC-SR501) | OUT | A0 (analogue: it sends 3.3V) | VCC to 5V, GND to GND |
| Servo | orange (signal) | D9 | red to 5V, brown to GND |
| RGB LED module | R, G, B | D3, D5, D6, each through a 1k resistor | - to GND |
