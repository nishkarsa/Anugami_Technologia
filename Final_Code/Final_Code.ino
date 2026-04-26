// ============================================================
// 5-Sensor Line Follower — Full Updated Code
// Sensor logic: BLACK (line) = LOW, WHITE = HIGH
// ============================================================
// ── Pin definitions ─────────────────────────────────────────
#define ENA 9
#define IN1 8
#define IN2 7
#define ENB 10
#define IN3 6
#define IN4 5
#define S1 A4   // Far left
#define S2 A3   // Mid left
#define S3 A2   // Center
#define S4 A1   // Mid right
#define S5 A0   // Far right

#define LED_PIN 11  // ← Change to your LED pin

// ── Polarity — flip to HIGH if your sensors are inverted ────
#define LINE LOW
// ── Base speeds ─────────────────────────────────────────────
#define BASE_SPEED   150
#define TURN_FAST    180
#define TURN_SLOW     80
// ── Blink timing ─────────────────────────────────────────────
#define BLINK_INTERVAL 150  // ms — lower = faster blink
// ── Last-known direction memory ─────────────────────────────
int lastTurn = 0;  // -1 = left, 0 = none, 1 = right

// ── Blink state ──────────────────────────────────────────────
unsigned long lastBlinkTime = 0;
bool ledState = false;
bool blinkActive = false;

// ============================================================
void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(S1, INPUT);
  pinMode(S2, INPUT);
  pinMode(S3, INPUT);
  pinMode(S4, INPUT);
  pinMode(S5, INPUT);
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(9600);
}

// ── Motor helpers ────────────────────────────────────────────
void setMotors(int leftSpeed, int rightSpeed,
               bool leftFwd, bool rightFwd) {
  analogWrite(ENA, abs(leftSpeed));
  analogWrite(ENB, abs(rightSpeed));
  digitalWrite(IN1, leftFwd  ? HIGH : LOW);
  digitalWrite(IN2, leftFwd  ? LOW  : HIGH);
  digitalWrite(IN3, rightFwd ? HIGH : LOW);
  digitalWrite(IN4, rightFwd ? LOW  : HIGH);
}

void forward()   { setMotors(BASE_SPEED, BASE_SPEED, true,  true);  }
void softLeft()  { setMotors(TURN_SLOW,  TURN_FAST,  false, true);  lastTurn = -1; }
void softRight() { setMotors(TURN_FAST,  TURN_SLOW,  true,  false); lastTurn =  1; }
void hardLeft()  { setMotors(TURN_SLOW,  TURN_FAST,  false, true);  lastTurn = -1; }
void hardRight() { setMotors(TURN_FAST,  TURN_SLOW,  true,  false); lastTurn =  1; }
void searchSpin() {
  if (lastTurn <= 0)
    setMotors(TURN_SLOW, TURN_FAST, false, true);
  else
    setMotors(TURN_FAST, TURN_SLOW, true,  false);
}
void stopBot() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

// ── Non-blocking LED blink handler ───────────────────────────
void handleBlink() {
  if (!blinkActive) {
    digitalWrite(LED_PIN, LOW);  // LED off when not drifting
    ledState = false;
    return;
  }
  unsigned long now = millis();
  if (now - lastBlinkTime >= BLINK_INTERVAL) {
    lastBlinkTime = now;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }
}

// ============================================================
void loop() {
  int s1 = digitalRead(S1);
  int s2 = digitalRead(S2);
  int s3 = digitalRead(S3);
  int s4 = digitalRead(S4);
  int s5 = digitalRead(S5);

  Serial.print(s1); Serial.print(" ");
  Serial.print(s2); Serial.print(" ");
  Serial.print(s3); Serial.print(" ");
  Serial.print(s4); Serial.print(" ");
  Serial.println(s5);

  // ── Priority: extreme deviation first, center last ────────
  if (s1 == LINE && s2 == LINE) {
    hardLeft();
    blinkActive = false;           // Hard turn — LED off
  }
  else if (s4 == LINE && s5 == LINE) {
    hardRight();
    blinkActive = false;           // Hard turn — LED off
  }
  else if (s1 == LINE || s2 == LINE) {
    softLeft();
    blinkActive = true;            // ← BLINK: drifting left
  }
  else if (s4 == LINE || s5 == LINE) {
    softRight();
    blinkActive = true;            // ← BLINK: drifting right
  }
  else if (s3 == LINE) {
    lastTurn = 0;
    forward();
    blinkActive = false;           // Centered — LED off
  }
  else {
    searchSpin();
    blinkActive = false;           // Searching — LED off
  }

  handleBlink();  // Always called — non-blocking
}