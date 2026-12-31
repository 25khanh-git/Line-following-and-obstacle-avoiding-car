# ESP32 Line-Following & Obstacle-Avoiding Robot

[![Compile sketches](https://github.com/25khanh-git/Line-following-and-obstacle-avoiding-car/actions/workflows/compile.yml/badge.svg)](https://github.com/25khanh-git/Line-following-and-obstacle-avoiding-car/actions/workflows/compile.yml)

A 4WD robot car built around an ESP32. It follows a black line, handles 90-degree corners, and scans for a way around obstacles before rejoining the line. A separate sketch turns it into a phone-controlled car over Wi-Fi.

<p align="center">
  <img src="docs/images/robot-front.jpg" width="46%" alt="Front view of the robot with its ultrasonic sensor and three line sensors">
  <img src="docs/images/robot-sensors.jpg" width="50%" alt="Close-up of the servo-mounted ultrasonic sensor and the line sensors">
</p>

## Features

- **Line following** with three infrared sensors and a rule-based controller
- **90-degree corners**: remembers which outer sensor saw the line, brakes, then pivots until the middle sensor finds it again
- **Obstacle detour**: a servo-mounted ultrasonic sensor looks left and right, and the robot goes around on the freer side
- **Phone control**: the ESP32 hosts its own access point and web page, with a 500 ms failsafe stop
- **Diagnostics**: motor self-test, live sensor log and brownout detection over serial

## How it works

```mermaid
stateDiagram-v2
    [*] --> SelfTest
    SelfTest --> FollowLine
    FollowLine --> Corner: line lost after an outer sensor hit
    Corner --> FollowLine: middle sensor on line
    FollowLine --> Search: line lost
    Search --> FollowLine: line found
    FollowLine --> Scan: 3 readings under 22 cm
    Scan --> Detour: choose the freer side
    Detour --> FollowLine: line found again
```

| Left | Middle | Right | Action |
|:---:|:---:|:---:|---|
| 0 | 1 | 0 | Drive straight |
| 1 | 1 | 0 | Steer left gently |
| 0 | 1 | 1 | Steer right gently |
| 1 | 0 | 0 | Steer left hard, inner wheels in reverse |
| 0 | 0 | 1 | Steer right hard, inner wheels in reverse |
| 1 | 1 | 1 | Junction: drive straight |
| 0 | 0 | 0 | Take the remembered corner, or search towards the last known side |

`1` means the sensor is over the black line.

## Hardware

| Part | Qty | Role |
|---|:---:|---|
| ESP32 DevKit (30 pins) | 1 | Controller |
| L298N | 1 | Dual H-bridge motor driver, 5 V supply |
| TT gear motor and wheel | 4 | Left and right pairs, skid steering |
| TCRT5000 module | 3 | Line sensors, 1.5 cm apart |
| HC-SR04 | 1 | Ultrasonic distance sensor |
| SG90 servo | 1 | Turns the HC-SR04 |
| 18650 cell and 2-slot series holder | 2 + 1 | 7.4 V supply |
| 1 kΩ and 2 kΩ resistor | 1 each | Divider for the 5 V ECHO signal |
| Acrylic 4WD chassis, breadboard, latching switch | 1 each | |

![Wiring diagram](docs/images/wiring.svg)

| Function | GPIO | Function | GPIO |
|---|:---:|---|:---:|
| ENA / ENB | 25 / 4 | HC-SR04 TRIG | 5 |
| IN1 / IN2 (left) | 26 / 27 | HC-SR04 ECHO (via divider) | 18 |
| IN3 / IN4 (right) | 14 / 33 | SG90 signal | 13 |
| Line left / middle / right | 32 / 35 / 34 | | |

> [!WARNING]
> The HC-SR04 ECHO pin outputs 5 V, so keep the divider in place. Connect ENA/ENB either to the GPIOs or with the L298N jumpers, never both.

## Getting started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and **esp32 by Espressif Systems, version 2.0.9**, in the Boards Manager.
2. Check each part with the sketches in `firmware/hardware_tests`. The servo test needs the **ESP32Servo** library.
3. Open `firmware/robot/robot.ino`, select **ESP32 Dev Module** and upload.
4. Lift the wheels and power on. The self-test runs the left wheels, then the right wheels.
5. Place the robot on the line within the 3-second countdown.

For phone control, set your own `AP_PASS` in `firmware/phone_control/phone_control.ino`, upload it, join the `LineRobot` network and open `http://192.168.4.1`.

### Tuning

The settings are in [`firmware/robot/config.h`](firmware/robot/config.h). These matter most:

| Symptom | Change |
|---|---|
| Leaves the line on straights | Lower `BASE_SPEED` |
| Drifts to one side | Adjust `TRIM` |
| Overshoots corners | Lower `LOST_GRACE_MS` or raise `BRAKE_MS` |
| Clips the obstacle | Raise `TURN_MS` or `PASS_MS` |

## Repository layout

```
firmware/
├── robot/              Main firmware: line following + obstacle detour
├── line_follower/      Line following only
├── obstacle_avoider/   Free roaming with obstacle avoidance only
├── phone_control/      Wi-Fi remote control
└── hardware_tests/     One sketch per component
docs/images/            Photos and wiring diagram
```

## Status

| Part | State |
|---|---|
| Phone control | Working on the robot |
| Line following and 90-degree corners (`line_follower`) | Working on the robot |
| Obstacle avoidance only | Running on the robot, tuning in progress |
| Combined line following and detour (`robot`) | Running on the robot, tuning in progress |

## Engineering notes

- **PWM and servo conflict.** With a servo library and motor PWM running together, some wheels stopped responding. Generating the servo pulses in software left the PWM hardware to the motors.
- **Motor dead zone.** The TT motors stall at low duty cycles, so every non-zero command is raised to at least `MIN_PWM`.
- **Noisy ultrasonic readings.** The main firmware needs three close readings before a detour and tolerates one or two missed echoes.
- **Known limits.** Turns are timed because there are no wheel encoders, so they vary with battery level and floor grip. The L298N also drops part of the battery voltage.

## Possible improvements

- Wheel encoders or an IMU for measured turns
- A more efficient motor driver such as the TB6612FNG
- PID control with analog line sensors

## License

[MIT](LICENSE)
