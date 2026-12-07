// SmartFlow - Four-Way Traffic Light Optimizer
// Board: Arduino Uno (ATmega328P)
// Four HC-SR04 sensors, four red LEDs, and four green LEDs.
// No pedestrian buttons and no yellow LEDs are used in this version.
// North/South operate as one phase; East/West operate as the other.

// -------------------- Ultrasonic sensor pins --------------------
// Sensor 1 = North, Sensor 2 = South, Sensor 3 = East, Sensor 4 = West
const byte TRIG_NORTH = 2;
const byte ECHO_NORTH = 3;
const byte TRIG_SOUTH = 4;
const byte ECHO_SOUTH = 5;
const byte TRIG_EAST  = 6;
const byte ECHO_EAST  = 7;
const byte TRIG_WEST  = 8;
const byte ECHO_WEST  = 9;

// -------------------- Traffic LED pins --------------------
// A0-A3 can also be used as digital pins on the Arduino Uno.
const byte RED_NORTH   = A0;
const byte GREEN_NORTH = A1;
const byte RED_SOUTH   = A2;
const byte GREEN_SOUTH = A3;
const byte RED_EAST    = 10;
const byte GREEN_EAST  = 11;
const byte RED_WEST    = 12;
const byte GREEN_WEST  = 13;

// -------------------- Traffic timing / detection --------------------
const int DETECT_DISTANCE_CM = 40;
const unsigned long MIN_GREEN_MS = 3000;
const unsigned long MAX_GREEN_MS = 9000;
const unsigned long BASE_GREEN_MS = 4000;
const unsigned long ALL_RED_MS = 1000;
const unsigned long SENSOR_GAP_MS = 60; // allow echoes to settle between sensors

bool nextPhaseNorthSouth = true;

// Read one HC-SR04 sensor. 999 means no valid vehicle/object detected.
long readDistanceCm(byte trigPin, byte echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 25000UL);
  delay(SENSOR_GAP_MS);

  if (duration == 0) {
    return 999;
  }

  long distanceCm = (long)(duration * 0.0343 / 2.0);
  if (distanceCm < 2 || distanceCm > 400) {
    return 999;
  }
  return distanceCm;
}

// Convert distance to a simple demand score. Closer objects receive a higher score.
int sensorDemand(long distanceCm) {
  if (distanceCm >= 2 && distanceCm <= DETECT_DISTANCE_CM) {
    return 1 + (DETECT_DISTANCE_CM - distanceCm) / 10;
  }
  return 0;
}

// Calculate the demand for a pair of opposing approaches.
int pairDemand(long distanceA, long distanceB) {
  return sensorDemand(distanceA) + sensorDemand(distanceB);
}

// Give the busier pair more green time, within safe minimum and maximum limits.
unsigned long calculateGreenTime(int activeDemand, int otherDemand) {
  long duration = (long)BASE_GREEN_MS +
                  ((long)activeDemand - (long)otherDemand) * 1000L;

  if (duration < (long)MIN_GREEN_MS) duration = MIN_GREEN_MS;
  if (duration > (long)MAX_GREEN_MS) duration = MAX_GREEN_MS;
  return (unsigned long)duration;
}

// Safe transition state: all four red LEDs ON and all green LEDs OFF.
void setAllRed() {
  digitalWrite(RED_NORTH, HIGH);
  digitalWrite(GREEN_NORTH, LOW);
  digitalWrite(RED_SOUTH, HIGH);
  digitalWrite(GREEN_SOUTH, LOW);
  digitalWrite(RED_EAST, HIGH);
  digitalWrite(GREEN_EAST, LOW);
  digitalWrite(RED_WEST, HIGH);
  digitalWrite(GREEN_WEST, LOW);
}

// Activate North/South green while East/West remain red.
void setNorthSouthGreen() {
  setAllRed();
  digitalWrite(RED_NORTH, LOW);
  digitalWrite(GREEN_NORTH, HIGH);
  digitalWrite(RED_SOUTH, LOW);
  digitalWrite(GREEN_SOUTH, HIGH);
}

// Activate East/West green while North/South remain red.
void setEastWestGreen() {
  setAllRed();
  digitalWrite(RED_EAST, LOW);
  digitalWrite(GREEN_EAST, HIGH);
  digitalWrite(RED_WEST, LOW);
  digitalWrite(GREEN_WEST, HIGH);
}

// Run one phase, then return to the all-red clearance state.
void runPhase(bool northSouthPhase, unsigned long greenTimeMs) {
  if (northSouthPhase) {
    setNorthSouthGreen();
    Serial.print(F("North/South GREEN for "));
  } else {
    setEastWestGreen();
    Serial.print(F("East/West GREEN for "));
  }

  Serial.print(greenTimeMs);
  Serial.println(F(" ms"));
  delay(greenTimeMs);

  setAllRed();
  Serial.println(F("All RED clearance interval"));
  delay(ALL_RED_MS);
}

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_NORTH, OUTPUT); pinMode(ECHO_NORTH, INPUT);
  pinMode(TRIG_SOUTH, OUTPUT); pinMode(ECHO_SOUTH, INPUT);
  pinMode(TRIG_EAST, OUTPUT);  pinMode(ECHO_EAST, INPUT);
  pinMode(TRIG_WEST, OUTPUT);  pinMode(ECHO_WEST, INPUT);

  pinMode(RED_NORTH, OUTPUT);   pinMode(GREEN_NORTH, OUTPUT);
  pinMode(RED_SOUTH, OUTPUT);   pinMode(GREEN_SOUTH, OUTPUT);
  pinMode(RED_EAST, OUTPUT);    pinMode(GREEN_EAST, OUTPUT);
  pinMode(RED_WEST, OUTPUT);    pinMode(GREEN_WEST, OUTPUT);

  setAllRed(); // Start in a safe state.
  Serial.println(F("SmartFlow four-way controller ready."));
}

void loop() {
  // Poll sensors sequentially to reduce ultrasonic cross-talk.
  long northDistance = readDistanceCm(TRIG_NORTH, ECHO_NORTH);
  long southDistance = readDistanceCm(TRIG_SOUTH, ECHO_SOUTH);
  long eastDistance  = readDistanceCm(TRIG_EAST, ECHO_EAST);
  long westDistance  = readDistanceCm(TRIG_WEST, ECHO_WEST);

  int northSouthDemand = pairDemand(northDistance, southDistance);
  int eastWestDemand = pairDemand(eastDistance, westDistance);

  Serial.print(F("N:")); Serial.print(northDistance);
  Serial.print(F(" S:")); Serial.print(southDistance);
  Serial.print(F(" E:")); Serial.print(eastDistance);
  Serial.print(F(" W:")); Serial.print(westDistance);
  Serial.print(F(" | NS demand=")); Serial.print(northSouthDemand);
  Serial.print(F(" EW demand=")); Serial.println(eastWestDemand);

  bool chooseNorthSouth;
  if (northSouthDemand > 0 && eastWestDemand > 0) {
    // If both pairs have traffic, alternate phases to prevent starvation.
    // The busier pair still receives a longer green interval below.
    chooseNorthSouth = nextPhaseNorthSouth;
    nextPhaseNorthSouth = !nextPhaseNorthSouth;
  } else if (northSouthDemand > 0) {
    chooseNorthSouth = true;
  } else if (eastWestDemand > 0) {
    chooseNorthSouth = false;
  } else {
    // If neither pair has detected traffic, alternate the default phase.
    chooseNorthSouth = nextPhaseNorthSouth;
    nextPhaseNorthSouth = !nextPhaseNorthSouth;
  }

  unsigned long greenTime;
  if (chooseNorthSouth) {
    greenTime = calculateGreenTime(northSouthDemand, eastWestDemand);
  } else {
    greenTime = calculateGreenTime(eastWestDemand, northSouthDemand);
  }

  runPhase(chooseNorthSouth, greenTime);
}
