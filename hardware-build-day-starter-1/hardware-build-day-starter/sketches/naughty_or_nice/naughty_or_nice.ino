/*
  SANTA'S NAUGHTY OR NICE DETECTOR - Hardware Build Day edition (Arduino UNO R4 WiFi)
  ---------------------------------------------------------------------------------
  Walk up to Santa's machine. The HC-SR04 spots you, the LED grid runs a scanning
  animation, the RGB LED flashes red/green and the servo pointer sweeps. Then Santa
  decides: NICE (smiley face, green, pointer right) or NAUGHTY (angry face, red,
  pointer left). The board sends "EVENT verdict result=nice|naughty" to the laptop
  bridge, Claude (as Santa) replies with a cheeky line, and it scrolls across the
  LED grid. The machine re-arms only after the visitor steps away.

  Works WITHOUT the laptop too: the face and colour still show the verdict, and it
  scrolls "NICE!" or "NAUGHTY!" itself if no line arrives from Claude.

  Run with Claude:   python bridge/bridge.py --personality bridge/santa_personality.txt
  Upload:            python upload.py sketches/naughty_or_nice

  Wiring (see WIRING.md):
    HC-SR04          TRIG -> D10, ECHO -> D11, VCC -> 5V, GND -> GND
    Micro servo      orange -> D9, red -> 5V, brown -> GND  (card arrow on the horn)
    RGB LED module   R -> D3, G -> D5, B -> D6, each through a 1k resistor, - -> GND
    Buzzer (optional) ONLY a transistor-driven buzzer module, signal -> D8.
                     Then set BUZZER_CONNECTED = true for Christmas music.
                     R4 pins only give 8 mA: never put a bare buzzer on a pin.

  Libraries: ArduinoGraphics and Servo (installed by SETUP.md),
  Arduino_LED_Matrix (comes with the UNO R4 board package).
*/
#include "ArduinoGraphics.h"   // must be included before Arduino_LED_Matrix.h
#include "Arduino_LED_Matrix.h"
#include <Servo.h>

// ---------------- Pins ----------------
const uint8_t PIN_TRIG   = 10;
const uint8_t PIN_ECHO   = 11;
const uint8_t PIN_SERVO  = 9;
const uint8_t PIN_RED    = 3;
const uint8_t PIN_GREEN  = 5;
const uint8_t PIN_BLUE   = 6;
const uint8_t PIN_BUZZER = 8;

// Turn on ONLY with a transistor-driven buzzer module on D8 (see wiring notes).
const bool BUZZER_CONNECTED = false;

// ---------------- Tuning ----------------
const int  TRIGGER_CM = 50;                 // closer than this starts a scan
const int  CLEAR_CM   = 80;                 // must step back past this to re-arm
const uint8_t HITS_NEEDED = 3;              // consecutive close readings (filters noise)
const unsigned long PING_MS       = 60;
const unsigned long SCAN_MS       = 3500;   // scanning drama
const unsigned long RESULT_MS     = 4000;   // minimum time the verdict face is shown
const unsigned long WAIT_SAY_MS   = 6000;   // how long to wait for Claude's line before scrolling our own
const unsigned long CLEAR_HOLD_MS = 1500;   // visitor must stay away this long to re-arm

// Servo safety (from the build-day rules): stay 10-170 degrees, move in small
// steps, switch the servo off once it has arrived.
const int SERVO_MIN = 10, SERVO_MAX = 170, SERVO_CENTER = 90;
const int SERVO_NAUGHTY = 30, SERVO_NICE = 150;
const unsigned long SERVO_STEP_MS = 8;      // 2 degrees every 8 ms
const unsigned long SERVO_REST_MS = 700;

// ================= Christmas music player (non-blocking) =================
// Note frequencies in Hz (only the ones these songs use).
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_FS4 370
#define NOTE_G4  392
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_FS5 740
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_AS5 932
#define NOTE_B5  988
#define NOTE_C6  1047
#define NOTE_E6  1319
#define NOTE_G6  1568
#define REST     0

// One note = frequency + length in 16th-note units (4 = quarter note, 8 = half note).
struct Note { uint16_t freq; uint8_t len; };

// Plays a melody stored in flash (PROGMEM) without blocking loop().
// Call update() every loop. Each note sounds for 90 % of its length so
// repeated notes (like "jin-gle bells") are heard separately.
class TunePlayer {
 public:
  explicit TunePlayer(uint8_t pin) : pin_(pin) {}
  void play(const Note *song, uint8_t count, uint16_t sixteenthMs) {
    song_ = song; count_ = count; unitMs_ = sixteenthMs; idx_ = 0; paused_ = false; startNote();
  }
  void stop()               { song_ = nullptr; noTone(pin_); }
  bool playing() const      { return song_ != nullptr; }
  void setTempo(uint16_t sixteenthMs) { unitMs_ = sixteenthMs; }
  void pause()  { if (song_ && !paused_) { paused_ = true; noTone(pin_); } }
  void resume() { if (song_ && paused_)  { paused_ = false; startNote(); } }
  void update() {
    if (!song_ || paused_) return;
    if (millis() - noteStart_ >= noteMs_) {
      if (++idx_ >= count_) { stop(); return; }
      startNote();
    }
  }
 private:
  void startNote() {
    Note n; memcpy_P(&n, &song_[idx_], sizeof n);
    noteMs_ = (unsigned long)n.len * unitMs_;
    noteStart_ = millis();
    if (n.freq) tone(pin_, n.freq, noteMs_ * 9 / 10); else noTone(pin_);
  }
  uint8_t pin_; const Note *song_ = nullptr; uint8_t count_ = 0, idx_ = 0;
  uint16_t unitMs_ = 60; unsigned long noteStart_ = 0, noteMs_ = 0; bool paused_ = false;
};
#define SONG_LEN(s) (sizeof(s) / sizeof((s)[0]))

// ---------------- Songs (only used when BUZZER_CONNECTED) ----------------
// Jingle Bells (J. Pierpont, 1857, public domain):
// "Jingle bells, jingle bells, jingle all the way - oh what fun it is to ride in a one-horse open sleigh!"
const Note JINGLE_NICE[] PROGMEM = {
  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},
  {NOTE_E5,4},{NOTE_G5,4},{NOTE_C5,6},{NOTE_D5,2},  {NOTE_E5,16},
  {NOTE_F5,4},{NOTE_F5,4},{NOTE_F5,6},{NOTE_F5,2},  {NOTE_F5,4},{NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,2},{NOTE_E5,2},
  {NOTE_G5,4},{NOTE_G5,4},{NOTE_F5,4},{NOTE_D5,4},  {NOTE_C5,16}
};
// God Rest Ye Merry Gentlemen opening (minor key, very "naughty") + sad trombone
const Note NAUGHTY_SONG[] PROGMEM = {
  {NOTE_E5,4},{NOTE_E5,4},{NOTE_B5,4},{NOTE_B5,4},  {NOTE_A5,4},{NOTE_G5,4},{NOTE_FS5,4},{NOTE_E5,4},
  {NOTE_D5,4},{NOTE_E5,4},{NOTE_FS5,4},{NOTE_G5,4},  {NOTE_A5,4},{NOTE_B5,12},
  {REST,4},{NOTE_G4,5},{REST,1},{NOTE_FS4,5},{REST,1},{NOTE_F4,5},{REST,1},{NOTE_E4,16}
};

// ---------------- LED grid pictures (8 rows x 12 columns) ----------------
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
uint8_t TREE[8][12] = {
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0}
};
uint8_t scratch[8][12];

// ---------------- State ----------------
enum State { IDLE, SCANNING, RESULT, WAIT_CLEAR };
State state = IDLE;

ArduinoLEDMatrix matrix;
Servo pointer;
TunePlayer music(PIN_BUZZER);

unsigned long stateStart = 0, lastPing = 0, lastFlash = 0, lastFrame = 0, clearSince = 0;
uint8_t closeHits = 0;
bool verdictNice = false, flashToggle = false, sayShown = false;
char pendingSay[40] = "";              // line from Claude waiting to be scrolled
char lineBuf[96]; size_t lineLen = 0;  // incoming serial command

int servoAngle = SERVO_CENTER, servoTarget = SERVO_CENTER;
unsigned long servoLastStep = 0, servoArrivedAt = 0;

// ---------------- Servo: gentle, non-blocking ----------------
void servoTo(int target) {
  servoTarget = constrain(target, SERVO_MIN, SERVO_MAX);
  if (!pointer.attached()) { pointer.attach(PIN_SERVO); pointer.write(servoAngle); }
}
void updateServo() {
  if (!pointer.attached()) return;
  unsigned long now = millis();
  if (servoAngle != servoTarget) {
    if (now - servoLastStep >= SERVO_STEP_MS) {
      servoLastStep = now;
      int diff = servoTarget - servoAngle;
      servoAngle += constrain(diff, -2, 2);
      pointer.write(servoAngle);
      servoArrivedAt = now;
    }
  } else if (now - servoArrivedAt > SERVO_REST_MS && state != SCANNING) {
    pointer.detach();   // arrived: stop pushing and drawing current
  }
}

// ---------------- Helpers ----------------
void setRGB(bool r, bool g, bool b) {
  digitalWrite(PIN_RED, r); digitalWrite(PIN_GREEN, g); digitalWrite(PIN_BLUE, b);
}

// Distance in cm; 0 / no echo / over 400 cm counts as "nobody" (999).
int readDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000UL);
  int cm = (int)(us / 58UL);
  if (us == 0 || cm > 400) return 999;
  return cm;
}

// Scroll text on the LED grid. NOTE: this blocks for a few seconds while it scrolls.
void scrollText(const char *text) {
  char padded[56];
  snprintf(padded, sizeof(padded), "   %s   ", text);
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textScrollSpeed(50);
  matrix.textFont(Font_5x7);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println(padded);
  matrix.endText(SCROLL_LEFT);
  matrix.endDraw();
}

// Commands from the bridge. Only SAY is used: the board itself controls the servo,
// LED and buzzer so they always match the verdict.
void handleCommand(char *cmd) {
  if (!strncmp(cmd, "SAY ", 4)) {
    strncpy(pendingSay, cmd + 4, sizeof(pendingSay) - 1);
    pendingSay[sizeof(pendingSay) - 1] = '\0';
  }
}
void readCommands() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') { lineBuf[lineLen] = '\0'; if (lineLen) handleCommand(lineBuf); lineLen = 0; }
    else if (lineLen < sizeof(lineBuf) - 1) lineBuf[lineLen++] = c;
  }
}

void enterState(State s) {
  state = s; stateStart = millis();
  switch (s) {
    case IDLE:
      setRGB(0, 0, 0); music.stop(); servoTo(SERVO_CENTER); closeHits = 0;
      matrix.renderBitmap(TREE, 8, 12);
      Serial.println("LOG ready - approach Santa's detector");
      break;
    case SCANNING:
      pendingSay[0] = '\0';                 // forget any old line
      servoTo(SERVO_NAUGHTY);
      Serial.println("LOG visitor detected, scanning");
      break;
    case RESULT:
      randomSeed(micros());                 // visitor timing = unpredictable verdict
      verdictNice = random(0, 2) == 1;
      sayShown = false;
      if (verdictNice) {
        setRGB(0, 1, 0); servoTo(SERVO_NICE); matrix.renderBitmap(FACE_NICE, 8, 12);
        if (BUZZER_CONNECTED) music.play(JINGLE_NICE, SONG_LEN(JINGLE_NICE), 60);
        Serial.println("EVENT verdict result=nice");
      } else {
        setRGB(1, 0, 0); servoTo(SERVO_NAUGHTY); matrix.renderBitmap(FACE_NAUGHTY, 8, 12);
        if (BUZZER_CONNECTED) music.play(NAUGHTY_SONG, SONG_LEN(NAUGHTY_SONG), 85);
        Serial.println("EVENT verdict result=naughty");
      }
      break;
    case WAIT_CLEAR:
      setRGB(0, 0, 0); music.stop(); servoTo(SERVO_CENTER); clearSince = 0;
      matrix.renderBitmap(TREE, 8, 12);
      Serial.println("LOG next visitor please - step back to reset");
      break;
  }
}

void setup() {
  Serial.begin(115200);
  matrix.begin();
  pinMode(PIN_TRIG, OUTPUT); pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_RED, OUTPUT); pinMode(PIN_GREEN, OUTPUT); pinMode(PIN_BLUE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  servoTo(SERVO_CENTER); servoArrivedAt = millis();
  randomSeed(analogRead(A1));
  scrollText("HO HO HO");
  enterState(IDLE);
}

void loop() {
  unsigned long now = millis();
  readCommands();
  updateServo();
  music.update();

  switch (state) {
    case IDLE:
      if (now - lastFrame >= 500) {         // twinkling star on the tree
        lastFrame = now;
        uint8_t v = (now / 500) % 2;
        TREE[0][5] = TREE[0][6] = v;
        matrix.renderBitmap(TREE, 8, 12);
      }
      if (now - lastPing >= PING_MS) {
        lastPing = now;
        closeHits = (readDistanceCm() < TRIGGER_CM) ? closeHits + 1 : 0;
        if (closeHits >= HITS_NEEDED) enterState(SCANNING);
      }
      break;

    case SCANNING: {
      unsigned long t = now - stateStart;
      unsigned long period = 180 - (120UL * t) / SCAN_MS;     // flashes speed up
      if (now - lastFlash >= period) {
        lastFlash = now; flashToggle = !flashToggle;
        setRGB(flashToggle, !flashToggle, 0);
        if (BUZZER_CONNECTED) tone(PIN_BUZZER, 600 + (1400UL * t) / SCAN_MS, 40);
      }
      if (now - lastFrame >= 40) {                            // sweeping scan bar
        lastFrame = now;
        unsigned long p = t % 1100;
        int col = p < 550 ? p / 50 : 11 - (p - 550) / 50;
        memset(scratch, 0, sizeof(scratch));
        for (int r = 0; r < 8; r++) scratch[r][constrain(col, 0, 11)] = 1;
        matrix.renderBitmap(scratch, 8, 12);
      }
      // pointer swings between the two sides of the dial
      if (servoAngle == servoTarget) servoTo(servoTarget == SERVO_NAUGHTY ? SERVO_NICE : SERVO_NAUGHTY);
      if (t >= SCAN_MS) enterState(RESULT);
      break;
    }

    case RESULT:
      // After the minimum time and the song, scroll Claude's line (or our own if none came).
      if (now - stateStart >= RESULT_MS && !music.playing() && !sayShown &&
          (pendingSay[0] || now - stateStart >= WAIT_SAY_MS)) {
        sayShown = true;
        while (servoAngle != servoTarget) { updateServo(); delay(1); }   // finish the move first
        scrollText(pendingSay[0] ? pendingSay : (verdictNice ? "NICE!" : "NAUGHTY!"));
        pendingSay[0] = '\0';
        enterState(WAIT_CLEAR);
      }
      break;

    case WAIT_CLEAR:
      if (now - lastPing >= PING_MS) {
        lastPing = now;
        if (readDistanceCm() > CLEAR_CM) {
          if (clearSince == 0) clearSince = now;
          if (now - clearSince >= CLEAR_HOLD_MS) enterState(IDLE);
        } else clearSince = 0;
      }
      break;
  }
}
