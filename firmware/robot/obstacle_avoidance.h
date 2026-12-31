// Detour around an obstacle on the line, then rejoin the line.
#pragma once

void avoidObstacle() {
  stopCar(); delay(60);
  drive(-AVOID_SPD, -AVOID_SPD); delay(200);           // back off a little
  stopCar(); delay(40);

  int dir = +1;                                        // default: go around on the right
#if USE_SERVO
  float left  = lookAt(SERVO_LEFT);
  float right = lookAt(SERVO_RIGHT);
  servoWrite(SERVO_FRONT);
  dir = (left > right) ? -1 : +1;
  Serial.printf("Obstacle! left=%.0f right=%.0f -> going %s\n", left, right, dir < 0 ? "LEFT" : "RIGHT");
#else
  Serial.println("Obstacle! -> going RIGHT");
#endif

  spin(dir, TURN_MS);              // 1) turn away from the line
  forwardFor(PASS_MS, false);      // 2) drive out to the side
  spin(-dir, TURN_MS);             // 3) turn parallel to the original path
  forwardFor(ALONG_MS, false);     // 4) drive past the obstacle
  spin(-dir, TURN_MS);             // 5) turn back towards the line
  bool found = forwardFor(FIND_MS, true);   // 6) drive until the line is seen
  stopCar(); delay(60);

  if (found) {
    forwardFor(120, false);        // 7) move the chassis onto the line
    stopCar(); delay(40);
    if (!pivotUntilMiddle(dir, PIVOT_MAX_MS))   // face the original direction again
      pivotUntilMiddle(-dir, PIVOT_MAX_MS * 2);
    Serial.println("Back on the line");
  } else {
    Serial.println("Line not found, searching...");
    if (!pivotUntilMiddle(-dir, PIVOT_MAX_MS * 2))
      pivotUntilMiddle(dir, PIVOT_MAX_MS * 2);
  }
  stopCar(); delay(40);
  lastSide = dir; cornerSide = 0;
  hits = 0;                                 // discard old readings so the detour is not repeated
}
