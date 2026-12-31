// Shared runtime state.
#pragma once

int lastSide = 0;       // side the line was last seen on: -1 left, +1 right
int cornerSide = 0;     // pending corner direction: -1 left, +1 right, 0 none
unsigned long cornerTime = 0;
int curL = 0, curR = 0; // last wheel commands, for logging
int servoAngle = 90;    // current servo angle
int hits = 0;           // consecutive obstacle readings
