// L298N drive. ENA/ENB stay HIGH; speed is PWM on IN1..IN4.
#pragma once

void motor(int a, int b, int spd) {          // spd: -255..255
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
