// Line-following, obstacle-avoiding 4WD robot (ESP32)
//
// Follows a black line. When something blocks it, the robot stops, scans left
// and right, goes around on the freer side and rejoins the line.
//
// Wiring: docs/images/wiring.svg   Tuning: config.h   Serial log: 115200 baud
// Lift the wheels before powering on: setup() spins each side for one second.

#include "config.h"
#include "state.h"
#include "motors.h"
#include "sensors.h"
#include "maneuvers.h"
#include "obstacle_avoidance.h"
#include "line_following.h"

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
  pinMode(S_L, INPUT); pinMode(S_M, INPUT); pinMode(S_R, INPUT);
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  stopCar();
#if USE_SERVO
  pinMode(SERVO_PIN, OUTPUT);
  Serial.println("Servo: LEFT -> RIGHT -> CENTER");
  servoWrite(SERVO_LEFT); servoWrite(SERVO_RIGHT); servoWrite(SERVO_FRONT);
#endif

  // Motor self-test
  Serial.println("Self-test: LEFT wheels forward"); drive(150, 0); delay(1000); stopCar(); delay(500);
  Serial.println("Self-test: RIGHT wheels forward"); drive(0, 150); delay(1000); stopCar(); delay(500);

  Serial.println("\nPlace the robot on the line, starting in 3 seconds...");
  delay(3000);
}

void loop() {
  static unsigned long lastPing = 0;
  static int misses = 0;
  if (millis() - lastPing > 50) {            // measure distance ~20 times per second
    lastPing = millis();
    servoRefresh();                          // keep the sensor facing forward
    float cm = readCm(STOP_CM * 58 * 2);     // short timeout keeps line following responsive
    if (cm < STOP_CM)      { hits++; misses = 0; }
    else if (cm < 999)     { hits = 0; misses = 0; }
    else if (++misses >= 3) { hits = 0; misses = 0; }   // tolerate one or two missed echoes
    if (hits >= 3) {                         // debounce: three close readings
      Serial.printf(">> Avoiding obstacle at %.0f cm\n", cm);
      avoidObstacle();
      return;
    }
  }
  followLine();

  static unsigned long lastLog = 0;
  if (millis() - lastLog > 200) {
    lastLog = millis();
    Serial.printf("Line L-M-R: %d %d %d | left %d  right %d\n",
                  onLine(S_L), onLine(S_M), onLine(S_R), curL, curR);
  }
}
