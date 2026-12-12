/*
  Naughty or Nice Choir: the stage. For the Arduino UNO R4 WiFi.

  Works with "python bridge/bridge.py --choir" on the laptop. The camera page
  spots a new person, the bridge sends SCAN (the LED flashes red and green and
  the grid shows "?"), asks Claude for a verdict, then sends:
    LED green / LED red      the verdict colour (stops the flashing)
    SERVO <angle>            Santa's arm points at the NICE or NAUGHTY card
    SAY <text>               scroll Claude's line on the LED grid
  Between people, the grid shows a little Christmas tree.

  Same commands as the starter sketch (SAY, SERVO, LED, BEEP) plus SCAN, and
  the button still sends "EVENT button".

  Wiring: the same as the starter sketch, see WIRING.md.
    Button module    S -> D2, + -> 5V, - -> GND
    Micro servo      orange -> D9, red -> 5V, brown -> GND
                     Keep the arm light (cardboard): a stalled servo resets the board.
                     About 155 points at NICE, about 25 at NAUGHTY: put the cards there.
    RGB LED module   R -> D3, G -> D5, B -> D6, - -> GND
                     Each colour needs a 1k resistor in series unless the
                     module already has resistors on it: R4 pins only give 8 mA.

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

// Turn on only for a buzzer module with a transistor driver.
const bool BUZZER_CONNECTED = false;

const unsigned long EVENT_GAP_MS = 3000;    // at most one button event every 3 seconds
const unsigned long FLASH_MS = 150;         // red/green swap speed while scanning
const unsigned long SCAN_GIVE_UP_MS = 15000;  // stop flashing if no verdict ever comes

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

// A big "?" while Santa makes up his mind.
void drawQuestion() {
  matrix.beginDraw();
  matrix.clear();
  matrix.stroke(0xFFFFFFFF);
  matrix.textFont(Font_5x7);
  matrix.beginText(4, 1, 0xFFFFFF);
  matrix.print("?");
  matrix.endText();
  matrix.endDraw();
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
  drawTree();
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
  scanStartMs = lastFlashMs = millis();
  flashRed = true;
  setRGB(true, false, false);
  drawQuestion();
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
}

void handleCommand(char *cmd) {
  if (!strcmp(cmd, "SCAN")) {
    startScan();
  } else if (!strncmp(cmd, "SAY ", 4)) {
    scrollText(cmd + 4);
  } else if (!strncmp(cmd, "SERVO ", 6)) {
    moveServo(atoi(cmd + 6));
  } else if (!strncmp(cmd, "LED ", 4)) {
    if (scanning) {        // the verdict is in: stop flashing
      scanning = false;
      drawTree();
    }
    setColour(cmd + 4);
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
  pinMode(BUZZER_PIN, OUTPUT);
  servo.attach(SERVO_PIN);
  servo.write(servoAngle);
  servoMovedMs = millis();
  scrollText("HO HO HO");
  Serial.println("LOG choir stage ready");
}

void loop() {
  readCommands();
  updateScan();
  restServo();
  if (millis() - lastEventMs < EVENT_GAP_MS) return;
  if (digitalRead(BUTTON_PIN) != buttonIdleLevel) {
    sendEvent("button");
  }
}
