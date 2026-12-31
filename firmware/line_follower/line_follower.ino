// Line following only (no ultrasonic sensor or servo needed)
//
// L298N : IN1 26, IN2 27 (left) | IN3 14, IN4 33 (right) | ENA 25, ENB 4
//         GPIO 25/4 stay HIGH; speed is PWM on IN1..IN4.
// TCRT5000 D0: left 32, middle 35, right 34 (VCC 3V3)
// Serial log: 115200 baud. Lift the wheels before powering on (motor self-test).

#define ENA 25
#define IN1 26
#define IN2 27
#define ENB 4
#define IN3 14
#define IN4 33
#define S_L 32
#define S_M 35
#define S_R 34

#define LINE_LEVEL HIGH  // D0 level when the sensor is over the black line
int BASE_SPEED = 140;  // straight-line PWM (0..255)
int TRIM       = 0;  // drifts left: increase; drifts right: go negative
int SOFT_INNER = 60;  // inner wheels, slightly off the line (raised to MIN_PWM)
int HARD_OUTER = 200;  // outer wheels, far off the line
int HARD_INNER = -150;  // inner wheels, far off the line (reverse)
int SEARCH_SPD = 210;  // spin speed while searching for a lost line
int MIN_PWM    = 110;  // the TT motors stall below this
int CORNER_MEM_MS = 500;  // how long an outer-sensor hit is remembered as a corner hint
int BRAKE_MS      = 80;  // short reverse pulse before pivoting
int PIVOT_L       = 255;  // left wheel power while pivoting
int PIVOT_R       = 220;  // right wheel power while pivoting
int PIVOT_MAX_MS  = 1500;  // give up and pivot the other way after this

int lastSide = 0;  // side the line was last seen on: -1 left, +1 right
int cornerSide = 0;  // pending corner direction: -1 left, +1 right
unsigned long cornerTime = 0;
int curL = 0, curR = 0;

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
bool onLine(int pin) { return digitalRead(pin) == LINE_LEVEL; }

// Pivot until the middle sensor sees the line. Returns false on timeout.
bool pivotUntilMiddle(int dir, int ms) {
  unsigned long t = millis();
  drive(dir < 0 ? -PIVOT_L : PIVOT_L, dir < 0 ? PIVOT_R : -PIVOT_R);
  while (millis() - t < (unsigned long)ms) {
    if (onLine(S_M)) return true;
    delay(2);
  }
  return false;
}

// 90-degree corner: brake, pivot towards it, sweep back if the line is not found
void takeCorner(int dir) {
  Serial.printf("Corner: %s\n", dir < 0 ? "LEFT" : "RIGHT");
  drive(-BASE_SPEED, -BASE_SPEED); delay(BRAKE_MS);
  stopCar(); delay(30);
  if (!pivotUntilMiddle(dir, PIVOT_MAX_MS))
    pivotUntilMiddle(-dir, PIVOT_MAX_MS * 2);
  stopCar(); delay(20);
  cornerSide = 0;
  lastSide = dir;
}

// Rule-based line follower for three digital sensors
void followLine() {
  bool l = onLine(S_L), m = onLine(S_M), r = onLine(S_R);
  int L = BASE_SPEED + TRIM, R = BASE_SPEED - TRIM;

  if (l && !r)      { cornerSide = -1; cornerTime = millis(); }
  else if (r && !l) { cornerSide = +1; cornerTime = millis(); }

  if (!l && !m && !r) {
    if (cornerSide != 0 && millis() - cornerTime < (unsigned long)CORNER_MEM_MS) {
      takeCorner(cornerSide);
      return;
    }
    if (lastSide < 0) drive(-SEARCH_SPD, SEARCH_SPD);
    else if (lastSide > 0) drive(SEARCH_SPD, -SEARCH_SPD);
    else drive(L, R);
    return;
  }
  if (l && m && r)      { }
  else if (l && m)      { L = SOFT_INNER; R = BASE_SPEED; lastSide = -1; }
  else if (m && r)      { L = BASE_SPEED; R = SOFT_INNER; lastSide = +1; }
  else if (l)           { L = HARD_INNER; R = HARD_OUTER; lastSide = -1; }
  else if (r)           { L = HARD_OUTER; R = HARD_INNER; lastSide = +1; }
  drive(L, R);
}

void setup() {
  Serial.begin(115200);
  int outs[] = {IN1, IN2, IN3, IN4};
  for (int p : outs) pinMode(p, OUTPUT);
  pinMode(ENA, OUTPUT); digitalWrite(ENA, HIGH);
  pinMode(ENB, OUTPUT); digitalWrite(ENB, HIGH);
  pinMode(S_L, INPUT); pinMode(S_M, INPUT); pinMode(S_R, INPUT);
  stopCar();

  Serial.println("Self-test: LEFT wheels forward"); drive(150, 0); delay(1000); stopCar(); delay(500);
  Serial.println("Self-test: RIGHT wheels forward"); drive(0, 150); delay(1000); stopCar(); delay(500);

  Serial.println("\nPlace the robot on the line, starting in 3 seconds...");
  delay(3000);
}

void loop() {
  followLine();

  static unsigned long lastLog = 0;
  if (millis() - lastLog > 200) {
    lastLog = millis();
    Serial.printf("Line L-M-R: %d %d %d | left %d  right %d\n",
                  onLine(S_L), onLine(S_M), onLine(S_R), curL, curR);
  }
}
