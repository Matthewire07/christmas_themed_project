/*
  JINGLE SPIN - THE DANCING CHRISTMAS TREE CAROUSEL
  -------------------------------------------------
  A small paper/3D-printed tree (or a carousel of ornaments) sits on a 28BYJ-48
  stepper motor. Visitors press the big button to start the show:
     - the tree spins,
     - 4 coloured LEDs chase around the base in step with the rotation,
     - a Christmas playlist plays on the buzzer: Jingle Bells, We Wish You a
       Merry Christmas, Deck the Halls, O Christmas Tree (then repeats).
  The "magic crank" (potentiometer) controls the show live:
     - centre      = tree pauses (music pauses too)
     - turn right  = spin clockwise, faster the further you turn
     - turn left   = spin anticlockwise
     - the music TEMPO follows the spin speed - crank it for chipmunk carols!
  Press the button again to stop. The show also auto-stops after 60 s.

  Board: Arduino Uno. Motor: 28BYJ-48 5 V stepper + ULN2003 driver board.
  No libraries: the half-step sequence is driven directly (non-blocking, micros()).
*/

// ---------------- Pin definitions ----------------
const uint8_t PIN_BUTTON = 2;                       // Start/stop button -> GND (internal pull-up)
const uint8_t PIN_BUZZER = 3;                       // Passive buzzer via 100 ohm
const uint8_t PIN_POT    = A0;                      // Potentiometer wiper ("magic crank")
const uint8_t LED_PINS[4]   = {4, 5, 6, 7};         // Red, Green, Yellow, Blue LEDs via 220 ohm
const uint8_t COIL_PINS[4]  = {8, 9, 10, 11};       // ULN2003 IN1, IN2, IN3, IN4

// ---------------- Tuning ----------------
const unsigned long SLOWEST_STEP_US = 6000;   // half-step interval at the slow end
const unsigned long FASTEST_STEP_US = 1200;   // ~12 rpm, safe max for a 28BYJ-48 in half-step
const int DEAD_ZONE = 60;                     // pot counts around centre that mean "pause"
const unsigned long SHOW_TIMEOUT_MS = 60000;
const unsigned long DEBOUNCE_MS = 10;   // short enough for quick clicks in simulators, still filters real switch bounce
const int STEPS_PER_LED = 128;                // chase LED advances every 128 half-steps

// Half-step sequence for 28BYJ-48 (IN1..IN4)
const uint8_t HALF_STEP[8][4] = {
  {1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}
};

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

// ---------------- Christmas playlist ----------------
// Jingle Bells - full chorus (J. Pierpont, 1857, public domain)
const Note JINGLE_BELLS[] PROGMEM = {
  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},
  {NOTE_E5,4},{NOTE_G5,4},{NOTE_C5,6},{NOTE_D5,2},  {NOTE_E5,16},
  {NOTE_F5,4},{NOTE_F5,4},{NOTE_F5,6},{NOTE_F5,2},  {NOTE_F5,4},{NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,2},{NOTE_E5,2},
  {NOTE_E5,4},{NOTE_D5,4},{NOTE_D5,4},{NOTE_E5,4},  {NOTE_D5,8},{NOTE_G5,8},
  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,8},
  {NOTE_E5,4},{NOTE_G5,4},{NOTE_C5,6},{NOTE_D5,2},  {NOTE_E5,16},
  {NOTE_F5,4},{NOTE_F5,4},{NOTE_F5,6},{NOTE_F5,2},  {NOTE_F5,4},{NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,2},{NOTE_E5,2},
  {NOTE_G5,4},{NOTE_G5,4},{NOTE_F5,4},{NOTE_D5,4},  {NOTE_C5,16}
};
// We Wish You a Merry Christmas (traditional English carol)
const Note WE_WISH[] PROGMEM = {
  {NOTE_D5,4},
  {NOTE_G5,4},{NOTE_G5,2},{NOTE_A5,2},{NOTE_G5,2},{NOTE_FS5,2},  {NOTE_E5,4},{NOTE_E5,4},{NOTE_E5,4},
  {NOTE_A5,4},{NOTE_A5,2},{NOTE_B5,2},{NOTE_A5,2},{NOTE_G5,2},   {NOTE_FS5,4},{NOTE_D5,4},{NOTE_D5,4},
  {NOTE_B5,4},{NOTE_B5,2},{NOTE_C6,2},{NOTE_B5,2},{NOTE_A5,2},   {NOTE_G5,4},{NOTE_E5,4},{NOTE_D5,2},{NOTE_D5,2},
  {NOTE_E5,4},{NOTE_A5,4},{NOTE_FS5,4},  {NOTE_G5,12}
};
// Deck the Halls - two lines (traditional Welsh carol)
const Note DECK_HALLS[] PROGMEM = {
  {NOTE_G5,6},{NOTE_F5,2},{NOTE_E5,4},{NOTE_D5,4},  {NOTE_C5,4},{NOTE_D5,4},{NOTE_E5,4},{NOTE_C5,4},
  {NOTE_D5,2},{NOTE_E5,2},{NOTE_F5,2},{NOTE_D5,2},{NOTE_E5,6},{NOTE_D5,2},  {NOTE_C5,4},{NOTE_B4,4},{NOTE_C5,8},
  {NOTE_G5,6},{NOTE_F5,2},{NOTE_E5,4},{NOTE_D5,4},  {NOTE_C5,4},{NOTE_D5,4},{NOTE_E5,4},{NOTE_C5,4},
  {NOTE_D5,2},{NOTE_E5,2},{NOTE_F5,2},{NOTE_D5,2},{NOTE_E5,6},{NOTE_D5,2},  {NOTE_C5,4},{NOTE_B4,4},{NOTE_C5,8}
};
// O Christmas Tree (O Tannenbaum, traditional German)
const Note O_CHRISTMAS_TREE[] PROGMEM = {
  {NOTE_D5,4},
  {NOTE_G5,3},{NOTE_G5,1},{NOTE_G5,6},{NOTE_A5,2},  {NOTE_B5,3},{NOTE_B5,1},{NOTE_B5,6},{NOTE_B5,2},
  {NOTE_A5,2},{NOTE_B5,2},{NOTE_C6,4},{NOTE_FS5,4},  {NOTE_A5,4},{NOTE_G5,4},{NOTE_D5,4},
  {NOTE_G5,3},{NOTE_G5,1},{NOTE_G5,6},{NOTE_A5,2},  {NOTE_B5,3},{NOTE_B5,1},{NOTE_B5,6},{NOTE_B5,2},
  {NOTE_A5,2},{NOTE_B5,2},{NOTE_C6,4},{NOTE_FS5,4},  {NOTE_A5,4},{NOTE_G5,8}
};

struct Track { const Note *notes; uint8_t count; const char *name; };
const Track PLAYLIST[] = {
  {JINGLE_BELLS,     SONG_LEN(JINGLE_BELLS),     "Jingle Bells"},
  {WE_WISH,          SONG_LEN(WE_WISH),          "We Wish You a Merry Christmas"},
  {DECK_HALLS,       SONG_LEN(DECK_HALLS),       "Deck the Halls"},
  {O_CHRISTMAS_TREE, SONG_LEN(O_CHRISTMAS_TREE), "O Christmas Tree"},
};
const uint8_t PLAYLIST_LEN = sizeof(PLAYLIST) / sizeof(PLAYLIST[0]);

// ---------------- State ----------------
bool showOn = false;
unsigned long showStart = 0;
int stepIndex = 0;              // 0..7 position in HALF_STEP
long stepCount = 0;             // total steps taken (signed, for LED chase)
unsigned long lastStepUs = 0;
int direction = 0;              // -1, 0, +1
unsigned long stepIntervalUs = SLOWEST_STEP_US;

TunePlayer music(PIN_BUZZER);
uint8_t track = 0;              // current song in PLAYLIST

bool btnStable = false, btnLastRaw = false; unsigned long btnChanged = 0;

// ---------------- Helpers ----------------
void writeCoils(int idx) {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(COIL_PINS[i], HALF_STEP[idx][i]);
}
void releaseCoils() {                        // de-energise motor when idle (no heat, saves power)
  for (uint8_t i = 0; i < 4; i++) digitalWrite(COIL_PINS[i], LOW);
}
void setChaseLed(int which) {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(LED_PINS[i], i == which ? HIGH : LOW);
}

bool buttonPressed() {                       // returns true once per press (debounced)
  bool raw = digitalRead(PIN_BUTTON) == LOW;
  if (raw != btnLastRaw) { btnLastRaw = raw; btnChanged = millis(); }
  if (millis() - btnChanged >= DEBOUNCE_MS && raw != btnStable) {
    btnStable = raw;
    return raw;
  }
  return false;
}

// Read the crank: sets direction and step speed.
void readCrank() {
  int offset = analogRead(PIN_POT) - 512;
  if (abs(offset) < DEAD_ZONE) { direction = 0; return; }
  direction = offset > 0 ? 1 : -1;
  long amount = constrain(abs(offset) - DEAD_ZONE, 0, 511 - DEAD_ZONE);
  stepIntervalUs = map(amount, 0, 511 - DEAD_ZONE, SLOWEST_STEP_US, FASTEST_STEP_US);
}

// Music tempo scales with motor speed: a quarter note lasts 300 ms at the slowest
// crank setting and 140 ms at full speed (returned here per 16th note: 75 -> 35 ms).
uint16_t sixteenthMs() {
  return map(stepIntervalUs, SLOWEST_STEP_US, FASTEST_STEP_US, 75, 35);
}

void playTrack(uint8_t t) {
  track = t % PLAYLIST_LEN;
  music.play(PLAYLIST[track].notes, PLAYLIST[track].count, sixteenthMs());
  Serial.print(F("Now playing: ")); Serial.println(PLAYLIST[track].name);
}

void startShow() {
  showOn = true; showStart = millis();
  playTrack(track);                          // continues the playlist where the last show stopped
  music.pause();                             // waits until the crank is turned
  Serial.println(F("Show ON - turn the magic crank!"));
}
void stopShow() {
  showOn = false; music.stop(); releaseCoils(); setChaseLed(-1);
  track = (track + 1) % PLAYLIST_LEN;        // next show starts with the next carol
  Serial.println(F("Show OFF. Press the button for more Christmas magic."));
}

void updateMusic() {
  if (direction == 0) { music.pause(); return; }   // crank centred -> music pauses mid-note
  music.setTempo(sixteenthMs());                   // tempo follows the spin speed
  music.resume();
  music.update();
  if (!music.playing()) playTrack(track + 1);      // song finished -> next carol
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  for (uint8_t i = 0; i < 4; i++) { pinMode(LED_PINS[i], OUTPUT); pinMode(COIL_PINS[i], OUTPUT); }
  releaseCoils();
  Serial.println(F("Jingle Spin ready. Press the button for some Christmas magic!"));
}

void loop() {
  if (buttonPressed()) { if (showOn) stopShow(); else startShow(); }
  if (!showOn) {
    // Idle attract mode: gentle slow chase so visitors notice it.
    setChaseLed((millis() / 400) % 4);
    return;
  }
  if (millis() - showStart >= SHOW_TIMEOUT_MS) { stopShow(); return; }

  readCrank();
  updateMusic();

  if (direction == 0) {                      // paused: hold LEDs, release motor
    releaseCoils();
    return;
  }
  unsigned long nowUs = micros();
  if (nowUs - lastStepUs >= stepIntervalUs) {
    lastStepUs = nowUs;
    stepIndex = (stepIndex + direction + 8) % 8;
    stepCount += direction;
    writeCoils(stepIndex);
    // LED chase follows the motor: direction and speed match the tree.
    long wrapped = ((stepCount % (4L * STEPS_PER_LED)) + 4L * STEPS_PER_LED) % (4L * STEPS_PER_LED);
    setChaseLed((int)(wrapped / STEPS_PER_LED));
  }
}
