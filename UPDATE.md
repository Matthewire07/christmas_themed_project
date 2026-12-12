# UPDATE for Claude in Chrome: update the four existing Cirkit Designer projects

You already built these four projects from `EXTENSION_INSTRUCTIONS.md`. The **code has changed** in all four: every
project now plays Christmas carols, and three bugs you found or that affected your build are fixed. **No wiring changes
are needed.** Keep every existing part and wire exactly as it is.

Your job, for each project below:
1. Open the existing project at its link (don't create a new project).
2. Open the code editor. Select **all** the existing code and delete it.
3. Open the project's GitHub code link, click **Raw** (or the copy-file button), copy **all** of the new code, and paste
   it into the editor.
4. **Compile/verify.** Report pass/fail. On failure, quote the error exactly.
5. **Run the simulation** using the test steps given, and report what you observe. The browser can't play sound to you,
   so use the Serial Monitor messages as evidence that the music code is running.
6. **Save** the project (same name, same link).

Same rules as before: free plan only, no trials or upgrades, don't change the wiring, and report honestly. If a step
can't be done, say so, and don't claim a simulation worked unless you saw it. Work through all four without stopping
to ask, then give the final report.

What changed, so you know what to expect:
* **All projects:** Christmas carols (Jingle Bells, God Rest Ye Merry Gentlemen, Deck the Halls, We Wish You a Merry
  Christmas, O Christmas Tree, Carol of the Bells). These are code-only; the existing Piezo Speaker plays them.
* **Project 2:** the compile error you reported (`'State' was not declared in this scope`) is fixed. Button debounce is
  now 10 ms, so ordinary clicks register in the simulator.
* **Project 3:** the reversed light response you reported is fixed. The sketch now works with both a plain LDR and the
  "Photoresistor (LDR) Sensor" module you used, so keep the module wiring as it is.
* **Project 4:** the first show now starts with Jingle Bells, and the button debounce is now 10 ms (normal clicks should
  register now). There's a 4-carol playlist.

---

## 1. Santa's Naughty or Nice Detector
* Project: https://app.cirkitdesigner.com/project/099cda6a-c5b0-4e34-85f0-ab566facfcf2
* New code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/01_naughty_or_nice_detector/01_naughty_or_nice_detector.ino
* Expected compile size: about 7 KB (≈22 %). Cirkit's compiler may differ slightly.
* Test: set the HC-SR04 distance under 50 cm. Expect "Visitor detected! SCANNING...", flashing LEDs and a servo sweep,
  then "VERDICT: NICE! Ho ho ho!" (plays Jingle Bells, about 8 s) or "VERDICT: NAUGHTY! Coal for you!" (plays God Rest Ye
  Merry Gentlemen + sad trombone, about 9 s). **New behaviour:** the verdict now stays until its song finishes, so
  "Next visitor please" appears about 8–9 s after the verdict, not 5 s. Then set the distance above 80 cm and expect
  "Ready. Approach the detector...". If you can, run it twice to try to see both verdicts (it's random).

## 2. Christmas Reflex Challenge
* Project: https://app.cirkitdesigner.com/project/a1962cc8-251e-4338-a98c-a5268db63a3b
* New code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/02_christmas_reflex_challenge/02_christmas_reflex_challenge.ino
* Expected: **compile now passes**, about 6.5 KB (≈20 %).
* Test:
  1. Expect "Press START to play!". Click START (D2): expect "Get ready... watch the lights!".
  2. When the red or green LED lights, click the **matching** button. Expect "Reaction time: … ms" and
     "*** NEW BEST TIME! … ***" (plays Jingle Bells).
  3. Wait for "Press START to play!" again. Click START, then **immediately** click RED before any LED lights. Expect
     "FAIL: FALSE START! Naughty list for you.".
  4. If a click doesn't register, use a press-and-hold of about 0.2 s, like you did for Project 4.

## 3. Grinch Cookie-Jar Alarm
* Project: https://app.cirkitdesigner.com/project/817e9486-5f85-4a8f-979e-f44aaf261098
* New code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/03_grinch_cookie_alarm/03_grinch_cookie_alarm.ino
* Keep the LDR **module** wiring (VCC→5V, GND→GND, AO→A0). Expected compile size: about 6.2 KB (≈19 %).
* Test (the light level at start-up is important):
  1. **Before starting the simulation, set the light sensor to BRIGHT.** The sketch measures "room light" during its first
     2 s. If the slider can only be changed while running, set it to bright and press the Arduino's reset, or stop and
     restart.
  2. Expect "Room light = …, cookie detected when reading moves more than …", then "Place Santa's cookie on the sensor.".
  3. Set the light to **DARK** (the cookie is placed). Expect "ARMED. Cookie is protected." and the green LED on.
  4. Set the light to **BRIGHT** (the cookie is stolen). Expect "HO HO NO! COOKIE THIEF! Grinches caught: 1" and red/blue
     flashing. Set it DARK again: after at least 4 s the alarm stops and "ARMED" appears again.
  5. Optional: hold the button (D2) and set the light BRIGHT. Expect "Welcome Santa! Enjoy your cookie." and no alarm.

## 4. Jingle Spin Carousel
* Project: https://app.cirkitdesigner.com/project/2b1cef55-9938-4fe7-9dac-a8ab21325f56
* New code: https://github.com/Matthewire07/christmas_themed_project/blob/claude/busy-allen-tdl1n5/04_jingle_spin_carousel/04_jingle_spin_carousel.ino
* Expected compile size: about 6.2 KB (≈19 %).
* Test:
  1. Expect "Jingle Spin ready. Press the button for some Christmas magic!". Click the button. Try a normal click first
     and report whether it registers now; if not, use the press-and-hold as before.
  2. Expect "Now playing: Jingle Bells" and "Show ON - turn the magic crank!".
  3. Turn the potentiometer **moderately** off-centre (not near maximum). The page froze near maximum last time; that's
     the simulator not keeping up with the fastest step rate, not a code fault, and a real Arduino handles it fine.
     Expect the motor running and the D4–D7 LEDs chasing. If you let it run, "Now playing: We Wish You a Merry
     Christmas" should follow when the first song ends.

---

## Final report
For each project: name · link · compile result (pass/fail + exact error) · simulation result (Serial Monitor messages
seen) · anything that didn't work or that you had to do differently.
