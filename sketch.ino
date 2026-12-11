#include <Servo.h>

// ===== PIN DEFINITIONS =====
const int ENTRY_BTN_PIN  = 2;
const int EXIT_BTN_PIN   = 3;

const int EXIT_LED_PIN   = 4;
const int EXIT_SERVO_PIN = 5;
const int BUZZER_PIN     = 6;
const int GREEN_LED_PIN  = 7;
const int RED_LED_PIN    = 8;
const int ENTRY_SERVO_PIN = 9;

const int TRIG_ENTRY_PIN = 10;
const int ECHO_ENTRY_PIN = 11;
const int TRIG_EXIT_PIN  = 12;
const int ECHO_EXIT_PIN  = 13;

// ===== CONSTANTS =====
const int GATE_CLOSED_ANGLE = 0;
const int GATE_OPEN_ANGLE   = 90;
const int CAR_NEAR_CM       = 15;
const int CAR_CLEARED_CM    = 20;
const unsigned long DEBOUNCE_MS      = 50;
const unsigned long GATE_TIMEOUT_MS  = 15000;

// ===== AUTHORIZED VEHICLE BARCODES =====
const char* VALID_CODES[] = {"CAR1", "CAR2", "CAR3"};
const int VALID_CODE_COUNT = sizeof(VALID_CODES) / sizeof(VALID_CODES[0]);

// ===== GATE STATE STRUCT =====
struct GateState {
  Servo servo;
  int servoPin;
  int btnPin;
  int ledPin;
  int trigPin;
  int echoPin;
  int toneFreq;
  const char* label;

  bool requestPending;
  bool gateOpen;
  bool carPassing;
  bool lastBtnState;
  unsigned long lastDebounceMs;
  unsigned long openedAtMs;
};

GateState entryGate = {
  Servo(), ENTRY_SERVO_PIN, ENTRY_BTN_PIN, GREEN_LED_PIN,
  TRIG_ENTRY_PIN, ECHO_ENTRY_PIN, 1000, "ENTRY",
  false, false, false, HIGH, 0, 0
};

GateState exitGate = {
  Servo(), EXIT_SERVO_PIN, EXIT_BTN_PIN, EXIT_LED_PIN,
  TRIG_EXIT_PIN, ECHO_EXIT_PIN, 1200, "EXIT",
  false, false, false, HIGH, 0, 0
};

// ===== HELPER FUNCTIONS =====
void initGate(GateState& g) {
  pinMode(g.btnPin, INPUT_PULLUP);
  pinMode(g.ledPin, OUTPUT);
  pinMode(g.trigPin, OUTPUT);
  pinMode(g.echoPin, INPUT);

  digitalWrite(g.ledPin, LOW);
  digitalWrite(g.trigPin, LOW);

  g.servo.attach(g.servoPin);
  g.servo.write(GATE_CLOSED_ANGLE);
}

bool isValidCode(const String& code) {
  for (int i = 0; i < VALID_CODE_COUNT; i++) {
    if (code.equalsIgnoreCase(VALID_CODES[i])) {
      return true;
    }
  }
  return false;
}

long measureDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // 30 ms timeout (~5 m)
  if (duration == 0) {
    return 999;
  }
  return (long)(duration * 0.034 / 2.0);
}

void openGate(GateState& g) {
  Serial.print("STEP 5: Access GRANTED -> Opening ");
  Serial.print(g.label);
  Serial.println(" gate");

  g.servo.write(GATE_OPEN_ANGLE);
  g.gateOpen = true;
  g.carPassing = false;
  g.openedAtMs = millis();

  digitalWrite(g.ledPin, HIGH);
  tone(BUZZER_PIN, g.toneFreq, 400);
}

void closeGate(GateState& g, const char* reason) {
  Serial.print("STEP 7: Closing ");
  Serial.print(g.label);
  Serial.print(" gate (");
  Serial.print(reason);
  Serial.println(")");

  g.servo.write(GATE_CLOSED_ANGLE);
  digitalWrite(g.ledPin, LOW);
  g.gateOpen = false;
  g.carPassing = false;
}

void signalDenied(const char* label) {
  Serial.print("STEP 5: Access DENIED at ");
  Serial.println(label);

  digitalWrite(RED_LED_PIN, HIGH);
  tone(BUZZER_PIN, 400, 600);
  delay(800);
  digitalWrite(RED_LED_PIN, LOW);
}

void checkButton(GateState& g, GateState& other) {
  bool reading = digitalRead(g.btnPin);
  if (reading != g.lastBtnState && (millis() - g.lastDebounceMs) > DEBOUNCE_MS) {
    g.lastDebounceMs = millis();
    if (reading == LOW && !g.gateOpen) {
      g.requestPending = true;
      other.requestPending = false; // Latest button press takes priority
      Serial.print("\nSTEP 1: Vehicle detected at ");
      Serial.println(g.label);
      Serial.println("STEP 2: Scan/Enter Barcode (e.g., CAR1, CAR2, CAR3):");
    }
    g.lastBtnState = reading;
  }
}

void monitorPassing(GateState& g) {
  if (!g.gateOpen) {
    return;
  }

  long d = measureDistanceCm(g.trigPin, g.echoPin);

  if (!g.carPassing && d <= CAR_NEAR_CM) {
    g.carPassing = true;
    Serial.print("STEP 6: Vehicle passing ");
    Serial.print(g.label);
    Serial.println(" sensor...");
  } else if (g.carPassing && d >= CAR_CLEARED_CM) {
    delay(400);
    closeGate(g, "vehicle cleared");
  } else if ((millis() - g.openedAtMs) >= GATE_TIMEOUT_MS) {
    closeGate(g, "safety timeout");
  }
}

void handleBarcodeInput(const String& code) {
  Serial.print("STEP 3: Barcode received: ");
  Serial.println(code);

  if (!entryGate.requestPending && !exitGate.requestPending) {
    Serial.println("INFO: Press Entry (pin 2) or Exit (pin 3) button before scanning.");
    return;
  }

  GateState& activeGate = entryGate.requestPending ? entryGate : exitGate;
  Serial.print("STEP 4: Validating ID for ");
  Serial.print(activeGate.label);
  Serial.println("...");

  if (isValidCode(code)) {
    openGate(activeGate);
  } else {
    signalDenied(activeGate.label);
  }

  activeGate.requestPending = false;
}

// ===== ARDUINO SETUP & LOOP =====
void setup() {
  Serial.begin(9600);
  Serial.setTimeout(50);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(RED_LED_PIN, LOW);

  initGate(entryGate);
  initGate(exitGate);

  Serial.println("===== SMART ID-BASED PARKING SYSTEM =====");
  Serial.println("Press Entry (key 1 / pin 2) or Exit (pin 3) button to begin.");
}

void loop() {
  checkButton(entryGate, exitGate);
  checkButton(exitGate, entryGate);

  if (Serial.available() > 0) {
    String inputCode = Serial.readStringUntil('\n');
    inputCode.trim();
    if (inputCode.length() > 0) {
      handleBarcodeInput(inputCode);
    }
  }

  monitorPassing(entryGate);
  monitorPassing(exitGate);
}
