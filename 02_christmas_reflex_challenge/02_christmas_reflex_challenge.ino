/*
  CHRISTMAS REFLEX CHALLENGE
  --------------------------
  1. Press START (yellow "star" LED blinks while waiting for a player).
  2. Wait... a random 1.5-5 s delay.
  3. The RED or GREEN LED lights up -> smash the MATCHING button as fast as you can.
  4. Reaction time (measured with millis()) is printed on the Serial Monitor,
     rated with LED flashes, and the best time of the session is remembered.
  Pressing a colour button before the light comes on = FALSE START (penalty buzz).
  Pressing the wrong colour, or taking longer than 2 s = FAIL (sad "wah wah wah waaah").
  Christmas music: a good round plays Deck the Halls' "fa-la-la-la-la";
  a NEW BEST TIME plays "Jingle bells, jingle bells, jingle all the way!".

  Board: Arduino Uno. No libraries needed.
  Buttons use the internal pull-ups (pressed = LOW), so no external resistors are needed.
*/

// ---------------- Pin definitions ----------------
const uint8_t PIN_BTN_START = 2;   // START button   -> GND
const uint8_t PIN_BTN_RED   = 3;   // RED button     -> GND
const uint8_t PIN_BTN_GREEN = 4;   // GREEN button   -> GND
const uint8_t PIN_LED_RED   = 9;   // Red LED via 220 ohm
const uint8_t PIN_LED_GREEN = 10;  // Green LED via 220 ohm
const uint8_t PIN_LED_STAR  = 11;  // Yellow "star"/status LED via 220 ohm
const uint8_t PIN_BUZZER    = 8;   // Passive buzzer via 100 ohm

// ---------------- Tuning ----------------
const unsigned long WAIT_MIN_MS    = 1500;
const unsigned long WAIT_MAX_MS    = 5000;
const unsigned long TIMEOUT_MS     = 2000;   // too slow after this
const unsigned long RESULT_MS      = 3000;   // how long the result is displayed
const unsigned long DEBOUNCE_MS    = 10;   // short enough for quick clicks in simulators, still filters real switch bounce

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
// Deck the Halls - just the "fa-la-la-la-la, la-la-la-la"
const Note FA_LA_LA[] PROGMEM = {
  {NOTE_D5,2},{NOTE_E5,2},{NOTE_F5,2},{NOTE_D5,2},{NOTE_E5,6},{NOTE_D5,2},  {NOTE_C5,4},{NOTE_B4,4},{NOTE_C5,8}
};
// Jingle Bells - just "jingle bells, jingle bells, jingle all the way"
const Note JINGLE_SHORT[] PROGMEM = {
  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},
  {NOTE_E5,4},{NOTE_G5,4},{NOTE_C5,6},{NOTE_D5,2},  {NOTE_E5,16}
};
// Sad "wah wah wah waaah"
const Note SAD_WAH[] PROGMEM = {
  {NOTE_G4,5},{REST,1},{NOTE_FS4,5},{REST,1},{NOTE_F4,5},{REST,1},{NOTE_E4,14}
};

TunePlayer music(PIN_BUZZER);

// Game states. Defined before any function, because the Arduino IDE inserts its
// auto-generated function prototypes above the first function in the sketch.
enum State { IDLE, WAITING, GO, SHOW_RESULT };

// ---------------- Debounced button helper ----------------
struct Button {
  uint8_t pin;
  bool stable;          // debounced level: true = pressed
  bool lastRaw;
  unsigned long changedAt;
  bool pressedEvent;    // true for exactly one loop() after a press
};
Button btnStart = {PIN_BTN_START, false, false, 0, false};
Button btnRed   = {PIN_BTN_RED,   false, false, 0, false};
Button btnGreen = {PIN_BTN_GREEN, false, false, 0, false};

void updateButton(Button &b) {
  bool raw = digitalRead(b.pin) == LOW;      // pull-up: LOW = pressed
  b.pressedEvent = false;
  if (raw != b.lastRaw) { b.lastRaw = raw; b.changedAt = millis(); }
  if (millis() - b.changedAt >= DEBOUNCE_MS && raw != b.stable) {
    b.stable = raw;
    if (raw) b.pressedEvent = true;
  }
}

// ---------------- State ----------------
State state = IDLE;
unsigned long stateStart = 0, waitDuration = 0, goTime = 0, lastBlink = 0;
uint8_t targetColour = 0;           // 0 = red, 1 = green
unsigned long bestTime = 0;         // 0 = no best yet
uint8_t resultFlashes = 0;          // rating flashes still to show
bool resultGood = false;

void allLedsOff() {
  digitalWrite(PIN_LED_RED, LOW); digitalWrite(PIN_LED_GREEN, LOW); digitalWrite(PIN_LED_STAR, LOW);
}


void enterState(State s) {
  state = s; stateStart = millis();
  switch (s) {
    case IDLE:
      allLedsOff();
      Serial.println(F("\nPress START to play!"));
      break;
    case WAITING:
      allLedsOff(); music.stop();
      waitDuration = random(WAIT_MIN_MS, WAIT_MAX_MS + 1);
      tone(PIN_BUZZER, 880, 80);
      Serial.println(F("Get ready... watch the lights!"));
      break;
    case GO:
      targetColour = random(0, 2);
      digitalWrite(targetColour == 0 ? PIN_LED_RED : PIN_LED_GREEN, HIGH);
      goTime = millis();
      break;
    case SHOW_RESULT:
      lastBlink = millis();
      break;
  }
}

// Finish a round. reaction = 0 means failed.
void finishRound(unsigned long reaction, const __FlashStringHelper *why, bool falseStart) {
  allLedsOff();
  if (reaction == 0) {
    resultGood = false; resultFlashes = 6;           // red flashing
    if (falseStart) tone(PIN_BUZZER, 150, 700);       // harsh penalty buzz
    else music.play(SAD_WAH, SONG_LEN(SAD_WAH), 55);  // sad "wah wah wah waaah"
    Serial.print(F("FAIL: ")); Serial.println(why);
  } else {
    resultGood = true;
    // Rating: more green flashes = faster. <250 ms = 5, <350 = 4, <450 = 3, <600 = 2, else 1.
    resultFlashes = reaction < 250 ? 5 : reaction < 350 ? 4 : reaction < 450 ? 3 : reaction < 600 ? 2 : 1;
    resultFlashes *= 2;                               // on+off phases
    Serial.print(F("Reaction time: ")); Serial.print(reaction); Serial.println(F(" ms"));
    if (bestTime == 0 || reaction < bestTime) {
      bestTime = reaction;
      Serial.println(F("*** NEW BEST TIME! Santa is impressed! ***"));
      music.play(JINGLE_SHORT, SONG_LEN(JINGLE_SHORT), 50);   // record = Jingle Bells!
    } else {
      music.play(FA_LA_LA, SONG_LEN(FA_LA_LA), 50);           // good round = "fa-la-la-la-la"
    }
    Serial.print(F("Best so far: ")); Serial.print(bestTime); Serial.println(F(" ms"));
  }
  enterState(SHOW_RESULT);
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BTN_START, INPUT_PULLUP);
  pinMode(PIN_BTN_RED, INPUT_PULLUP);
  pinMode(PIN_BTN_GREEN, INPUT_PULLUP);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_STAR, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  randomSeed(analogRead(A0));        // A0 unconnected = noise source
  enterState(IDLE);
}

void loop() {
  updateButton(btnStart); updateButton(btnRed); updateButton(btnGreen);
  music.update();
  unsigned long now = millis();
  bool colourPressed = btnRed.pressedEvent || btnGreen.pressedEvent;

  switch (state) {
    case IDLE:
      if (now - lastBlink >= 500) {            // slow "twinkle" of the star LED
        lastBlink = now;
        digitalWrite(PIN_LED_STAR, !digitalRead(PIN_LED_STAR));
      }
      if (btnStart.pressedEvent) {
        randomSeed(micros());                  // human timing = good randomness
        enterState(WAITING);
      }
      break;

    case WAITING:
      digitalWrite(PIN_LED_STAR, HIGH);        // star steady = "get ready"
      if (colourPressed) finishRound(0, F("FALSE START! Naughty list for you."), true);
      else if (now - stateStart >= waitDuration) { digitalWrite(PIN_LED_STAR, LOW); enterState(GO); }
      break;

    case GO: {
      bool correct = (targetColour == 0) ? btnRed.pressedEvent : btnGreen.pressedEvent;
      bool wrong   = (targetColour == 0) ? btnGreen.pressedEvent : btnRed.pressedEvent;
      if (correct) {
        // Use the moment the contact first closed (before the debounce delay),
        // so the debounce delay is not added to the player's time.
        Button &b = (targetColour == 0) ? btnRed : btnGreen;
        if ((long)(b.changedAt - goTime) < 0) finishRound(0, F("FALSE START! (pressed before the light)"), true);
        else finishRound(max(1UL, b.changedAt - goTime), nullptr, false);
      }
      else if (wrong) finishRound(0, F("Wrong colour!"), false);
      else if (now - goTime >= TIMEOUT_MS) finishRound(0, F("Too slow - the reindeer fell asleep."), false);
      break;
    }

    case SHOW_RESULT:
      // Flash the rating: green = success (more flashes = faster), red = fail.
      if (resultFlashes > 0 && now - lastBlink >= 150) {
        lastBlink = now;
        resultFlashes--;
        digitalWrite(resultGood ? PIN_LED_GREEN : PIN_LED_RED, resultFlashes % 2);
      }
      // Reset for the next player once the result time is up AND the song has finished.
      if (now - stateStart >= RESULT_MS && !music.playing()) enterState(IDLE);
      break;
  }
}
