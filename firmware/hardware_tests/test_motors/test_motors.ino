// Hardware test: four TT motors on an L298N
// ENA 25, IN1 26, IN2 27 -> left motors  (OUT1/OUT2)
// ENB 4,  IN3 14, IN4 33 -> right motors (OUT3/OUT4)
// This test needs GPIO 25/4 wired to ENA/ENB with both jumpers removed.
// Lift the wheels off the table before powering on.

#define ENA 25
#define IN1 26
#define IN2 27
#define ENB 4
#define IN3 14
#define IN4 33
#define SPEED 180

void motor(int en, int a, int b, int spd) {
  digitalWrite(a, spd > 0); digitalWrite(b, spd < 0);
  analogWrite(en, abs(spd));
}
void drive(int left, int right, const char* msg, int ms) {
  Serial.println(msg);
  motor(ENA, IN1, IN2, left);
  motor(ENB, IN3, IN4, right);
  delay(ms);
}

void setup() {
  Serial.begin(115200);
  int pins[] = {ENA, IN1, IN2, ENB, IN3, IN4};
  for (int p : pins) pinMode(p, OUTPUT);
  Serial.println("\nMotor test. Lift the robot off the table!");
  delay(2000);
}

void loop() {
  drive( SPEED,  SPEED, "Forward", 1500);
  drive(0, 0, "Stop", 800);
  drive(-SPEED, -SPEED, "Backward", 1500);
  drive(0, 0, "Stop", 800);
  drive(-SPEED,  SPEED, "Spin left", 1200);
  drive(0, 0, "Stop", 800);
  drive( SPEED, -SPEED, "Spin right", 1200);
  drive(0, 0, "Stop for 3 seconds", 3000);
}
