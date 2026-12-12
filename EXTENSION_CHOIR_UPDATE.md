# Instructions for Claude in Chrome: add the new parts to "Naughty or Nice Choir - Stage (UNO test)"

You are working in the user's Chrome, logged in to Cirkit Designer (https://app.cirkitdesigner.com).
**Update the existing project** "Naughty or Nice Choir - Stage (UNO test)"
(https://app.cirkitdesigner.com/project/ea4c8012-1c93-4210-bb6c-65457d354328). Don't create a new project and don't
touch any other project. Same rules as before: free plan only, place and wire the parts yourself, report honestly,
work straight through, then report.

The team added a **two-colour LED** (it flashes opposite the RGB LED while scanning and twinkles red/green when
nobody is there) and a **big sound sensor** (it sends `EVENT loud level=<n>` once per cheer). The 7-colour flash LED
needs no code and isn't needed in Cirkit.

## 1. Add parts and wires (keep everything already there)
| Part | Wiring |
|---|---|
| Two-colour LED (red/green, common cathode). If Cirkit has none, use **two ordinary LEDs** (one red, one green) and say so | red → **220 Ω → D10**; green → **220 Ω → D11**; cathode(s) → GND |
| Potentiometer (stands in for the sound sensor) | one end → 5V, other end → GND, wiper → **A1** |

## 2. Code
Replace all the code with the latest copy:
https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/hardware-build-day-starter-1/hardware-build-day-starter/sketches/choir_stage_uno_sim/choir_stage_uno_sim.ino
(Raw, copy all, paste). Compile: about 9,974 bytes (30 %). Report pass/fail.

## 3. Simulate (Serial Monitor; send one line at a time)
| Do | Expect |
|---|---|
| Start | `GRID scrolls: HO HO HO`, `GRID: Christmas tree`, `LOG choir stage ready (Cirkit UNO test copy)` |
| `SCAN` | RGB flashes red/green and the two-colour LED flashes **the opposite colour**; servo swings ~60–120° |
| Then quickly, within 4 s: `LED green`, `SERVO 155`, `SAY Jingle on, elf!` | Green, smiley line, servo ~155°, scroll line, smiley again, tree ~4 s later |
| `LED off` | RGB off; the two-colour LED **twinkles**: red, off, green, off (about 0.6 s per step) |
| Sound: wiggle the potentiometer back and forth quickly for about 1 s (a steady value does nothing: the sketch listens for the signal *swinging*, like real sound) | `EVENT loud level=<n>` once, then `GRID: music note (the room sang up)`, tree ~2 s later. A second wiggle fires again only after ~3 s of stillness |
| If the potentiometer can't be wiggled fast enough to fire | Say so; that's a simulator limit, not a fault |

Save the project.

## Final report
Parts added (and any substitutions) · compile result · what each step above did · anything you couldn't do.
