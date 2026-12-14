// SmartFlow - Arduino Traffic Light Optimizer
// Author: Tyler Tran
//
// Pin mapping:
// DIST3 sensor: D2 (TRIG), D3 (ECHO)
// DIST2 sensor: D4 (TRIG), D5 (ECHO)
// DIST1 sensor: D6 (TRIG), D7 (ECHO)
// DIST4 sensor: D8 (TRIG), D9 (ECHO)
//
// D10 -> D2 RED
// D11 -> D4 GREEN directly and 74HC04 Gate 1 (1A -> 1Y) -> D3 GREEN (inverted)
// D12 -> D1 RED

// Ultrasonic sensor pins (TRIG, ECHO)
const int TRIG_S1 = 2, ECHO_S1 = 3; // DIST3
const int TRIG_S2 = 4, ECHO_S2 = 5; // DIST2
const int TRIG_S3 = 6, ECHO_S3 = 7; // DIST1
const int TRIG_S4 = 8, ECHO_S4 = 9; // DIST4

// LED control pins
const int PIN_RED_D2 = 10;          // Drives D2 RED via R3
const int PIN_GRN_D4_D3 = 11;       // D4 GREEN directly and D3 GREEN through 74HC04
const int PIN_RED_D1 = 12;          // Drives D1 RED via R4

// Traffic timing settings
const int DETECT_DIST_CM = 40;
const unsigned long MIN_GREEN_MS = 3000;
const unsigned long MAX_GREEN_MS = 9000;
const unsigned long BASE_GREEN_MS = 4000;
const unsigned long PHASE_GAP_MS = 1000;

int singleSensorDemand(long distCm) {
  if (distCm > 0 && distCm <= DETECT_DIST_CM) {
    return 1 + (DETECT_DIST_CM - distCm) / 10;
  }
  return 0;
}

long readDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 25000);
  if (duration == 0) return 999;

  return (duration * 0.0343) / 2;
}

int computePairDemand(int trigA, int echoA, int trigB, int echoB,
                      long &distA, long &distB) {
  distA = readDistanceCm(trigA, echoA);
  distB = readDistanceCm(trigB, echoB);

  int demand = 0;
  if (distA > 0 && distA <= DETECT_DIST_CM) {
    demand += singleSensorDemand(distA);
  }
  if (distB > 0 && distB <= DETECT_DIST_CM) {
    demand += singleSensorDemand(distB);
  }
  return demand;
}

unsigned long calculateGreenDuration(int activeDemand, int otherDemand) {
  int diff = activeDemand - otherDemand;
  long duration = (long)BASE_GREEN_MS + (long)diff * 1000L;

  if (duration < (long)MIN_GREEN_MS) duration = MIN_GREEN_MS;
  if (duration > (long)MAX_GREEN_MS) duration = MAX_GREEN_MS;

  return (unsigned long)duration;
}

void setStopGapState() {
  // D11 LOW turns D4 GREEN off but makes the inverted D3 GREEN output HIGH.
  digitalWrite(PIN_GRN_D4_D3, LOW);
  digitalWrite(PIN_RED_D2, HIGH);
  digitalWrite(PIN_RED_D1, HIGH);
}

void runPairA_Phase(unsigned long greenMs) {
  // Group A (DIST3 + DIST2): D4 GREEN on; D3 GREEN off.
  digitalWrite(PIN_GRN_D4_D3, HIGH);
  digitalWrite(PIN_RED_D2, LOW);
  digitalWrite(PIN_RED_D1, LOW);

  Serial.print(F("Phase: Group A (DIST3+DIST2) GREEN for "));
  Serial.print(greenMs);
  Serial.println(F(" ms"));

  delay(greenMs);
  setStopGapState();
  delay(PHASE_GAP_MS);
}

void runPairB_Phase(unsigned long greenMs) {
  // Group B (DIST1 + DIST4): D3 GREEN on through the 74HC04 inverter.
  digitalWrite(PIN_GRN_D4_D3, LOW);
  digitalWrite(PIN_RED_D2, HIGH);
  digitalWrite(PIN_RED_D1, HIGH);

  Serial.print(F("Phase: Group B (DIST1+DIST4) GREEN for "));
  Serial.print(greenMs);
  Serial.println(F(" ms"));

  delay(greenMs);
  setStopGapState();
  delay(PHASE_GAP_MS);
}

void setup() {
  Serial.begin(9600);

  int trigPins[] = {TRIG_S1, TRIG_S2, TRIG_S3, TRIG_S4};
  int echoPins[] = {ECHO_S1, ECHO_S2, ECHO_S3, ECHO_S4};

  for (int i = 0; i < 4; i++) {
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
  }

  pinMode(PIN_RED_D2, OUTPUT);
  pinMode(PIN_GRN_D4_D3, OUTPUT);
  pinMode(PIN_RED_D1, OUTPUT);

  setStopGapState();
  Serial.println(F("SmartFlow ready."));
}

void loop() {
  long d1, d2, d3, d4;

  int demandA = computePairDemand(
    TRIG_S1, ECHO_S1, TRIG_S2, ECHO_S2, d1, d2
  );
  int demandB = computePairDemand(
    TRIG_S3, ECHO_S3, TRIG_S4, ECHO_S4, d3, d4
  );

  int s3Pts = singleSensorDemand(d1); // DIST3
  int s2Pts = singleSensorDemand(d2); // DIST2
  int s1Pts = singleSensorDemand(d3); // DIST1
  int s4Pts = singleSensorDemand(d4); // DIST4

  Serial.print(F("DIST3:")); Serial.print(d1);
  Serial.print(F("cm(")); Serial.print(s3Pts); Serial.print(F(") "));
  Serial.print(F("DIST2:")); Serial.print(d2);
  Serial.print(F("cm(")); Serial.print(s2Pts); Serial.print(F(") "));
  Serial.print(F("DIST1:")); Serial.print(d3);
  Serial.print(F("cm(")); Serial.print(s1Pts); Serial.print(F(") "));
  Serial.print(F("DIST4:")); Serial.print(d4);
  Serial.print(F("cm(")); Serial.print(s4Pts); Serial.print(F(") | "));

  Serial.print(F("Demand A=")); Serial.print(demandA);
  Serial.print(F(" B=")); Serial.print(demandB);

  if (demandA >= demandB) {
    unsigned long greenTime = calculateGreenDuration(demandA, demandB);
    Serial.print(F(" -> Winner: A ("));
    Serial.print(greenTime);
    Serial.println(F("ms)"));
    runPairA_Phase(greenTime);
  } else {
    unsigned long greenTime = calculateGreenDuration(demandB, demandA);
    Serial.print(F(" -> Winner: B ("));
    Serial.print(greenTime);
    Serial.println(F("ms)"));
    runPairB_Phase(greenTime);
  }
}
