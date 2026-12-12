/*
  JINGLE SPIN - THE DANCING CHRISTMAS TREE CAROUSEL
  -------------------------------------------------
  A small paper/3D-printed tree (or a carousel of ornaments) sits on a 28BYJ-48
  stepper motor. Visitors press the big button to start the show:
     - the tree spins,
     - 4 coloured LEDs chase around the base in step with the rotation,
     - Jingle Bells plays on the buzzer.
  The "magic crank" (potentiometer) controls the show live:
     - centre      = tree pauses (music pauses too)
     - turn right  = spin clockwise, faster the further you turn
     - turn left   = spin anticlockwise
     - the music TEMPO follows the spin speed - crank it for chipmunk Jingle Bells!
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
const unsigned long DEBOUNCE_MS = 30;
const int STEPS_PER_LED = 128;                // chase LED advances every 128 half-steps

// Half-step sequence for 28BYJ-48 (IN1..IN4)
const uint8_t HALF_STEP[8][4] = {
  {1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}
};

// Jingle Bells chorus: {frequency Hz, beats*4} (4 = one beat). 0 Hz = rest.
const int SONG[][2] = {
  {659,2},{659,2},{659,4},{659,2},{659,2},{659,4},
  {659,2},{784,2},{523,3},{587,1},{659,8},
  {698,2},{698,2},{698,3},{698,1},{698,2},{659,2},{659,2},{659,1},{659,1},
  {659,2},{587,2},{587,2},{659,2},{587,4},{784,4},
  {659,2},{659,2},{659,4},{659,2},{659,2},{659,4},
  {659,2},{784,2},{523,3},{587,1},{659,8},
  {698,2},{698,2},{698,3},{698,1},{698,2},{659,2},{659,2},{659,1},{659,1},
  {784,2},{784,2},{698,2},{587,2},{523,8},{0,4}
};
const uint8_t SONG_LEN = sizeof(SONG) / sizeof(SONG[0]);

// ---------------- State ----------------
bool showOn = false;
unsigned long showStart = 0;
int stepIndex = 0;              // 0..7 position in HALF_STEP
long stepCount = 0;             // total steps taken (signed, for LED chase)
unsigned long lastStepUs = 0;
int direction = 0;              // -1, 0, +1
unsigned long stepIntervalUs = SLOWEST_STEP_US;

uint8_t noteIdx = 0; unsigned long noteStart = 0; unsigned long noteLenMs = 0; bool notePlaying = false;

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

// Music tempo scales with motor speed: 1 beat = 600 ms at slowest, 220 ms at fastest.
unsigned long beatMs() {
  return map(stepIntervalUs, SLOWEST_STEP_US, FASTEST_STEP_US, 600, 220);
}

void startShow() {
  showOn = true; showStart = millis(); noteIdx = 0; notePlaying = false;
  tone(PIN_BUZZER, 1047, 100);
  Serial.println(F("Show ON - turn the magic crank!"));
}
void stopShow() {
  showOn = false; noTone(PIN_BUZZER); releaseCoils(); setChaseLed(-1);
  Serial.println(F("Show OFF. Press the button for more Christmas magic."));
}

void updateMusic() {
  if (direction == 0) {                      // paused crank -> music pauses on current note
    if (notePlaying) { noTone(PIN_BUZZER); notePlaying = false; }
    return;
  }
  unsigned long now = millis();
  if (!notePlaying || now - noteStart >= noteLenMs) {
    if (notePlaying) noteIdx = (noteIdx + 1) % SONG_LEN;
    noteStart = now;
    noteLenMs = beatMs() * SONG[noteIdx][1] / 4;
    // Play 90 % of the note length so repeated notes are distinct.
    if (SONG[noteIdx][0]) tone(PIN_BUZZER, SONG[noteIdx][0], noteLenMs * 9 / 10);
    notePlaying = true;
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  for (uint8_t i = 0; i < 4; i++) { pinMode(LED_PINS[i], OUTPUT); pinMode(COIL_PINS[i], OUTPUT); }
  stopShow();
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
