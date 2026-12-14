// ============================================================
// SMARTFLOW - TWO-APPROACH TRAFFIC LIGHT OPTIMIZER
// Board: Arduino Uno
// Sensors: 2 x HC-SR04 ultrasonic distance sensors
// Signal logic: 2 Arduino control pins + 74HC04 inverter gates
//
// PIN MAP (matches the December 14 circuit screenshot):
// Sensor 1: TRIG D3, ECHO D2
// Sensor 2: TRIG D7, ECHO D6
// Side 1 signal control: D11 -> 74HC04 pin 1; pin 2 drives Side 1 RED
// Side 2 signal control: D12 -> 74HC04 pin 3; pin 4 drives Side 2 RED
// 74HC04 power: pin 14 = +5 V; pin 7 = GND
//
// LED / 74HC04 LOGIC ASSUMPTION:
// Each control pin drives its side's GREEN LED directly and also
// feeds a 74HC04 inverter. The inverted output drives that side's
// RED LED. Therefore:
//   control HIGH = GREEN on, RED off
//   control LOW  = GREEN off, RED on
// Both controls LOW therefore creates an ALL-RED interval.
// This behavior depends on the 74HC04 and LED wiring matching the
// documented arrangement. Check the actual breadboard before power.
// ============================================================

// -------------------- Pin assignments -----------------------
const byte TRIG_1 = 3;
const byte ECHO_1 = 2;

const byte TRIG_2 = 7;  // D7 in the latest circuit image (not D5)
const byte ECHO_2 = 6;

const byte SIDE_1_CONTROL_PIN = 11;
const byte SIDE_2_CONTROL_PIN = 12;

// -------------------- Timing and detection ------------------
const unsigned long NORMAL_TIME_MS = 10000UL;  // 10-second normal phase
const unsigned long CONFIRM_TIME_MS = 1500UL;  // request must persist 1.5 s
const unsigned long ALL_RED_TIME_MS = 1000UL;  // 1-second clearance interval
const unsigned long SENSOR_GAP_MS = 60UL;      // reduces ultrasonic cross-talk
const unsigned long ECHO_TIMEOUT_US = 25000UL;
const unsigned long SERIAL_LOG_INTERVAL_MS = 500UL;

const int DETECTION_DISTANCE_CM = 20;
const long NO_ECHO_DISTANCE_CM = 999;

// -------------------- Traffic states ------------------------
const byte SIDE_1 = 0;
const byte SIDE_2 = 1;

byte currentSide = SIDE_1;

// -------------------- Timing state --------------------------
unsigned long lastSwitchTime = 0;
unsigned long requestStartTime = 0;
unsigned long allRedStartTime = 0;
unsigned long lastSerialLogTime = 0;

// -------------------- Request / transition state ------------
int requestedSide = -1;
bool confirmingRequest = false;
bool allRedActive = false;

// ------------------------------------------------------------
// Configure the 74HC04-controlled signal pair.
// Both control inputs LOW should make both sides RED when the
// direct-green / inverted-red wiring described above is used.
// ------------------------------------------------------------
void setAllRed() {
  digitalWrite(SIDE_1_CONTROL_PIN, LOW);
  digitalWrite(SIDE_2_CONTROL_PIN, LOW);
}

// Turn one approach GREEN and the opposing approach RED.
void setLights(byte side) {
  if (side == SIDE_1) {
    digitalWrite(SIDE_1_CONTROL_PIN, HIGH);
    digitalWrite(SIDE_2_CONTROL_PIN, LOW);
  } else {
    digitalWrite(SIDE_1_CONTROL_PIN, LOW);
    digitalWrite(SIDE_2_CONTROL_PIN, HIGH);
  }
}

// ------------------------------------------------------------
// Trigger one HC-SR04 and convert echo travel time to centimetres.
// A timeout is represented by 999 cm so it cannot look like a car.
// ------------------------------------------------------------
long readDistanceCm(byte trigPin, byte echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  const unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);

  if (duration == 0) {
    return NO_ECHO_DISTANCE_CM;
  }

  // Speed of sound is approximately 0.0343 cm per microsecond.
  // Divide by two because the pulse travels to the object and back.
  return (long)((duration * 0.0343f) / 2.0f);
}

// Return the requested approach only when exactly one sensor sees a car.
// If both or neither detect a car, the normal timed cycle continues.
int getRequestedSide(long distance1, long distance2) {
  const bool carOnSide1 =
      (distance1 > 0 && distance1 <= DETECTION_DISTANCE_CM);
  const bool carOnSide2 =
      (distance2 > 0 && distance2 <= DETECTION_DISTANCE_CM);

  if (carOnSide1 && !carOnSide2) {
    return SIDE_1;
  }

  if (carOnSide2 && !carOnSide1) {
    return SIDE_2;
  }

  return -1;
}

// Begin a safe transition by showing ALL RED before the new green phase.
void beginSwitch(byte newSide) {
  setAllRed();

  currentSide = newSide;
  allRedActive = true;
  allRedStartTime = millis();

  confirmingRequest = false;
  requestedSide = -1;

  Serial.println(F("ALL RED - clearance interval started"));
}

// Print sensor readings and the current phase at a controlled rate.
void logStatus(long distance1, long distance2, unsigned long now) {
  if (now - lastSerialLogTime < SERIAL_LOG_INTERVAL_MS) {
    return;
  }

  lastSerialLogTime = now;

  Serial.print(F("Sensor 1: "));
  Serial.print(distance1);
  Serial.print(F(" cm | Sensor 2: "));
  Serial.print(distance2);
  Serial.print(F(" cm | State: "));

  if (allRedActive) {
    Serial.println(F("ALL RED"));
  } else {
    Serial.println(currentSide == SIDE_1 ? F("SIDE 1 GREEN") : F("SIDE 2 GREEN"));
  }
}

// ------------------------------------------------------------
// SETUP
// ------------------------------------------------------------
void setup() {
  pinMode(TRIG_1, OUTPUT);
  pinMode(ECHO_1, INPUT);
  pinMode(TRIG_2, OUTPUT);
  pinMode(ECHO_2, INPUT);

  pinMode(SIDE_1_CONTROL_PIN, OUTPUT);
  pinMode(SIDE_2_CONTROL_PIN, OUTPUT);

  Serial.begin(9600);

  // Start safely with both approaches RED, then begin Side 1.
  setAllRed();
  delay(ALL_RED_TIME_MS);
  setLights(SIDE_1);

  lastSwitchTime = millis();
  lastSerialLogTime = lastSwitchTime;

  Serial.println(F("SMARTFLOW SYSTEM STARTED"));
  Serial.println(F("Sensor 1: TRIG D3 / ECHO D2"));
  Serial.println(F("Sensor 2: TRIG D7 / ECHO D6"));
  Serial.println(F("Side controls: D11 and D12"));
}

// ------------------------------------------------------------
// MAIN LOOP
// ------------------------------------------------------------
void loop() {
  // Read sensors one after the other, with a short quiet gap between them.
  const long distance1 = readDistanceCm(TRIG_1, ECHO_1);
  delay(SENSOR_GAP_MS);
  const long distance2 = readDistanceCm(TRIG_2, ECHO_2);

  const unsigned long now = millis();
  logStatus(distance1, distance2, now);

  // 1. Complete the all-red clearance interval before enabling green.
  if (allRedActive) {
    if (now - allRedStartTime >= ALL_RED_TIME_MS) {
      setLights(currentSide);
      allRedActive = false;
      lastSwitchTime = millis();

      Serial.println(F("Clearance complete - new green phase started"));
    }
    return;
  }

  // 2. Check whether the opposite approach is requesting green.
  const int desiredSide = getRequestedSide(distance1, distance2);

  if (desiredSide != -1 && desiredSide != currentSide) {
    // Start or restart confirmation if the requesting side changes.
    if (!confirmingRequest || requestedSide != desiredSide) {
      requestedSide = desiredSide;
      requestStartTime = now;
      confirmingRequest = true;
      Serial.println(F("Vehicle detected - confirming request"));
    }
    // Switch only after the request remains valid for 1.5 seconds.
    else if (now - requestStartTime >= CONFIRM_TIME_MS) {
      Serial.println(F("Vehicle confirmed - switching sides"));
      beginSwitch((byte)requestedSide);
      return;
    }
  } else {
    // Cancel confirmation if the detection disappears or both sides detect.
    confirmingRequest = false;
    requestedSide = -1;
  }

  // 3. Keep traffic moving even when no sensor request is confirmed.
  if (now - lastSwitchTime >= NORMAL_TIME_MS) {
    const byte nextSide = (currentSide == SIDE_1) ? SIDE_2 : SIDE_1;
    Serial.println(F("Normal 10-second timer expired - switching sides"));
    beginSwitch(nextSide);
  }
}
