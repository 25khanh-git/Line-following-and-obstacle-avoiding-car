// Hardware test: SG90 servo. Needs the ESP32Servo library.
// brown -> GND, red -> 5V, orange -> GPIO 13
// Sweeps 0 -> 90 -> 180 -> 90. Type 0..180 to hold an angle, "s" to sweep again.

#include <ESP32Servo.h>
#define SERVO_PIN 13

Servo servo;
int hold = -1;

void go(int a) { servo.write(a); Serial.printf("Angle %d\n", a); delay(800); }

void setup() {
  Serial.begin(115200);
  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, 500, 2400);
  Serial.println("\nTest SG90. Type 0..180 to hold an angle, 's' to sweep again");
}

void loop() {
  if (Serial.available()) {
    String c = Serial.readStringUntil('\n'); c.trim();
    if (c == "s") hold = -1;
    else if (c.length()) { hold = constrain(c.toInt(), 0, 180); go(hold); }
  }
  if (hold < 0) { go(0); go(90); go(180); go(90); }
}
