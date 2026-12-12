/*
  GRINCH COOKIE-JAR ALARM  ("Ho Ho NO!")
  --------------------------------------
  Santa's cookie sits on top of a light sensor (LDR). While the cookie covers it,
  the sensor is dark and the alarm is ARMED (green LED glows).
  If a cookie thief lifts the cookie, light hits the LDR and:
     - red/blue LEDs flash like a police car,
     - a wailing siren plays, mixed with the "ding-a-ling" of Carol of the Bells,
     - the "Grinches caught" counter goes up (Serial Monitor).
  The real Santa knows the secret: hold the hidden SANTA button while taking the
  cookie and you get WE WISH YOU A MERRY CHRISTMAS instead of the alarm.
  A little sleigh-bell chime confirms whenever the alarm arms.
  Put the cookie back -> alarm re-arms automatically.

  Self-calibrating: at power-up it measures the room light (place the cookie AFTER
  the green LED starts blinking), so it works in any room. Works with a plain LDR + 10k
  divider OR a 3/4-pin "LDR sensor module" (AO pin) - their readings go in opposite
  directions, and the code accepts either.

  Board: Arduino Uno. No libraries needed.
*/

// ---------------- Pin definitions ----------------
const uint8_t PIN_LDR       = A0;  // LDR voltage divider (LDR to 5V, 10k to GND)
const uint8_t PIN_BTN_SANTA = 2;   // Hidden "Santa" button -> GND (internal pull-up)
const uint8_t PIN_LED_RED   = 5;   // Police red LED via 220 ohm
const uint8_t PIN_LED_BLUE  = 6;   // Police blue LED via 220 ohm
const uint8_t PIN_LED_ARMED = 7;   // Green "armed" LED via 220 ohm
const uint8_t PIN_BUZZER    = 8;   // Passive buzzer via 100 ohm

// ---------------- Tuning ----------------
const unsigned long CALIBRATE_MS  = 2000;  // measure room light at start-up
const unsigned long ALARM_MIN_MS  = 4000;  // alarm runs at least this long
const unsigned long STABLE_MS     = 300;   // light level must persist this long (debounce)
const int COVER_MARGIN_MAX        = 120;   // reading must differ from the room by this much = "cookie present"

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
// We Wish You a Merry Christmas (traditional English carol)
const Note WE_WISH[] PROGMEM = {
  {NOTE_D5,4},
  {NOTE_G5,4},{NOTE_G5,2},{NOTE_A5,2},{NOTE_G5,2},{NOTE_FS5,2},  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,4},
  {NOTE_A5,4},{NOTE_A5,2},{NOTE_B5,2},{NOTE_A5,2},{NOTE_G5,2},   {NOTE_FS5,4},{NOTE_D5,4},{NOTE_D5,4},
  {NOTE_B5,4},{NOTE_B5,2},{NOTE_C6,2},{NOTE_B5,2},{NOTE_A5,2},   {NOTE_G5,4},{NOTE_E5,4},{NOTE_D5,2},{NOTE_D5,2},
  {NOTE_E5,4},{NOTE_A5,4},{NOTE_FS5,4},  {NOTE_G5,12}
};
// Little sleigh-bell chime
const Note SLEIGH_CHIME[] PROGMEM = {
  {NOTE_C6,1},{NOTE_E6,1},{NOTE_G6,1},{REST,1},{NOTE_C6,1},{NOTE_E6,1},{NOTE_G6,2}
};
// Carol of the Bells "ding-a-ling" motif (M. Leontovych, 1914) used inside the alarm:
// Bb-A-Bb-G, played twice per alarm cycle (frequency, ms).
const int CAROL_MOTIF[4][2] = {{NOTE_AS5,200},{NOTE_A5,100},{NOTE_AS5,100},{NOTE_G5,200}};

enum State { CALIBRATING, WAIT_COOKIE, ARMED, ALARM, SANTA_OK };
State state = CALIBRATING;
unsigned long stateStart = 0, lastFlash = 0, levelSince = 0;
long ambientSum = 0; int ambientSamples = 0;
int roomLight = 0, coverMargin = COVER_MARGIN_MAX;
bool lastCovered = false, flashPhase = false;
unsigned int grinchCount = 0;

TunePlayer music(PIN_BUZZER);
int alarmLastF = -1;            // last alarm pitch, so tone() is only called on changes

void leds(bool r, bool b, bool g) {
  digitalWrite(PIN_LED_RED, r); digitalWrite(PIN_LED_BLUE, b); digitalWrite(PIN_LED_ARMED, g);
}

void enterState(State s) {
  state = s; stateStart = millis();
  switch (s) {
    case CALIBRATING:  Serial.println(F("Calibrating room light - keep the sensor uncovered...")); break;
    case WAIT_COOKIE:  leds(0, 0, 0); music.stop();
                       Serial.println(F("Place Santa's cookie on the sensor.")); break;
    case ARMED:        leds(0, 0, 1); music.play(SLEIGH_CHIME, SONG_LEN(SLEIGH_CHIME), 45);   // sleigh-bell "armed" chime
                       Serial.println(F("ARMED. Cookie is protected.")); break;
    case ALARM:        music.stop(); alarmLastF = -1; grinchCount++;
                       Serial.print(F("HO HO NO! COOKIE THIEF! Grinches caught: "));
                       Serial.println(grinchCount); break;
    case SANTA_OK:     leds(0, 0, 0); music.play(WE_WISH, SONG_LEN(WE_WISH), 55);   // We Wish You a Merry Christmas
                       Serial.println(F("Welcome Santa! Enjoy your cookie.")); break;
  }
}

// Debounced "is the cookie on the sensor?" (dark = covered). Uses hysteresis-free
// time debounce: the level must stay the same for STABLE_MS before it counts.
bool cookieCovered() {
  // "Covered" = the reading has moved away from the room level in EITHER direction, so it works with
  // a plain LDR + 10k (darker = lower) AND with LDR sensor modules (darker = higher on AO).
  bool raw = abs(analogRead(PIN_LDR) - roomLight) > coverMargin;
  if (raw != lastCovered) {
    if (levelSince == 0) levelSince = millis();
    if (millis() - levelSince >= STABLE_MS) { lastCovered = raw; levelSince = 0; }
  } else levelSince = 0;
  return lastCovered;
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BTN_SANTA, INPUT_PULLUP);
  pinMode(PIN_LED_RED, OUTPUT); pinMode(PIN_LED_BLUE, OUTPUT); pinMode(PIN_LED_ARMED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  enterState(CALIBRATING);
}

void loop() {
  unsigned long now = millis();
  music.update();
  bool santaHeld = digitalRead(PIN_BTN_SANTA) == LOW;

  switch (state) {
    case CALIBRATING:
      ambientSum += analogRead(PIN_LDR); ambientSamples++;
      digitalWrite(PIN_LED_ARMED, (now / 100) % 2);           // fast blink while calibrating
      if (now - stateStart >= CALIBRATE_MS) {
        roomLight = ambientSum / ambientSamples;
        // Margin: 120 counts, or less if the room reading sits near either end of the 0-1023 range
        // (very dark or very bright rooms), but never below 30.
        coverMargin = min(roomLight, 1023 - roomLight) / 2;
        coverMargin = constrain(coverMargin, 30, COVER_MARGIN_MAX);
        lastCovered = false;
        Serial.print(F("Room light = ")); Serial.print(roomLight);
        Serial.print(F(", cookie detected when reading moves more than ")); Serial.println(coverMargin);
        enterState(WAIT_COOKIE);
      }
      break;

    case WAIT_COOKIE:
      digitalWrite(PIN_LED_ARMED, (now / 500) % 2);           // slow blink: "give me a cookie"
      if (cookieCovered()) enterState(ARMED);
      break;

    case ARMED:
      if (!cookieCovered()) enterState(santaHeld ? SANTA_OK : ALARM);
      break;

    case ALARM: {
      // Police lights: alternate red/blue every 120 ms.
      if (now - lastFlash >= 120) { lastFlash = now; flashPhase = !flashPhase; leds(flashPhase, !flashPhase, 0); }
      // Sound: 2 police-siren sweeps (1.6 s), then the Carol of the Bells motif twice (1.2 s), repeat.
      unsigned long p = (now - stateStart) % 2800;
      int f;
      if (p < 1600) {                                   // siren 600 -> 1500 -> 600 Hz every 800 ms
        unsigned long q = p % 800;
        f = q < 400 ? 600 + q * 9 / 4 : 1500 - (q - 400) * 9 / 4;
      } else {                                          // "ding-a-ling" Bb-A-Bb-G, twice
        unsigned long q = (p - 1600) % 600, t = 0;
        uint8_t i = 0;
        while (i < 3 && q >= t + CAROL_MOTIF[i][1]) { t += CAROL_MOTIF[i][1]; i++; }
        f = (q - t < (unsigned long)CAROL_MOTIF[i][1] - 25) ? CAROL_MOTIF[i][0] : 0;  // short gap between notes
      }
      if (f != alarmLastF) { if (f) tone(PIN_BUZZER, f); else noTone(PIN_BUZZER); alarmLastF = f; }
      // Stop once the cookie is back AND the minimum alarm time has passed,
      // or immediately if Santa presses his button (silence switch).
      bool back = cookieCovered();
      if ((back && now - stateStart >= ALARM_MIN_MS) || santaHeld) {
        noTone(PIN_BUZZER);
        enterState(back ? ARMED : WAIT_COOKIE);
      }
      break;
    }

    case SANTA_OK:
    {
      bool back = cookieCovered();                 // keep reading the sensor during the song
      if (!music.playing()) {                      // once the song is over:
        if (back) enterState(ARMED);               //   cookie already returned -> re-arm
        else if (now - stateStart > 3000) enterState(WAIT_COOKIE);
      }
    }
      break;
  }
}
