#  Autonomous Smart Robot Car (ESP32)

##  Overview
This project is an **autonomous smart robot car** built using an **ESP32 microcontroller**, designed to operate in two main modes:
- **Manual Mode:** Fully controlled via Bluetooth using the **Bluetooth RC Controller** mobile application.
- **Auto Mode (Self-Driving):** Capable of **line following**, **obstacle avoidance**, and **cliff/edge detection** to prevent falling off elevated surfaces.

The system combines **embedded control**, **sensor fusion**, and **RTOS-based multitasking** for smooth and reliable robot behavior.

---

##  Key Features

###  Manual (Bluetooth) Mode
- Control robot direction: Forward / Backward / Left / Right
- Soft directional steering
- Adjustable speed control (0–255)
- Based on commands received from **Bluetooth RC Controller**

###  Autonomous Mode
- **Line Following** via 3 IR reflective sensors
- **Obstacle Avoidance** using ultrasonic distance sensing
- **Cliff/Edge Detection** using downward IR sensors
- Priority-based behavior (Safety > Obstacle > Line)
- Real-time motor adjustments based on sensor feedback

###  Safety Systems
- Edge detection prevents falling off tables
- Ultrasonic detection prevents collisions
- Motor control halts when signals are inconsistent
- Software failsafe switch between modes

---

##  Mobile Application

The robot uses the **Bluetooth RC Controller** mobile app to:
- Send directional commands (`F`, `B`, `L`, `R`, `G`, `I`, `S`)
- Adjust speed using 0-9 digits
- Toggle autonomous mode using:
  - `X` → Enable Auto Mode
  - `x` → Disable Auto Mode

**App Name:** Bluetooth RC Controller  
**Platform:** Android  
**Connection:** Classic Bluetooth SPP (Serial)  

---

##  Hardware Components

| Component | Description |
|---|---|
| **ESP32 Dev Board** | Main MCU, handles BT + PWM + RTOS |
| **L298N Motor Driver** | Drives two DC motors with direction control |
| **2× DC Motors + Wheels** | Robot drivetrain |
| **Ultrasonic Sensor (HC-SR04)** | Obstacle distance measurement |
| **3× Line IR Sensors (Digital)** | Line detection (Left, Center, Right) |
| **2× Cliff IR Sensors (Digital)** | Edge detection (Left & Right) |
| **Lithium Battery Pack** | Power supply |
| **Chassis** | Mechanical structure |

---

##  Pin Mapping (ESP32)

| Function | Pin |
|---|---|
| ENA (PWM Left Motor) | 13 |
| ENB (PWM Right Motor) | 25 |
| IN1 | 14 |
| IN2 | 12 |
| IN3 | 27 |
| IN4 | 26 |
| Ultrasonic TRIG | 5 |
| Ultrasonic ECHO | 4 |
| Line Sensor Left | 34 |
| Line Sensor Center | 32 |
| Line Sensor Right | 35 |
| Cliff Sensor Left | 33 |
| Cliff Sensor Right | 39 |

---

##  Control Logic & Behavior

###  **Priority System**
The robot follows a strict control priority:
1. **Cliff Detection** → Reverse + Turn (highest priority)
2. **Obstacle Detection** → Reverse + Turn
3. **Autonomous Line Following**
4. **Manual Bluetooth Control**

###  **Line Following Logic**
- Center on line → Move forward
- Line on left → Spin left
- Line on right → Spin right
- All sensors LOW (intersection) → Straight
- No line → Halt

### ⚠ **Obstacle Avoidance Logic**
If `distance < threshold (25cm)`:
- Stop → Reverse → Turn → Continue

---

## 🎛 Software Architecture

### 🧵 Multithreading (FreeRTOS)
Uses **two main RTOS tasks**:

#### `TaskBT`
- Reads Bluetooth commands
- Updates speed and mode states

#### `TaskControl`
- Executes main robot logic:
  - Cliff detection
  - Obstacle avoidance
  - Line following
  - Manual control

###  Sensor Fusion
Combines data from:
- Digital IR sensors
- Ultrasonic ranging
- Bluetooth commands

###  Motor Control
Uses `ledcWrite()` for PWM speed control:
- Supports 8-bit resolution
- Smooth acceleration & deceleration

---

##  Mode Switching

| Command | Action |
|---|---|
| `X` | Enable Autonomous Mode |
| `x` | Disable Autonomous Mode |
| `F` | Forward |
| `B` | Backward |
| `L` | Spin Left |
| `R` | Spin Right |
| `G` | Soft Left |
| `I` | Soft Right |
| `0-9` | Speed Levels |
| `q` | Max Speed |
| `S` | Stop |

---

##  Testing & Results

The robot was tested on:
- White table surfaces (cliff detection)
- Black/white line tracks (line following)
- Obstacle course with static objects
- Manual mode using Bluetooth app

### Verified Behaviors:
✔ No falling off edges  
✔ Avoids collision with obstacles  
✔ Smooth line following  
✔ Responsive manual control  
✔ Stable Bluetooth communication  
✔ Clean mode switching  

---

##  Repository Contents

/media/ -> Robot images & demo footage
/docs/ -> PDFs (Chassis, Wiring, Code Documentation)
/src/ -> Source code (Arduino C++)
README.md -> Project documentation

yaml
Copy code

---

## Media (User Can Add Images)

Example recommended media:
- `/media/robot_full.jpg`
- `/media/robot_chassis.jpg`
- `/media/line_follow_demo.mp4`

---

## Future Improvements

Suggested upgrades include:
- PID-based line following
- IMU-based navigation (Gyroscope + Accelerometer)
- WiFi remote control using Web UI
- MQTT or ROS integration
- LiDAR or TOF sensors for better SLAM
- SD card logging for telemetry
- Battery management system (BMS)
- RGB LED status indicators

---

##  Author

**Name:** rana rabee ismail
**Role:** Embedded Developer / Robotics Enthusiast  
**Platform:** ESP32 + FreeRTOS + Bluetooth  
**Year:** 2024/2025  

---

##  License

This project is distributed for **educational and research purposes**.
