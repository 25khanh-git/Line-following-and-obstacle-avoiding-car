// Motion primitives. dir: -1 left, +1 right.
#pragma once

// Pivot in place for a fixed time, ignoring the line
void spin(int dir, int ms) {
  drive(dir < 0 ? -PIVOT_L : PIVOT_L, dir < 0 ? PIVOT_R : -PIVOT_R);
  delay(ms);
  stopCar(); delay(30);
}
// Drive straight for up to ms. With stopOnLine, returns true as soon as any sensor sees the line.
bool forwardFor(int ms, bool stopOnLine) {
  unsigned long t = millis();
  drive(AVOID_SPD + TRIM, AVOID_SPD - TRIM);
  while (millis() - t < (unsigned long)ms) {
    if (stopOnLine && (onLine(S_L) || onLine(S_M) || onLine(S_R))) return true;
    delay(2);
  }
  return false;
}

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

// 90-degree corner: brake, pivot towards it, and sweep back the other way if the line is not found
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
