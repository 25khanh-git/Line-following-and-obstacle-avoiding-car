// Rule-based line follower for three digital sensors.
#pragma once

void followLine() {
  bool l = onLine(S_L), m = onLine(S_M), r = onLine(S_R);
  int L = BASE_SPEED + TRIM, R = BASE_SPEED - TRIM;      // default: straight

  // An outer sensor touching the line hints at an upcoming corner
  if (l && !r)      { cornerSide = -1; cornerTime = millis(); }
  else if (r && !l) { cornerSide = +1; cornerTime = millis(); }

  static unsigned long whiteSince = 0;
  if (!l && !m && !r) {
    if (whiteSince == 0) whiteSince = millis();
    if (millis() - whiteSince < (unsigned long)LOST_GRACE_MS) return;   // line may sit between two sensors
  } else whiteSince = 0;

  if (!l && !m && !r) {                                  // line lost
    if (cornerSide != 0 && millis() - cornerTime < (unsigned long)CORNER_MEM_MS) {
      takeCorner(cornerSide);                            // just overshot a corner
      return;
    }
    if (lastSide < 0) drive(-SEARCH_SPD, SEARCH_SPD);    // otherwise spin towards the last known side
    else if (lastSide > 0) drive(SEARCH_SPD, -SEARCH_SPD);
    else drive(L, R);
    return;
  }
  if (l && m && r)      { }                                              // junction: straight on
  else if (l && m)      { L = SOFT_INNER; R = BASE_SPEED; lastSide = -1; } // slightly off, line to the left
  else if (m && r)      { L = BASE_SPEED; R = SOFT_INNER; lastSide = +1; } // slightly off, line to the right
  else if (l)           { L = HARD_INNER; R = HARD_OUTER; lastSide = -1; } // far off, line to the left
  else if (r)           { L = HARD_OUTER; R = HARD_INNER; lastSide = +1; } // far off, line to the right
  drive(L, R);
}
