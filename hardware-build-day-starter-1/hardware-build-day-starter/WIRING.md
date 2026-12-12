# Wiring

Claude can't see your breadboard, so this file is how it knows what's plugged in
where. Claude Code reads it before writing code and updates it when you change
the wiring. If something doesn't work, check this table against the real wires
first.

## Current build: Santa's Naughty or Nice Choir, the stage (`sketches/choir_stage`)

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Servo (9g), Santa's arm | orange (signal) | D9 | red to 5V, brown to GND |
| RGB LED module | R | D3 through a 1k resistor | - to GND |
| RGB LED module | G | D5 through a 1k resistor | |
| RGB LED module | B | D6 through a 1k resistor | |
| Button module (optional) | S | D2 | + to 5V, - to GND |
| Built-in LED grid | n/a | on the board | n/a |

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
