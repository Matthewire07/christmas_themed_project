/*
  GRINCH COOKIE-JAR ALARM  ("Ho Ho NO!")
  --------------------------------------
  Santa's cookie sits on top of a light sensor (LDR). While the cookie covers it,
  the sensor is dark and the alarm is ARMED (green LED glows).
  If a cookie thief lifts the cookie, light hits the LDR and:
     - red/blue LEDs flash like a police car,
     - a wailing siren plays,
     - the "Grinches caught" counter goes up (Serial Monitor).
  The real Santa knows the secret: hold the hidden SANTA button while taking the
  cookie and you get a cheerful jingle instead of the alarm.
  Put the cookie back -> alarm re-arms automatically.

  Self-calibrating: at power-up it measures the room light (place the cookie AFTER
  the green LED starts blinking), so it works in any room.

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
const int COVER_MARGIN            = 120;   // ADC counts darker than room = "cookie present"

// ---------------- Jingle for Santa ----------------
const int JINGLE[][2] = {
  {784,120},{659,120},{587,120},{523,300},{0,60},{523,120},{587,120},{659,120},{784,400}
};

enum State { CALIBRATING, WAIT_COOKIE, ARMED, ALARM, SANTA_OK };
State state = CALIBRATING;
unsigned long stateStart = 0, lastFlash = 0, levelSince = 0;
long ambientSum = 0; int ambientSamples = 0;
int roomLight = 0, threshold = 0;
bool lastCovered = false, flashPhase = false;
unsigned int grinchCount = 0;

const int (*tune)[2] = nullptr; uint8_t tuneLen = 0, tuneIdx = 0; unsigned long noteStart = 0;

void startTune(const int (*t)[2], uint8_t len) {
  tune = t; tuneLen = len; tuneIdx = 0; noteStart = millis();
  if (t[0][0]) tone(PIN_BUZZER, t[0][0]); else noTone(PIN_BUZZER);
}
void updateTune() {
  if (!tune) return;
  if (millis() - noteStart >= (unsigned long)tune[tuneIdx][1]) {
    if (++tuneIdx >= tuneLen) { noTone(PIN_BUZZER); tune = nullptr; return; }
    noteStart = millis();
    if (tune[tuneIdx][0]) tone(PIN_BUZZER, tune[tuneIdx][0]); else noTone(PIN_BUZZER);
  }
}

void leds(bool r, bool b, bool g) {
  digitalWrite(PIN_LED_RED, r); digitalWrite(PIN_LED_BLUE, b); digitalWrite(PIN_LED_ARMED, g);
}

void enterState(State s) {
  state = s; stateStart = millis();
  switch (s) {
    case CALIBRATING:  Serial.println(F("Calibrating room light - keep the sensor uncovered...")); break;
    case WAIT_COOKIE:  leds(0, 0, 0); noTone(PIN_BUZZER); tune = nullptr;
                       Serial.println(F("Place Santa's cookie on the sensor.")); break;
    case ARMED:        leds(0, 0, 1); noTone(PIN_BUZZER); tune = nullptr;
                       Serial.println(F("ARMED. Cookie is protected.")); break;
    case ALARM:        grinchCount++;
                       Serial.print(F("HO HO NO! COOKIE THIEF! Grinches caught: "));
                       Serial.println(grinchCount); break;
    case SANTA_OK:     leds(0, 0, 0); startTune(JINGLE, sizeof(JINGLE) / sizeof(JINGLE[0]));
                       Serial.println(F("Welcome Santa! Enjoy your cookie.")); break;
  }
}

// Debounced "is the cookie on the sensor?" (dark = covered). Uses hysteresis-free
// time debounce: the level must stay the same for STABLE_MS before it counts.
bool cookieCovered() {
  bool raw = analogRead(PIN_LDR) < threshold;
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
  updateTune();
  bool santaHeld = digitalRead(PIN_BTN_SANTA) == LOW;

  switch (state) {
    case CALIBRATING:
      ambientSum += analogRead(PIN_LDR); ambientSamples++;
      digitalWrite(PIN_LED_ARMED, (now / 100) % 2);           // fast blink while calibrating
      if (now - stateStart >= CALIBRATE_MS) {
        roomLight = ambientSum / ambientSamples;
        threshold = roomLight - COVER_MARGIN;
        if (threshold < 50) threshold = roomLight / 2;          // very dark room fallback
        lastCovered = analogRead(PIN_LDR) < threshold;
        Serial.print(F("Room light = ")); Serial.print(roomLight);
        Serial.print(F(", covered below ")); Serial.println(threshold);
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
      // Siren: frequency sweeps 600 -> 1500 -> 600 Hz every 800 ms.
      unsigned long p = (now - stateStart) % 800;
      int f = p < 400 ? 600 + p * 9 / 4 : 1500 - (p - 400) * 9 / 4;
      tone(PIN_BUZZER, f);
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
      if (!tune && cookieCovered()) enterState(ARMED);         // cookie returned
      else if (!tune && now - stateStart > 3000) enterState(WAIT_COOKIE);
      break;
  }
}
