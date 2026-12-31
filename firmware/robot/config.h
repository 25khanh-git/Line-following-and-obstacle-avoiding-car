// Pin map and tuning parameters.
#pragma once

// ---- L298N motor driver ----
#define ENA 25
#define IN1 26   // left motors
#define IN2 27
#define ENB 4
#define IN3 14   // right motors
#define IN4 33

// ---- TCRT5000 line sensors (digital output D0) ----
#define S_L 32
#define S_M 35
#define S_R 34

// ---- HC-SR04 ultrasonic sensor on an SG90 servo ----
#define TRIG 5
#define ECHO 18          // through a 1k/2k voltage divider (5 V -> 3.3 V)
#define SERVO_PIN 13
#define USE_SERVO true   // false: no scan, always go around on the right

// ---- Line following ----
#define LINE_LEVEL HIGH  // D0 level when the sensor is over the black line
int BASE_SPEED = 160;    // straight-line PWM (0..255)
int TRIM       = 0;      // drifts left: increase; drifts right: go negative
int SOFT_INNER = 60;     // inner wheels, slightly off the line (raised to MIN_PWM)
int HARD_OUTER = 200;    // outer wheels, far off the line
int HARD_INNER = -150;   // inner wheels, far off the line (reverse)
int SEARCH_SPD = 210;    // spin speed while searching for a lost line
int LOST_GRACE_MS = 120; // keep the last command this long before treating all-white as "line lost"
int MIN_PWM    = 110;    // the TT motors stall below this

// ---- 90-degree corners ----
int CORNER_MEM_MS = 500;  // how long an outer-sensor hit is remembered as a corner hint
int BRAKE_MS      = 80;   // short reverse pulse before pivoting
int PIVOT_L       = 255;  // left wheel power while pivoting
int PIVOT_R       = 220;  // right wheel power while pivoting (compensates motor mismatch)
int PIVOT_MAX_MS  = 1500; // give up and pivot the other way after this

// ---- Obstacle avoidance ----
int STOP_CM     = 22;    // start the detour when an obstacle is closer than this
int AVOID_SPD   = 150;   // straight-line PWM during the detour
int TURN_MS     = 500;   // duration of each detour turn (no encoders, so time-based)
int PASS_MS     = 900;   // drive out to the side of the obstacle
int ALONG_MS    = 600;   // drive alongside the obstacle
int FIND_MS     = 3000;  // maximum time to drive back towards the line
int SERVO_FRONT = 90, SERVO_LEFT = 160, SERVO_RIGHT = 20;
