# Wiring

Claude can't see your breadboard, so this file is how it knows what's plugged in
where. Claude Code reads it before writing code and updates it when you change
the wiring. If something doesn't work, check this table against the real wires
first.

These are the starter sketch's pins. Change a row when you wire something
differently, and add a row for every part you add.

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Button module | S | D2 | + to 5V, - to GND |
| Motion sensor (HC-SR501) | OUT | A0 (analogue: it sends 3.3V) | VCC to 5V, GND to GND |
| Servo | orange (signal) | D9 | red to 5V, brown to GND |
| RGB LED module | R, G, B | D3, D5, D6, each through a 1k resistor | - to GND |

Add your own below, for example:

| Part | Its pin | Board pin | Power |
| - | - | - | - |
| Distance sensor (HC-SR04) | TRIG, ECHO | D10, D11 | VCC to 5V, GND to GND |
