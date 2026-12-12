# How to put the code onto a real Arduino Uno

Cirkit Designer is for designing and simulating. To make a **real** Arduino run the code, you upload ("flash") it over
USB with free software from Arduino. No paid software is needed, and none of these sketches needs extra libraries.

## Option A: Arduino IDE 2 (recommended, free)
1. **Install it** on your laptop: go to **arduino.cc → Software**, download **Arduino IDE 2** for Windows, macOS or
   Linux, and install it. It's free. Skip the donation prompt if you like. On Windows, accept the USB driver prompts.
   *Do this before the competition.* University Wi-Fi can be slow, and lab PCs may block installs.
2. **Plug in** the Arduino Uno with its USB cable (USB-B, the square "printer" plug, on an original Uno). The green
   ON light comes on.
3. **Open the code:** in the IDE choose **File → New Sketch**, select everything in the editor and delete it, then
   paste in the whole `.ino` file for your project. You can also download the project folder and open the `.ino` with
   **File → Open**.
4. **Pick the board:** at the top, click the board/port dropdown → **Select other board and port…** → search
   **Arduino Uno** → tick the port it appears on (Windows: `COM3`, `COM4`…; Mac: `/dev/cu.usbmodem…`) → OK.
5. **Verify:** click the **✓ (Verify)** button. The bottom panel should end with "Sketch uses … bytes".
6. **Upload:** click the **→ (Upload)** button. The board's TX/RX lights flicker, then "Done uploading" appears.
   The project starts running straight away, and it re-runs every time the board gets power (USB or battery), even
   without a computer.
7. **See the messages:** click the **magnifying glass (Serial Monitor)**, top right, and set the speed to **9600 baud**.
   That's where the verdicts, reaction times, "Grinches caught" counter and song names appear.

## Option B: no install allowed? Use the browser
**Arduino Cloud Editor** (search "Arduino Cloud Editor", free account) works in Chrome or Edge. The first time,
it asks you to install a small helper, the **Arduino Cloud Agent**, so the browser can reach the USB port. Then paste
the code, choose **Arduino Uno**, and click Upload, the same as above.

## Does Cirkit Designer upload to the real board?
Don't count on it. Use Cirkit to build and simulate the circuit and to check the code compiles, then upload with the
Arduino IDE. It's the same code, so just copy and paste it across.

## Troubleshooting
| Problem | Fix |
|---|---|
| No port listed / port greyed out | Try another USB cable (some are charge-only) or another USB port. **Clone boards** with a CH340 chip need the free "CH340 driver" installed. |
| `avrdude: stk500_recv(): programmer is not responding` | Wrong board or port selected, or something is connected to pins **D0/D1** (none of these projects use them). Unplug and try again. |
| `Servo.h: No such file or directory` (Project 1) | Very unlikely: Servo comes with the IDE. Install it with **Tools → Manage Libraries → "Servo" by Arduino**. |
| Uploaded, but nothing happens | Check the wiring against the README pin table. Open the Serial Monitor at **9600 baud** to see what the sketch is doing. |
| Project 1 restarts when the servo moves | Power problem: see "Power" in its README (470 µF capacitor or separate servo battery). |
| Buzzer only clicks or plays one tone | You have an **active** buzzer. Swap it for a **passive** one to hear the songs. |
