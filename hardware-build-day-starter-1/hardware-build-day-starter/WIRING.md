# Wiring

Claude can't see your breadboard, so this file is how it knows what's plugged in
where. Claude Code reads it before writing code and updates it when you change
the wiring. If something doesn't work, check this table against the real wires
first.

## Current build: Santa's Naughty or Nice Detector (`sketches/naughty_or_nice`)

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Distance sensor (HC-SR04) | TRIG | D10 | VCC to 5V, GND to GND |
| Distance sensor (HC-SR04) | ECHO | D11 | (same sensor) |
| Servo (9g) | orange (signal) | D9 | red to 5V, brown to GND |
| RGB LED module | R | D3 through a 1k resistor | - to GND |
| RGB LED module | G | D5 through a 1k resistor | |
| RGB LED module | B | D6 through a 1k resistor (wired, not used yet) | |
| Buzzer (optional) | S | D8, **only** a transistor-driven buzzer module; then set `BUZZER_CONNECTED = true` | + to 5V, - to GND |
| Built-in LED grid | n/a | on the board | n/a |

Not used by this build: the button (D2) and the motion sensor (A0) from the starter sketch.

## Starter sketch pins (`sketches/claude_gadget`)

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Button module | S | D2 | + to 5V, - to GND |
| Motion sensor (HC-SR501) | OUT | A0 (analogue: it sends 3.3V) | VCC to 5V, GND to GND |
| Servo | orange (signal) | D9 | red to 5V, brown to GND |
| RGB LED module | R, G, B | D3, D5, D6, each through a 1k resistor | - to GND |
