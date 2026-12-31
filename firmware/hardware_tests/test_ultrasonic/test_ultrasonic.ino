// Hardware test: HC-SR04 ultrasonic sensor
// VCC -> 5V, GND -> GND, TRIG -> GPIO 5
// ECHO -> 1k -> GPIO 18, and GPIO 18 -> 2k -> GND (5 V to 3.3 V divider)
// Prints the distance every 200 ms at 115200 baud

#define TRIG_PIN 5
#define ECHO_PIN 18

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.println("\nTest HC-SR04");
}

void loop() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000);
  if (us == 0) Serial.println("no echo (too far, or check ECHO wiring)");
  else         Serial.printf("%.1f cm\n", us / 58.0);
  delay(200);
}
