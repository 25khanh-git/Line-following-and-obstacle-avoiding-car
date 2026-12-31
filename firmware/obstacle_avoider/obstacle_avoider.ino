// Obstacle avoidance only (no line needed)
//
// Drives forward, slows down near obstacles, then stops, scans left and right
// and turns to the freer side. Makes a U-turn when both sides are blocked.
//
// L298N : IN1 26, IN2 27 (left) | IN3 14, IN4 33 (right) | ENA 25, ENB 4
//         GPIO 25/4 stay HIGH; speed is PWM on IN1..IN4.
// HC-SR04: TRIG 5, ECHO 18 (through a 1k/2k divider), VCC 5V
// SG90   : GPIO 13 (software pulses, no library needed)
// Serial log: 115200 baud

#define ENA 25
#define IN1 26
#define IN2 27
#define ENB 4
#define IN3 14
#define IN4 33
#define TRIG 5
#define ECHO 18
#define SERVO_PIN 13
#define USE_SERVO true

int SPEED       = 140;  // top speed on a clear path (0..255)
int START_SPD   = 110;  // speed right after starting or turning
int CREEP_MS    = 1000;  // stay at START_SPD this long after a turn
int RAMP_MS     = 1500;  // then ramp up to SPEED over this time
int TRIM        = 0;  // drifts left: increase; drifts right: go negative
int MIN_PWM     = 110;  // the TT motors stall below this
int STOP_CM     = 22;  // start avoiding below this distance
int SLOW_CM     = 45;  // start slowing down below this distance
int PIVOT_L     = 255;  // left wheel power while pivoting
int PIVOT_R     = 220;  // right wheel power while pivoting
int TURN90_MS   = 450;  // duration of a ~90 degree turn
int BACK_MS     = 200;  // reverse time before turning
int SERVO_FRONT = 90, SERVO_LEFT = 160, SERVO_RIGHT = 20;
int SWEEP_DEG   = 0;  // optional: sweep the sensor +/- this angle while driving (0 = off)
int SWEEP_MS    = 150;  // time between sweep steps
int SIDE_STOP_CM = 16;  // stop distance while the sensor is angled

int curL = 0, curR = 0;
int curSpeed = 0;
int hits = 0, noEcho = 0;
float lastValid = 999;
unsigned long servoMoved = 0;
unsigned long goTime = 0;
int servoAngle = 90;

void motor(int a, int b, int spd) {
  spd = constrain(spd, -255, 255);
  if (spd != 0 && abs(spd) < MIN_PWM) spd = spd > 0 ? MIN_PWM : -MIN_PWM;
  analogWrite(a, spd > 0 ? spd : 0);
  analogWrite(b, spd < 0 ? -spd : 0);
}
void drive(int left, int right) {
  curL = left; curR = right;
  motor(IN1, IN2, left); motor(IN3, IN4, right);
}
void stopCar() { drive(0, 0); }

void servoWrite(int angle) {
#if USE_SERVO
  angle = constrain(angle, 0, 180);
  int us = map(angle, 0, 180, 500, 2400);
  int pulses = 10 + abs(angle - servoAngle) / 6;
  for (int i = 0; i < pulses; i++) {
    digitalWrite(SERVO_PIN, HIGH); delayMicroseconds(us);
    digitalWrite(SERVO_PIN, LOW);  delay(20 - us / 1000);
  }
  servoAngle = angle;
#endif
}

// Single pulse that holds the current angle while driving
void servoRefresh() {
#if USE_SERVO
  int us = map(servoAngle, 0, 180, 500, 2400);
  digitalWrite(SERVO_PIN, HIGH); delayMicroseconds(us);
  digitalWrite(SERVO_PIN, LOW);
#endif
}

float readCm() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, 25000);
  return us == 0 ? 999 : us / 58.0;
}
float lookAt(int angle) {
  servoWrite(angle);
  float a = readCm(); delay(30);
  float b = readCm();
  return min(a, b);
}

// Pivot in place. dir: -1 left, +1 right
void spin(int dir, int ms) {
  drive(dir < 0 ? -PIVOT_L : PIVOT_L, dir < 0 ? PIVOT_R : -PIVOT_R);
  delay(ms);
  stopCar(); delay(40);
}

// Forward distance while stationary
float frontCm() {
  servoWrite(SERVO_FRONT);
  float a = readCm(); delay(30);
  float b = readCm();
  return min(a, b);
}

// Back up, scan, turn; re-check the front after each turn (up to four tries)
void avoidObstacle() {
  stopCar(); delay(60);
  drive(-START_SPD, -START_SPD); delay(BACK_MS);
  stopCar(); delay(40);

  for (int tries = 0; tries < 4; tries++) {
#if USE_SERVO
    float left  = lookAt(SERVO_LEFT);
    float right = lookAt(SERVO_RIGHT);
    Serial.printf("Obstacle! left=%.0f cm  right=%.0f cm -> ", left, right);
    if (left < STOP_CM && right < STOP_CM) { Serial.println("U-TURN"); spin(+1, TURN90_MS * 2); }
    else if (left > right)                 { Serial.println("LEFT");  spin(-1, TURN90_MS); }
    else                                   { Serial.println("RIGHT");  spin(+1, TURN90_MS); }
#else
    Serial.println("Obstacle! -> RIGHT");
    spin(+1, TURN90_MS);
#endif
    float cm = frontCm();
    Serial.printf("Front after turn: %.0f cm\n", cm);
    if (cm >= STOP_CM) { curSpeed = START_SPD; goTime = millis(); hits = 0; noEcho = 0; lastValid = 999; servoMoved = millis(); return; }
  }
  Serial.println("Still blocked -> backing up and U-TURN");
  drive(-START_SPD, -START_SPD); delay(BACK_MS * 2);
  stopCar(); delay(40);
  spin(+1, TURN90_MS * 2);
  servoWrite(SERVO_FRONT);
  curSpeed = START_SPD;
  goTime = millis();
  hits = 0; noEcho = 0; lastValid = 999; servoMoved = millis();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  int rr = esp_reset_reason();
  Serial.printf("\nReset reason = %d %s\n", rr,
                rr == ESP_RST_BROWNOUT ? "(BROWNOUT: weak battery, or servo + motors pulling the supply down)" :
                rr == ESP_RST_POWERON  ? "(power on)" : "");
  int outs[] = {IN1, IN2, IN3, IN4};
  for (int p : outs) pinMode(p, OUTPUT);
  pinMode(ENA, OUTPUT); digitalWrite(ENA, HIGH);
  pinMode(ENB, OUTPUT); digitalWrite(ENB, HIGH);
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  stopCar();
#if USE_SERVO
  pinMode(SERVO_PIN, OUTPUT);
  Serial.println("Servo: LEFT -> RIGHT -> CENTER");
  servoWrite(SERVO_LEFT); servoWrite(SERVO_RIGHT); servoWrite(SERVO_FRONT);
#endif
  Serial.println("\nObstacle avoider starting in 3 seconds...");
  delay(3000);
  curSpeed = START_SPD;
  goTime = millis();
}

void loop() {
  static unsigned long lastSweep = 0;
  static int sweepIdx = 0;
#if USE_SERVO
  if (SWEEP_DEG > 0 && millis() - lastSweep > (unsigned long)SWEEP_MS) {
    lastSweep = millis();
    const int pat[4] = {0, 1, 0, -1};
    sweepIdx = (sweepIdx + 1) % 4;
    servoAngle = SERVO_FRONT + pat[sweepIdx] * SWEEP_DEG;
    servoMoved = millis();
  }
#endif
  servoRefresh();
  int stopNow = (servoAngle == SERVO_FRONT) ? STOP_CM : SIDE_STOP_CM;

  float raw = readCm();
  noEcho = (raw >= 999) ? noEcho + 1 : 0;
  if (raw < 999) lastValid = raw;
  // Bridge a few missed echoes with the last valid distance
  float cm = (raw < 999) ? raw : (noEcho < 5 ? lastValid : 999);
  bool settled = millis() - servoMoved > 100;
  // Only count real echoes taken while the servo is still
  if (raw < 999 && settled) hits = (raw < stopNow) ? hits + 1 : 0;

  // No echo for a while: open space or a faulty sensor, so drive slowly
  bool unsure = noEcho > 30;
  if (unsure) {
    static unsigned long lastWarn = 0;
    if (millis() - lastWarn > 2000) {
      lastWarn = millis();
      Serial.println("Warning: no HC-SR04 echo (open space, or check TRIG 5 / ECHO 18) -> driving slowly");
    }
  }

  if (hits >= 2) {
    Serial.printf(">> Avoiding obstacle: %.0f cm at angle %d\n", raw, servoAngle);
    hits = 0;
    avoidObstacle();
    return;
  }

  // Target speed drops with distance; the cap ramps up over time after a turn
  int target = SPEED;
  if (cm < SLOW_CM)
    target = map((long)cm, STOP_CM, SLOW_CM, START_SPD, SPEED);
  target = constrain(target, START_SPD, SPEED);
  if (unsure) target = START_SPD;
  unsigned long t = millis() - goTime;
  int cap = START_SPD;
  if (t > (unsigned long)CREEP_MS)
    cap = START_SPD + (long)(SPEED - START_SPD) * min((unsigned long)RAMP_MS, t - CREEP_MS) / RAMP_MS;
  curSpeed = min(target, cap);
  drive(curSpeed + TRIM, curSpeed - TRIM);

  static unsigned long lastLog = 0;
  if (millis() - lastLog > 300) {
    lastLog = millis();
    Serial.printf("Distance: %.0f cm | left %d  right %d\n", cm, curL, curR);
  }
  delay(30);
}
