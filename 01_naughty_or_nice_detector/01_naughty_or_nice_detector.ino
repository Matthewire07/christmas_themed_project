/*
  SANTA'S NAUGHTY OR NICE DETECTOR
  ---------------------------------
  A visitor walks up -> HC-SR04 detects them -> dramatic "scan" (flashing LEDs,
  sweeping servo pointer, rising beeps) -> random verdict: NAUGHTY or NICE.
  The servo pointer points at a printed NAUGHTY/NICE dial, the matching LED lights,
  and a Christmas song plays: JINGLE BELLS for nice, a gloomy minor-key
  GOD REST YE MERRY GENTLEMEN + sad trombone for naughty. The machine re-arms only after the visitor
  walks away, so one person can't keep triggering it by standing there.

  Board: Arduino Uno. Libraries: Servo (ships with the Arduino IDE). No external libraries.

  Non-blocking design: everything runs from a state machine driven by millis().
  The only short block is pulseIn() (max 25 ms timeout).
*/
#include <Servo.h>

// ---------------- Pin definitions ----------------
const uint8_t PIN_TRIG   = 9;   // HC-SR04 TRIG
const uint8_t PIN_ECHO   = 10;  // HC-SR04 ECHO
const uint8_t PIN_SERVO  = 6;   // SG90 signal (orange wire)
const uint8_t PIN_LED_R  = 4;   // Red "NAUGHTY" LED (via 220 ohm)
const uint8_t PIN_LED_G  = 5;   // Green "NICE" LED (via 220 ohm)
const uint8_t PIN_BUZZER = 8;   // Passive buzzer + (via 100 ohm)

// ---------------- Tuning ----------------
const int  TRIGGER_CM       = 50;    // visitor closer than this starts a scan
const int  CLEAR_CM         = 80;    // visitor must step back past this to re-arm
const uint8_t HITS_NEEDED   = 3;     // consecutive close readings required (filters noise)
const unsigned long PING_MS       = 60;    // time between distance readings
const unsigned long SCAN_MS       = 3500;  // length of the scanning drama
const unsigned long RESULT_MS     = 5000;  // how long the verdict is shown
const unsigned long CLEAR_HOLD_MS = 1500;  // visitor must stay away this long to re-arm

const uint8_t SERVO_CENTER = 90;
const uint8_t SERVO_NAUGHTY = 25;    // pointer angle for NAUGHTY side of the dial
const uint8_t SERVO_NICE    = 155;   // pointer angle for NICE side of the dial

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

// ---------------- Songs ----------------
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

// ---------------- State ----------------
enum State { IDLE, SCANNING, RESULT, WAIT_CLEAR };
State state = IDLE;
Servo pointer;

unsigned long stateStart = 0, lastPing = 0, lastFlash = 0, clearSince = 0;
uint8_t closeHits = 0;
bool verdictNice = false;
bool flashToggle = false;

TunePlayer music(PIN_BUZZER);

// ---------------- Helpers ----------------
// Returns distance in cm, or 999 if nothing in range / no echo.
int readDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 25000UL);  // 25 ms ~ 4 m max
  if (us == 0) return 999;
  return (int)(us / 58UL);
}

void setLeds(bool red, bool green) {
  digitalWrite(PIN_LED_R, red ? HIGH : LOW);
  digitalWrite(PIN_LED_G, green ? HIGH : LOW);
}

void enterState(State s) {
  state = s; stateStart = millis();
  switch (s) {
    case IDLE:
      setLeds(false, false); music.stop();
      pointer.write(SERVO_CENTER); closeHits = 0;
      Serial.println(F("Ready. Approach the detector..."));
      break;
    case SCANNING:
      Serial.println(F("Visitor detected! SCANNING..."));
      lastFlash = 0;
      break;
    case RESULT:
      // Seed again with timing jitter from the visitor so verdicts are unpredictable.
      randomSeed(micros() ^ analogRead(A0));
      verdictNice = random(0, 2) == 1;
      if (verdictNice) {
        setLeds(false, true); pointer.write(SERVO_NICE);
        music.play(JINGLE_NICE, SONG_LEN(JINGLE_NICE), 60);   // Jingle Bells!
        Serial.println(F("VERDICT: NICE! Ho ho ho!"));
      } else {
        setLeds(true, false); pointer.write(SERVO_NAUGHTY);
        music.play(NAUGHTY_SONG, SONG_LEN(NAUGHTY_SONG), 85);   // gloomy God Rest Ye + sad trombone
        Serial.println(F("VERDICT: NAUGHTY! Coal for you!"));
      }
      break;
    case WAIT_CLEAR:
      setLeds(false, false); music.stop();
      pointer.write(SERVO_CENTER); clearSince = 0;
      Serial.println(F("Next visitor please - step back to reset."));
      break;
  }
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pointer.attach(PIN_SERVO);
  randomSeed(analogRead(A0));   // A0 left unconnected = noise source
  enterState(IDLE);
}

void loop() {
  unsigned long now = millis();
  music.update();

  switch (state) {
    case IDLE:
      if (now - lastPing >= PING_MS) {
        lastPing = now;
        int d = readDistanceCm();
        closeHits = (d < TRIGGER_CM) ? closeHits + 1 : 0;
        if (closeHits >= HITS_NEEDED) enterState(SCANNING);
      }
      break;

    case SCANNING: {
      unsigned long t = now - stateStart;
      // Flash speeds up as the scan progresses (180 ms -> 60 ms).
      unsigned long period = 180 - (120UL * t) / SCAN_MS;
      if (now - lastFlash >= period) {
        lastFlash = now;
        flashToggle = !flashToggle;
        setLeds(flashToggle, !flashToggle);
        tone(PIN_BUZZER, 600 + (1400UL * t) / SCAN_MS, 40);   // rising "scanning" blip
      }
      // Servo sweeps back and forth across the dial, roughly 1.2 s per sweep.
      unsigned long phase = t % 1200;
      int angle = phase < 600 ? map(phase, 0, 599, SERVO_NAUGHTY, SERVO_NICE)
                              : map(phase, 600, 1199, SERVO_NICE, SERVO_NAUGHTY);
      pointer.write(angle);
      if (t >= SCAN_MS) enterState(RESULT);
      break;
    }

    case RESULT:
      // Hold the verdict until the minimum time has passed AND the song has finished.
      if (now - stateStart >= RESULT_MS && !music.playing()) enterState(WAIT_CLEAR);
      break;

    case WAIT_CLEAR:
      // Re-arm only once the visitor has stepped away for CLEAR_HOLD_MS.
      if (now - lastPing >= PING_MS) {
        lastPing = now;
        int d = readDistanceCm();
        if (d > CLEAR_CM) {
          if (clearSince == 0) clearSince = now;
          if (now - clearSince >= CLEAR_HOLD_MS) enterState(IDLE);
        } else {
          clearSince = 0;
        }
      }
      break;
  }
}
