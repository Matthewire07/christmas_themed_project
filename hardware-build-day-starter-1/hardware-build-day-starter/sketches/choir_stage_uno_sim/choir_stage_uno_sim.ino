/*
  Naughty or Nice Choir: the stage. CIRKIT DESIGNER TEST COPY for the plain Arduino UNO (R3).

  Cirkit Designer can't simulate the UNO R4 WiFi, so this copy lets the stage be tested
  there. It is choir_stage.ino with ONE change: the R4's built-in 12x8 LED grid is
  replaced by a stand-in that prints what the grid would show to the Serial Monitor:
    GRID: Christmas tree / GRID: scan bar sweeping / GRID: smiley face (NICE) /
    GRID: angry face (NAUGHTY) / GRID scrolls: <text>
  The scroll takes about as long as on the real grid. Commands, servo, RGB LED and
  button behave exactly as in choir_stage.ino. A command is also accepted without a
  newline after 300 ms of quiet, in case the simulator's Serial Monitor sends none.

  For the real board, upload sketches/choir_stage (NOT this one).

  Wiring in Cirkit (UNO R3):
    Push button      D2 -> button -> GND
    Micro servo      signal -> D9, + -> 5V, - -> GND
    RGB LED          R -> 220R -> D3, G -> 220R -> D5, B -> 220R -> D6, common cathode -> GND
                     (220 ohm suits the R3; the real R4 build uses 1k, see WIRING.md)
*/

#include <Servo.h>

// ---- Stand-in for the R4's LED grid: prints to the Serial Monitor instead ----
extern uint8_t FACE_NICE[8][12], FACE_NAUGHTY[8][12], scanFrame[8][12];
const int Font_5x7 = 0;
const int SCROLL_LEFT = 0;
class SerialGrid {
 public:
  void begin() {}
  void beginDraw() { points = 0; }
  void clear() {}
  void stroke(unsigned long) {}
  void point(int, int) { points++; }
  void textScrollSpeed(unsigned long ms) { scrollMs = ms; }
  void textFont(int) {}
  void beginText(int, int, unsigned long) { text[0] = 0; }
  void println(const char *t) { strncpy(text, t, sizeof(text) - 1); text[sizeof(text) - 1] = 0; }
  void endText(int) {
    Serial.print("GRID scrolls: ");
    Serial.println(text);
    show = 0;
    delay((unsigned long)(strlen(text) * 6 + 12) * scrollMs);   // about as long as the real scroll
  }
  void endDraw() {
    if (points > 0) { say(1, "GRID: Christmas tree"); points = 0; }
  }
  void renderBitmap(uint8_t (*bmp)[12], int, int) {
    if (bmp == FACE_NICE)         say(2, "GRID: smiley face (NICE)");
    else if (bmp == FACE_NAUGHTY) say(3, "GRID: angry face (NAUGHTY)");
    else if (bmp == scanFrame)    say(4, "GRID: scan bar sweeping");
  }
 private:
  void say(int id, const char *what) {   // print each change once, not every frame
    if (id == show) return;
    show = id;
    Serial.println(what);
  }
  char text[112];
  int points = 0, show = 0;
  unsigned long scrollMs = 50;
};

// ---- Pins (keep these in step with WIRING.md) ----
const int BUTTON_PIN = 2;
const int SERVO_PIN  = 9;
const int RED_PIN    = 3;
const int GREEN_PIN  = 5;
const int BLUE_PIN   = 6;
const int BUZZER_PIN = 8;

// Turn on only for a buzzer module with a transistor driver.
const bool BUZZER_CONNECTED = false;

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

SerialGrid matrix;   // the stand-in above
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
uint8_t scanFrame[8][12];
int faceShown = 0;                 // 0 = none, 1 = NICE face, -1 = NAUGHTY face
unsigned long faceShownMs = 0;

void setRGB(bool r, bool g, bool b) {
  digitalWrite(RED_PIN,   r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN,  b ? HIGH : LOW);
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
  setRGB(true, false, false);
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
    drawTree();
    return;
  }
  if (now - lastFlashMs >= FLASH_MS) {
    lastFlashMs = now;
    flashRed = !flashRed;
    setRGB(flashRed, !flashRed, false);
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

unsigned long lastCharMs = 0;

void readCommands() {
  // Simulator help: if no newline arrives, run the command after 300 ms of quiet.
  if (lineLen > 0 && !Serial.available() && millis() - lastCharMs > 300) {
    lineBuf[lineLen] = '\0';
    lineLen = 0;
    handleCommand(lineBuf);
    return;
  }
  while (Serial.available()) {
    char c = Serial.read();
    lastCharMs = millis();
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
  pinMode(BUZZER_PIN, OUTPUT);
  servo.attach(SERVO_PIN);
  servo.write(servoAngle);
  servoMovedMs = millis();
  scrollText("HO HO HO");
  Serial.println("LOG choir stage ready (Cirkit UNO test copy)");
}

void loop() {
  readCommands();
  updateScan();
  restServo();
  if (faceShown && !scanning && millis() - faceShownMs > FACE_HOLD_MS) {
    faceShown = 0;               // the verdict has had its moment: back to the tree
    drawTree();
  }
  if (millis() - lastEventMs < EVENT_GAP_MS) return;
  if (digitalRead(BUTTON_PIN) != buttonIdleLevel) {
    sendEvent("button");
  }
}
