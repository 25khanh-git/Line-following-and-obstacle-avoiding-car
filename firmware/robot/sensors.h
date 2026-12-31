// Line sensors, scanning servo and ultrasonic rangefinder.
#pragma once

bool onLine(int pin) { return digitalRead(pin) == LINE_LEVEL; }

// The servo is driven with software pulses so it does not compete with
// analogWrite() for the ESP32's LEDC timers.
void servoWrite(int angle) {                 // blocking move, 50 Hz pulses
#if USE_SERVO
  angle = constrain(angle, 0, 180);
  int us = map(angle, 0, 180, 500, 2400);
  int pulses = 6 + abs(angle - servoAngle) / 7;   // longer moves get more pulses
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

float readCm(unsigned long timeoutUs) {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, timeoutUs);
  return us == 0 ? 999 : us / 58.0;          // 999 = nothing within range
}
float lookAt(int angle) {
  servoWrite(angle);
  float a = readCm(25000); delay(15);
  float b = readCm(25000);
  return min(a, b);
}
