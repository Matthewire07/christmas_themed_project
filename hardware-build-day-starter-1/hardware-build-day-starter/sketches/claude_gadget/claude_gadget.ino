/*
  CBC Hardware Build Day: Claude gadget starter for the Arduino UNO R4 WiFi.

  Works with bridge/bridge.py on the laptop. The board sends events such as
  "EVENT button" over the USB cable; the laptop asks Claude and sends back
  commands: SAY <text>, SERVO <0-180>, LED <colour>, BEEP <ms>.

  Wiring (change the pin numbers below to match yours):
    Button module    S -> D2, + -> 5V, - -> GND
    Motion sensor    OUT -> A0, VCC -> 5V, GND -> GND
                     It outputs 3.3V, which the R4 can't read reliably as a
                     digital HIGH, so we read it as an analogue voltage instead.
    Micro servo      orange -> D9, red -> 5V, brown -> GND
                     Keep what it moves light. The code keeps it away from its
                     end stops, moves it gently and switches it off once it
                     has arrived, because a stalled servo can reset the board.
    RGB LED module   R -> D3, G -> D5, B -> D6, - -> GND
                     Each colour needs a 1k resistor in series unless the
                     module already has resistors on it: R4 pins only give 8 mA.
    Buzzer           Only a buzzer module with its own transistor driver.
                     A buzzer straight on a pin draws too much current for the R4.
  Anything you haven't wired is simply ignored.

  Libraries: ArduinoGraphics and Servo (install both),
  Arduino_LED_Matrix (comes with the UNO R4 board package).
*/

#include "ArduinoGraphics.h"   // must be included before Arduino_LED_Matrix.h
#include "Arduino_LED_Matrix.h"
#include <Servo.h>

// ---- Pins ----
const int BUTTON_PIN = 2;
const int MOTION_PIN = A0;
const int SERVO_PIN  = 9;
const int RED_PIN    = 3;
const int GREEN_PIN  = 5;
const int BLUE_PIN   = 6;
const int BUZZER_PIN = 8;

// Turn on once the motion sensor is wired: an unconnected analogue pin
// floats and would fire random "motion" events.
const bool MOTION_SENSOR_CONNECTED = false;
const int  MOTION_THRESHOLD = 400;          // 3.3V reads as roughly 675 of 1023

// Turn on only for a buzzer module with a transistor driver (see wiring notes).
const bool BUZZER_CONNECTED = false;

const unsigned long EVENT_GAP_MS = 3000;    // at most one event every 3 seconds

// Servo safety: a servo pushing against its end stop or a heavy load draws
// enough current through the USB cable to reset the board.
const int SERVO_MIN = 10;                   // degrees: stay clear of the end stops
const int SERVO_MAX = 170;
const unsigned long SERVO_REST_MS = 700;    // switch it off this long after it moves

ArduinoLEDMatrix matrix;
Servo servo;
int servoAngle = 90;
unsigned long servoMovedMs = 0;

int buttonIdleLevel;          // what the button pin reads when not pressed
unsigned long lastEventMs = 0;
char lineBuf[96];
size_t lineLen = 0;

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
}

void setColour(const char *name) {
  bool r = false, g = false, b = false;
  if      (!strcmp(name, "red"))    { r = true; }
  else if (!strcmp(name, "green"))  { g = true; }
  else if (!strcmp(name, "blue"))   { b = true; }
  else if (!strcmp(name, "yellow")) { r = true; g = true; }
  else if (!strcmp(name, "purple")) { r = true; b = true; }
  else if (!strcmp(name, "white"))  { r = true; g = true; b = true; }
  digitalWrite(RED_PIN,   r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN,  b ? HIGH : LOW);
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
    servo.detach();   // it has arrived: stop it pushing, and drawing current
  }
}

void beep(int ms) {
  if (!BUZZER_CONNECTED) return;
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void handleCommand(char *cmd) {
  if (!strncmp(cmd, "SAY ", 4)) {
    scrollText(cmd + 4);
  } else if (!strncmp(cmd, "SERVO ", 6)) {
    moveServo(atoi(cmd + 6));
  } else if (!strncmp(cmd, "LED ", 4)) {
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
  Serial.print(name);
  // Add readings for Claude to react to, for example a light sensor on A1:
  // Serial.print(" light="); Serial.print(analogRead(A1));
  Serial.println();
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
  scrollText("HI");
  Serial.println("LOG ready");
}

void loop() {
  readCommands();
  restServo();
  if (millis() - lastEventMs < EVENT_GAP_MS) return;
  if (digitalRead(BUTTON_PIN) != buttonIdleLevel) {
    sendEvent("button");
  } else if (MOTION_SENSOR_CONNECTED && analogRead(MOTION_PIN) > MOTION_THRESHOLD) {
    sendEvent("motion");
  }
}
