// Hardware test: three TCRT5000 line sensor modules
// VCC -> 3V3, GND -> GND, D0 -> left 32, middle 35, right 34
// D0 is LOW over a white surface and HIGH over the black line (or nothing)
// Adjust each module's potentiometer until the readings switch cleanly.

#define SENSOR_L 32
#define SENSOR_M 35
#define SENSOR_R 34

const char* name(int v) { return v == HIGH ? "BLACK" : "white"; }

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_L, INPUT);
  pinMode(SENSOR_M, INPUT);
  pinMode(SENSOR_R, INPUT);
  Serial.println("\nTCRT5000 test: left | middle | right");
}

void loop() {
  int l = digitalRead(SENSOR_L);
  int m = digitalRead(SENSOR_M);
  int r = digitalRead(SENSOR_R);

  Serial.printf("Left: %s | Middle: %s | Right: %s  ->  ", name(l), name(m), name(r));
  if (m == HIGH && l == LOW && r == LOW) Serial.println("straight");
  else if (l == HIGH && r == LOW)        Serial.println("line on the LEFT -> turn left");
  else if (r == HIGH && l == LOW)        Serial.println("line on the RIGHT -> turn right");
  else if (l == HIGH && m == HIGH && r == HIGH) Serial.println("all black (junction or lifted)");
  else                                    Serial.println("line lost");
  delay(200);
}
