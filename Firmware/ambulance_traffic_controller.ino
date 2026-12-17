/*
 * Arduino-Based Traffic Light Control System for Ambulance using Radio Frequency
 * Board : Arduino Mega 2560
 *
 * An ambulance carries a 433 MHz RF transmitter (HT12E encoder) with one push
 * button per lane. The receiver (HT12D decoder) sits at the junction and its
 * four data outputs D8..D11 are read on A8..A11 of the Arduino.
 *
 *   - No request  : the four signals run a normal cycle (green -> yellow -> next lane).
 *   - A button is pressed for lane N : lane N goes GREEN, every other lane goes RED.
 *   - When the transmission stops, GREEN is held a little longer so the vehicle
 *     can clear the junction, then the normal cycle resumes.
 *   - If more than one lane requests at once, the lane that asked first is served
 *     first (first come, first served).
 *
 * Pin mapping follows the project report:
 *   Signal 1 -> pins 4, 3, 2      Signal 2 -> pins 5, 6, 7
 *   Signal 3 -> pins 13, 12, 11   Signal 4 -> pins 10, 9, 8
 * Each group is listed as {RED, YELLOW, GREEN}.
 */

const uint8_t NUM_LANES = 4;

// {RED, YELLOW, GREEN} for each signal
const uint8_t LIGHT_PINS[NUM_LANES][3] = {
  { 4,  3,  2},   // Signal 1
  { 5,  6,  7},   // Signal 2
  {13, 12, 11},   // Signal 3
  {10,  9,  8}    // Signal 4
};

// HT12D data outputs (D8..D11) -> Arduino analog pins used as digital inputs
const uint8_t RX_PINS[NUM_LANES] = {A8, A9, A10, A11};

// ---------------- Timing (milliseconds) ----------------
const uint32_t GREEN_MS       = 5000;  // normal green time per lane
const uint32_t YELLOW_MS      = 2000;  // normal yellow time
const uint32_t CLEARING_MS    = 1500;  // yellow shown to the current lane before an emergency green
const uint32_t HOLD_MS        = 3000;  // extra green after the ambulance signal stops
const uint32_t DEBOUNCE_MS    = 50;    // ignore RF noise shorter than this

enum Mode { NORMAL, CLEARING, EMERGENCY };
enum Light { L_RED, L_YELLOW, L_GREEN };

Mode     mode = NORMAL;
uint8_t  normalLane = 0;       // lane that currently owns the normal cycle
bool     normalYellow = false;
uint32_t phaseStart = 0;

int8_t   emLane = -1;          // lane being served in emergency mode
uint32_t lastSeen = 0;         // last time the emergency signal was present

bool     rawHigh[NUM_LANES];
uint32_t highStart[NUM_LANES];
bool     active[NUM_LANES];    // debounced "ambulance requesting this lane"

// ---------------- Helpers ----------------
void setLane(uint8_t lane, Light state) {
  digitalWrite(LIGHT_PINS[lane][0], state == L_RED);
  digitalWrite(LIGHT_PINS[lane][1], state == L_YELLOW);
  digitalWrite(LIGHT_PINS[lane][2], state == L_GREEN);
}

void allRed() {
  for (uint8_t i = 0; i < NUM_LANES; i++) setLane(i, L_RED);
}

void showNormal() {
  allRed();
  setLane(normalLane, normalYellow ? L_YELLOW : L_GREEN);
}

void sampleInputs() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < NUM_LANES; i++) {
    if (digitalRead(RX_PINS[i]) == HIGH) {
      if (!rawHigh[i]) { rawHigh[i] = true; highStart[i] = now; }
      active[i] = (now - highStart[i]) >= DEBOUNCE_MS;
    } else {
      rawHigh[i] = false;
      active[i] = false;
    }
  }
}

// Lane with the longest-running request, or -1 if none
int8_t firstRequest() {
  int8_t best = -1;
  for (uint8_t i = 0; i < NUM_LANES; i++) {
    if (active[i] && (best < 0 || highStart[i] < highStart[best])) best = i;
  }
  return best;
}

void enterEmergency(uint8_t lane) {
  mode = EMERGENCY;
  emLane = lane;
  allRed();
  setLane(lane, L_GREEN);
  lastSeen = millis();
  Serial.print(F("EMERGENCY: lane "));
  Serial.print(lane + 1);
  Serial.println(F(" GREEN, others RED"));
}

void startEmergency(uint8_t lane) {
  emLane = lane;
  if (normalLane == lane && !normalYellow) {
    enterEmergency(lane);            // already green, just hold it
  } else {
    allRed();                        // give the current lane a yellow first
    setLane(normalLane, L_YELLOW);
    mode = CLEARING;
    phaseStart = millis();
    Serial.print(F("Ambulance request on lane "));
    Serial.println(lane + 1);
  }
}

void updateNormal() {
  uint32_t now = millis();
  if (!normalYellow && now - phaseStart >= GREEN_MS) {
    normalYellow = true;
    phaseStart = now;
    showNormal();
  } else if (normalYellow && now - phaseStart >= YELLOW_MS) {
    normalYellow = false;
    normalLane = (normalLane + 1) % NUM_LANES;
    phaseStart = now;
    showNormal();
  }
}

// ---------------- Arduino entry points ----------------
void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < NUM_LANES; i++) {
    for (uint8_t j = 0; j < 3; j++) pinMode(LIGHT_PINS[i][j], OUTPUT);
    pinMode(RX_PINS[i], INPUT);
  }
  allRed();
  delay(1000);                       // short all-red start-up
  showNormal();
  phaseStart = millis();
  Serial.println(F("Ambulance traffic controller ready"));
}

void loop() {
  sampleInputs();

  switch (mode) {
    case NORMAL: {
      int8_t req = firstRequest();
      if (req >= 0) startEmergency(req);
      else updateNormal();
      break;
    }

    case CLEARING:
      if (millis() - phaseStart >= CLEARING_MS) enterEmergency(emLane);
      break;

    case EMERGENCY:
      if (active[emLane]) {
        lastSeen = millis();                       // ambulance still signalling
      } else if (millis() - lastSeen >= HOLD_MS) {
        int8_t other = firstRequest();
        normalLane = emLane;                       // current green lane becomes yellow next
        normalYellow = false;
        if (other >= 0) {
          startEmergency(other);                   // serve the next waiting ambulance
        } else {
          normalYellow = true;                     // wind down: yellow, then normal cycle
          phaseStart = millis();
          showNormal();
          mode = NORMAL;
          Serial.println(F("Back to normal cycle"));
        }
      }
      break;
  }
}
