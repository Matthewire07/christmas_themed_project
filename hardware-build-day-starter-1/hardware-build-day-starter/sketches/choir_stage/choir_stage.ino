/*
  Naughty or Nice Choir: the stage. For the Arduino UNO R4 WiFi.

  Works with "python bridge/bridge.py --choir" on the laptop. The camera page
  spots a new person, the bridge sends SCAN (the LED flashes red and green, a
  scan bar sweeps across the grid and Santa's arm swings to and fro), asks
  Claude for a verdict, then sends:
    LED green / LED red      the verdict colour (stops the scan) and a NICE
                             smiley or NAUGHTY angry face on the grid
    SERVO <angle>            Santa's arm points at the NICE or NAUGHTY card
    SAY <text>               scroll Claude's line on the LED grid (the face
                             shows first for a moment, and again afterwards)
  Between people, the grid shows a little Christmas tree.
  The scan bar, swinging arm and verdict faces come from the team's
  Naughty or Nice Detector (sketches/naughty_or_nice).

  The two-colour LED joins in: while Santa decides it flashes the opposite
  colour to the RGB LED, then shows the verdict too, and while nobody is there
  it twinkles red and green. The 7-colour flash LED needs no code: it sits on
  5V and changes colour by itself.

  The big sound sensor listens to the room. When it gets clearly louder than
  usual for half a second (a cheer, everyone singing up), the board shows a
  music note and sends "EVENT loud level=<n>" once; it has to quieten down for
  3 seconds before it can fire again.

  Same commands as the starter sketch (SAY, SERVO, LED, BEEP) plus SCAN, and
  the button still sends "EVENT button".

  Wiring: see WIRING.md.
    Button module    S -> D2, + -> 5V, - -> GND
    Micro servo      orange -> D9, red -> 5V, brown -> GND
                     Keep the arm light (cardboard): a stalled servo resets the board.
                     About 155 points at NICE, about 25 at NAUGHTY: put the cards there.
    RGB LED module   R -> D3, G -> D5, B -> D6, - -> GND
                     Each colour needs a 1k resistor in series unless the
                     module already has resistors on it: R4 pins only give 8 mA.
    Two-colour LED   R -> D10, G -> D11, each through a 1k resistor, - -> GND
    7-colour LED     S -> 5V, - -> GND (no board pin: it runs by itself)
    Big sound sensor A0 -> A1, + -> 5V, G -> GND (D0 not used)

  Upload with: python upload.py sketches/choir_stage
*/

#include "ArduinoGraphics.h"   // must be included before Arduino_LED_Matrix.h
#include "Arduino_LED_Matrix.h"
#include <Servo.h>

// ---- Pins (keep these in step with WIRING.md) ----
const int BUTTON_PIN = 2;
const int SERVO_PIN  = 9;
const int RED_PIN    = 3;
const int GREEN_PIN  = 5;
const int BLUE_PIN   = 6;
const int BUZZER_PIN = 8;
const int DUO_RED_PIN   = 10;   // two-colour LED
const int DUO_GREEN_PIN = 11;
const int SOUND_PIN     = A1;   // big sound sensor, analogue output

// Set to false if the sound sensor isn't plugged in yet: an empty pin reads noise.
const bool SOUND_SENSOR_CONNECTED = true;
// How much louder than the room's normal level counts as "loud". If it fires
// too easily, turn the sensor's little screw or raise this; too hard, lower it.
const int LOUD_MARGIN = 60;
const unsigned long SOUND_WINDOW_MS = 50;    // measure the loudness over 50 ms at a time
const unsigned long LOUD_HOLD_MS = 500;      // loud for this long before it counts
const unsigned long QUIET_REARM_MS = 3000;   // then quiet for this long before it can fire again
const unsigned long NOTE_SHOW_MS = 2000;     // how long the music note stays on the grid
const unsigned long DUO_TWINKLE_MS = 600;    // two-colour LED twinkle speed while waiting

// Turn on only for a buzzer module with a transistor driver.
const bool BUZZER_CONNECTED = false;

// RGB LED type. Most modules are "common cathode": their shared pin is marked - (or GND)
// and goes to the - rail. If yours is marked + (or V/VCC), it is "common anode": put that
// pin on the + rail instead and set this to true, or the RGB LED never lights.
const bool RGB_COMMON_ANODE = false;

const unsigned long EVENT_GAP_MS = 3000;    // at most one button event every 3 seconds
const unsigned long FLASH_MS = 150;         // red/green swap speed while scanning
const unsigned long SCAN_GIVE_UP_MS = 15000;  // stop flashing if no verdict ever comes
const unsigned long SCAN_FRAME_MS = 50;     // scan bar moves one column every 50 ms
const unsigned long FACE_BEFORE_SAY_MS = 1200;  // show the verdict face this long before scrolling
const unsigned long FACE_HOLD_MS = 4000;    // then keep it up this long before the tree comes back
// While scanning, Santa's arm swings gently between these angles (2 degrees per step).
const int SWING_LEFT = 60, SWING_RIGHT = 120;
const unsigned long SWING_STEP_MS = 25;

// Servo safety: see CLAUDE.md. Always move it with moveServo().
const int SERVO_MIN = 10;
const int SERVO_MAX = 170;
const unsigned long SERVO_REST_MS = 700;

ArduinoLEDMatrix matrix;
Servo servo;
int servoAngle = 90;
unsigned long servoMovedMs = 0;

int buttonIdleLevel;
unsigned long lastEventMs = 0;
char lineBuf[96];
size_t lineLen = 0;

bool scanning = false;
unsigned long scanStartMs = 0;
unsigned long lastFlashMs = 0;
bool flashRed = true;
unsigned long lastScanFrameMs = 0, lastSwingMs = 0;
int swingDir = 2;

// Verdict faces (from the Naughty or Nice Detector), 8 rows x 12 columns.
uint8_t FACE_NICE[8][12] = {
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,1,0,0,1,1,0,0,0},
  {0,0,0,1,1,0,0,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,1,0,0,0,0,0,0,1,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0}
};
uint8_t FACE_NAUGHTY[8][12] = {
  {0,0,1,0,0,0,0,0,0,1,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,1,0,0,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,1,0,0,0,0,0,0,1,0,0}
};
uint8_t NOTE[8][12] = {             // two music notes, for "the room is singing up"
  {0,0,0,0,0,1,1,1,1,1,0,0},
  {0,0,0,0,0,1,0,0,0,1,0,0},
  {0,0,0,0,0,1,0,0,0,1,0,0},
  {0,0,0,0,0,1,0,0,0,1,0,0},
  {0,0,0,1,1,1,0,1,1,1,0,0},
  {0,0,1,1,1,1,1,1,1,1,0,0},
  {0,0,1,1,1,0,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0}
};
uint8_t scanFrame[8][12];
int faceShown = 0;                 // 0 = none, 1 = NICE face, -1 = NAUGHTY face
unsigned long faceShownMs = 0;
bool noteShown = false;
unsigned long noteShownMs = 0;

bool rgbOff = true;                // nothing on the RGB LED: we're waiting for people
unsigned long lastDuoMs = 0;
int duoStep = 0;

int soundMin = 1023, soundMax = 0;
unsigned long soundWindowMs = 0;
float soundBaseline = -1;          // the room's normal loudness, learnt as we go
unsigned long loudSinceMs = 0, lastLoudMs = 0, lastNoisyMs = 0;
bool soundArmed = true;

void sendEvent(const char *name);   // defined further down

void setRGB(bool r, bool g, bool b) {
  digitalWrite(RED_PIN,   (r != RGB_COMMON_ANODE) ? HIGH : LOW);
  digitalWrite(GREEN_PIN, (g != RGB_COMMON_ANODE) ? HIGH : LOW);
  digitalWrite(BLUE_PIN,  (b != RGB_COMMON_ANODE) ? HIGH : LOW);
}

void setDuo(bool r, bool g) {
  digitalWrite(DUO_RED_PIN,   r ? HIGH : LOW);
  digitalWrite(DUO_GREEN_PIN, g ? HIGH : LOW);
}

void setColour(const char *name) {
  bool r = false, g = false, b = false;
  if      (!strcmp(name, "red"))    { r = true; }
  else if (!strcmp(name, "green"))  { g = true; }
  else if (!strcmp(name, "blue"))   { b = true; }
  else if (!strcmp(name, "yellow")) { r = true; g = true; }
  else if (!strcmp(name, "purple")) { r = true; b = true; }
  else if (!strcmp(name, "white"))  { r = true; g = true; b = true; }
  setRGB(r, g, b);
  rgbOff = !r && !g && !b;
  // The two-colour LED can only do red, green, or both (a sort of yellow).
  bool both = !strcmp(name, "yellow") || !strcmp(name, "white");
  setDuo(r || both, g || both);
}

// A little Christmas tree on the 12x8 grid, shown between people.
void drawTree() {
  const int rows[8][2] = {   // first and last lit column on each row
    {5, 6}, {5, 6}, {4, 7}, {3, 8}, {4, 7}, {2, 9}, {1, 10}, {5, 6},
  };
  matrix.beginDraw();
  matrix.clear();
  matrix.stroke(0xFFFFFFFF);
  for (int y = 0; y < 8; y++) {
    for (int x = rows[y][0]; x <= rows[y][1]; x++) matrix.point(x, y);
  }
  matrix.endDraw();
}

// The verdict face, shown until FACE_HOLD_MS has passed (then the tree comes back).
void drawFace(int which) {
  faceShown = which;
  faceShownMs = millis();
  if (which > 0) matrix.renderBitmap(FACE_NICE, 8, 12);
  else           matrix.renderBitmap(FACE_NAUGHTY, 8, 12);
}

// One frame of the scanning bar sweeping left and right across the grid.
void drawScanBar(unsigned long t) {
  unsigned long p = t % 1100;
  int col = p < 550 ? p / 50 : 11 - (p - 550) / 50;
  col = constrain(col, 0, 11);
  memset(scanFrame, 0, sizeof(scanFrame));
  for (int r = 0; r < 8; r++) scanFrame[r][col] = 1;
  matrix.renderBitmap(scanFrame, 8, 12);
}

void scrollText(const char *text) {
  char padded[112];
  snprintf(padded, sizeof(padded), "   %s   ", text);
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textScrollSpeed(50);
  matrix.textFont(Font_5x7);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println(padded);
  matrix.endText(SCROLL_LEFT);   // waits until the text has scrolled past
  matrix.endDraw();
  if (faceShown) drawFace(faceShown);   // the verdict face again for a few seconds
  else drawTree();
}

void moveServo(int target) {
  target = constrain(target, SERVO_MIN, SERVO_MAX);
  if (!servo.attached()) {
    servo.attach(SERVO_PIN);
    servo.write(servoAngle);
  }
  int step = (target > servoAngle) ? 2 : -2;
  while (abs(target - servoAngle) > 2) {    // small steps: a sudden jump draws the most current
    servoAngle += step;
    servo.write(servoAngle);
    delay(8);
  }
  servoAngle = target;
  servo.write(servoAngle);
  servoMovedMs = millis();
}

void restServo() {
  if (servo.attached() && millis() - servoMovedMs > SERVO_REST_MS) {
    servo.detach();
  }
}

void beep(int ms) {
  if (!BUZZER_CONNECTED) return;
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void startScan() {
  scanning = true;
  scanStartMs = lastFlashMs = lastScanFrameMs = lastSwingMs = millis();
  flashRed = true;
  faceShown = 0;
  noteShown = false;
  rgbOff = false;
  setRGB(true, false, false);
  setDuo(false, true);
  drawScanBar(0);
  moveServo(SWING_LEFT);         // gently into the swing range, then swing to and fro
  swingDir = 2;
}

// Called every loop: swap red and green while scanning, without blocking.
void updateScan() {
  if (!scanning) return;
  unsigned long now = millis();
  if (now - scanStartMs > SCAN_GIVE_UP_MS) {   // the verdict never came
    scanning = false;
    setRGB(false, false, false);
    setDuo(false, false);
    rgbOff = true;
    drawTree();
    return;
  }
  if (now - lastFlashMs >= FLASH_MS) {
    lastFlashMs = now;
    flashRed = !flashRed;
    setRGB(flashRed, !flashRed, false);
    setDuo(!flashRed, flashRed);       // always the opposite colour to the RGB LED
  }
  if (now - lastScanFrameMs >= SCAN_FRAME_MS) {
    lastScanFrameMs = now;
    drawScanBar(now - scanStartMs);
  }
  // Santa's arm swings to and fro in small steps (servo-safe: 2 degrees at a time,
  // inside 60-120 degrees), so it looks like it's weighing up the verdict.
  if (now - lastSwingMs >= SWING_STEP_MS) {
    lastSwingMs = now;
    if (servoAngle >= SWING_RIGHT) swingDir = -2;
    if (servoAngle <= SWING_LEFT)  swingDir = 2;
    if (!servo.attached()) servo.attach(SERVO_PIN);
    servoAngle = constrain(servoAngle + swingDir, SERVO_MIN, SERVO_MAX);
    servo.write(servoAngle);
    servoMovedMs = now;
  }
}

// While nobody is there, the two-colour LED twinkles: red, off, green, off.
void updateDuo() {
  if (scanning || faceShown || !rgbOff) return;
  unsigned long now = millis();
  if (now - lastDuoMs < DUO_TWINKLE_MS) return;
  lastDuoMs = now;
  duoStep = (duoStep + 1) % 4;
  setDuo(duoStep == 0, duoStep == 2);
}

// Listens to the big sound sensor without blocking. Each 50 ms it measures
// how much the signal swings (bigger swing = louder), compares that with the
// room's normal level, and sends one "EVENT loud" when it stays clearly louder
// for half a second. It must quieten down for 3 seconds before it can fire again.
void updateSound() {
  if (!SOUND_SENSOR_CONNECTED) return;
  int v = analogRead(SOUND_PIN);
  if (v < soundMin) soundMin = v;
  if (v > soundMax) soundMax = v;
  unsigned long now = millis();
  if (now - soundWindowMs < SOUND_WINDOW_MS) return;
  int level = soundMax - soundMin;
  soundMin = 1023;
  soundMax = 0;
  soundWindowMs = now;
  if (soundBaseline < 0) {            // the very first measurement
    soundBaseline = level;
    return;
  }
  bool loud = level > soundBaseline + LOUD_MARGIN;
  bool noisy = level > soundBaseline + LOUD_MARGIN / 2;
  // Learn the normal level: quickly when it's quiet, very slowly when it's loud,
  // so a choir that sings for ages slowly becomes "normal" and a cheer still stands out.
  soundBaseline += (level - soundBaseline) * (loud ? 0.002 : 0.02);
  if (noisy) lastNoisyMs = now;
  if (loud) {
    lastLoudMs = now;
    if (!loudSinceMs) loudSinceMs = now;
  } else if (now - lastLoudMs > 150) {   // a tiny gap between words doesn't count
    loudSinceMs = 0;
  }
  if (!soundArmed && now - lastNoisyMs >= QUIET_REARM_MS) soundArmed = true;
  if (soundArmed && loudSinceMs && now - loudSinceMs >= LOUD_HOLD_MS && now - lastEventMs >= EVENT_GAP_MS) {
    soundArmed = false;
    char event[32];
    snprintf(event, sizeof(event), "loud level=%d", level);
    sendEvent(event);
    if (!scanning && !faceShown) {     // a music note on the grid, unless a verdict is showing
      noteShown = true;
      noteShownMs = now;
      matrix.renderBitmap(NOTE, 8, 12);
    }
  }
}

void handleCommand(char *cmd) {
  if (!strcmp(cmd, "SCAN")) {
    startScan();
  } else if (!strncmp(cmd, "SAY ", 4)) {
    // Let people see the verdict face for a moment before the text scrolls over it.
    if (faceShown) {
      unsigned long shown = millis() - faceShownMs;
      if (shown < FACE_BEFORE_SAY_MS) delay(FACE_BEFORE_SAY_MS - shown);
    }
    scrollText(cmd + 4);
  } else if (!strncmp(cmd, "SERVO ", 6)) {
    moveServo(atoi(cmd + 6));
  } else if (!strncmp(cmd, "LED ", 4)) {
    if (scanning) {        // the verdict is in: stop the scan
      scanning = false;
      drawTree();
    }
    setColour(cmd + 4);
    if (!strcmp(cmd + 4, "green")) drawFace(1);        // NICE smiley
    else if (!strcmp(cmd + 4, "red")) drawFace(-1);    // NAUGHTY angry face
  } else if (!strncmp(cmd, "BEEP ", 5)) {
    beep(constrain(atoi(cmd + 5), 0, 2000));
  } else {
    Serial.print("LOG unknown command: ");
    Serial.println(cmd);
  }
}

void readCommands() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      lineBuf[lineLen] = '\0';
      if (lineLen > 0) handleCommand(lineBuf);
      lineLen = 0;
    } else if (lineLen < sizeof(lineBuf) - 1) {
      lineBuf[lineLen++] = c;
    }
  }
}

void sendEvent(const char *name) {
  lastEventMs = millis();
  Serial.print("EVENT ");
  Serial.println(name);
}

void setup() {
  Serial.begin(115200);
  matrix.begin();
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  buttonIdleLevel = digitalRead(BUTTON_PIN);   // modules differ, so learn "not pressed" at startup
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  setRGB(false, false, false);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(DUO_RED_PIN, OUTPUT);
  pinMode(DUO_GREEN_PIN, OUTPUT);
  servo.attach(SERVO_PIN);
  servo.write(servoAngle);
  servoMovedMs = millis();
  scrollText("HO HO HO");
  Serial.println("LOG choir stage ready");
}

void loop() {
  readCommands();
  updateScan();
  updateDuo();
  updateSound();
  restServo();
  if (faceShown && !scanning && millis() - faceShownMs > FACE_HOLD_MS) {
    faceShown = 0;               // the verdict has had its moment: back to the tree
    drawTree();
  }
  if (noteShown && !scanning && !faceShown && millis() - noteShownMs > NOTE_SHOW_MS) {
    noteShown = false;
    drawTree();
  }
  if (millis() - lastEventMs < EVENT_GAP_MS) return;
  if (digitalRead(BUTTON_PIN) != buttonIdleLevel) {
    sendEvent("button");
  }
}
