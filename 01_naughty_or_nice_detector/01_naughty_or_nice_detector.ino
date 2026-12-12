/*
  SANTA'S NAUGHTY OR NICE DETECTOR
  ---------------------------------
  A visitor walks up -> HC-SR04 detects them -> dramatic "scan" (flashing LEDs,
  sweeping servo pointer, rising beeps) -> random verdict: NAUGHTY or NICE.
  The servo pointer points at a printed NAUGHTY/NICE dial, the matching LED lights,
  and a matching tune plays. The machine re-arms only after the visitor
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

// ---------------- Melodies (frequency Hz, duration ms; 0 Hz = rest) ----------------
const int NICE_TUNE[][2] = {          // "Jingle bells, jingle bells, jingle all the way"
  {659,150},{659,150},{659,300},{0,50},{659,150},{659,150},{659,300},{0,50},
  {659,150},{784,150},{523,200},{587,100},{659,500}
};
const int NAUGHTY_TUNE[][2] = {       // sad descending "wah wah wah waaah"
  {392,350},{0,60},{370,350},{0,60},{349,350},{0,60},{330,900}
};

// ---------------- State ----------------
enum State { IDLE, SCANNING, RESULT, WAIT_CLEAR };
State state = IDLE;
Servo pointer;

unsigned long stateStart = 0, lastPing = 0, lastFlash = 0, clearSince = 0;
uint8_t closeHits = 0;
bool verdictNice = false;
bool flashToggle = false;

// Non-blocking melody player
const int (*tune)[2] = nullptr;
uint8_t tuneLen = 0, tuneIdx = 0;
unsigned long noteStart = 0;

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

void startTune(const int (*t)[2], uint8_t len) {
  tune = t; tuneLen = len; tuneIdx = 0; noteStart = millis();
  if (tune[0][0]) tone(PIN_BUZZER, tune[0][0]); else noTone(PIN_BUZZER);
}

void updateTune() {
  if (!tune) return;
  if (millis() - noteStart >= (unsigned long)tune[tuneIdx][1]) {
    tuneIdx++;
    if (tuneIdx >= tuneLen) { noTone(PIN_BUZZER); tune = nullptr; return; }
    noteStart = millis();
    if (tune[tuneIdx][0]) tone(PIN_BUZZER, tune[tuneIdx][0]); else noTone(PIN_BUZZER);
  }
}

void enterState(State s) {
  state = s; stateStart = millis();
  switch (s) {
    case IDLE:
      setLeds(false, false); noTone(PIN_BUZZER); tune = nullptr;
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
        startTune(NICE_TUNE, sizeof(NICE_TUNE) / sizeof(NICE_TUNE[0]));
        Serial.println(F("VERDICT: NICE! Ho ho ho!"));
      } else {
        setLeds(true, false); pointer.write(SERVO_NAUGHTY);
        startTune(NAUGHTY_TUNE, sizeof(NAUGHTY_TUNE) / sizeof(NAUGHTY_TUNE[0]));
        Serial.println(F("VERDICT: NAUGHTY! Coal for you!"));
      }
      break;
    case WAIT_CLEAR:
      setLeds(false, false); noTone(PIN_BUZZER); tune = nullptr;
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
  updateTune();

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
      if (now - stateStart >= RESULT_MS) enterState(WAIT_CLEAR);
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
