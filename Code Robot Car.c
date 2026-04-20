#include <Arduino.h>
#include "BluetoothSerial.h"

// ==================== Pin Definitions ====================

// Motor driver (L298N) pins
#define ENA 13
#define ENB 25
#define IN1 14
#define IN2 12
#define IN3 27
#define IN4 26

// Ultrasonic sensor pins
#define TRIG_PIN 5
#define ECHO_PIN 4

// Line sensors (down-facing, digital IR modules)
#define LEFT_SENSOR    34
#define CENTER_SENSOR  32
#define RIGHT_SENSOR   35

// Cliff / Edge sensors (down-facing IR for edge detection)
#define CLIFF_LEFT     33
#define CLIFF_RIGHT    39

// PWM settings for ESP32 (LED PWM)
#define PWM_FREQ 1000
#define PWM_RES  8
#define ENA_CH   0   // PWM channel for ENA
#define ENB_CH   1   // PWM channel for ENB

BluetoothSerial SerialBT;

// ==================== Control Variables ====================

volatile int  speedValue  = 130;   // Initial medium speed
volatile bool autoMode    = false; // Auto (line follower) mode
volatile char currentCmd  = 'S';   // Current manual command
const int     stopDistance = 25;   // cm, distance threshold to avoid obstacle

// ==================== Motor Control Functions ====================

void setLeftMotor(int speed) {
  // speed: -255 to +255
if (speed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    ledcWrite(ENA_CH, speed);
} else if (speed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    ledcWrite(ENA_CH, -speed);
} else {
    ledcWrite(ENA_CH, 0);
}
}

void setRightMotor(int speed) {
if (speed > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    ledcWrite(ENB_CH, speed);
} else if (speed < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    ledcWrite(ENB_CH, -speed);
} else {
    ledcWrite(ENB_CH, 0);
}
}

void moveForward() {
setLeftMotor(speedValue);
setRightMotor(speedValue);
}

void moveBackward() {
setLeftMotor(-speedValue);
setRightMotor(-speedValue);
}

// Soft turn (one wheel moves)
void turnLeftSoft() {
setLeftMotor(0);
setRightMotor(speedValue);
}

void turnRightSoft() {
setLeftMotor(speedValue);
setRightMotor(0);
}

// Spin in place (sharp turn)
void spinLeft() {
setLeftMotor(-speedValue);
setRightMotor(speedValue);
}

void spinRight() {
setLeftMotor(speedValue);
setRightMotor(-speedValue);
}

void stopRobot() {
setLeftMotor(0);
setRightMotor(0);
}

// ==================== Sensor Functions ====================

// Ultrasonic distance (cm)
long getDistance() {
digitalWrite(TRIG_PIN, LOW);
delayMicroseconds(2);
digitalWrite(TRIG_PIN, HIGH);
delayMicroseconds(10);
digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 20000); // timeout for safety
  if (duration <= 0) return 999; // no reading
  long distance = duration * 0.034 / 2;
return distance;
}

// Cliff detection (edge of table)
// NOTE: You may need to invert logic depending on your IR modules.
// Here we assume: HIGH = floor detected, LOW = no floor (cliff).
bool isCliffLeft() {
int v = digitalRead(CLIFF_LEFT);
  return (v == LOW);   // LOW => cliff/no reflection
}

bool isCliffRight() {
int v = digitalRead(CLIFF_RIGHT);
return (v == LOW);
}

bool isAnyCliff() {
return isCliffLeft() || isCliffRight();
}

// ==================== Line Follower Logic ====================

void lineFollowerLogic() {
int L = digitalRead(LEFT_SENSOR);
int C = digitalRead(CENTER_SENSOR);
int R = digitalRead(RIGHT_SENSOR);

  // NOTE:
  // Assuming: sensor on BLACK line => LOW, on WHITE floor => HIGH.
  // Adjust if your modules are inverted.

  // Case 1: Line in the middle
if (C == LOW && L == HIGH && R == HIGH) {
    moveForward();
}
  // Case 2: line more on left
else if (L == LOW && R == HIGH) {
    spinLeft();
}
  // Case 3: line more on right
else if (R == LOW && L == HIGH) {
    spinRight();
}
  // Case 4: All sensors on line (intersection/turn)
else if (L == LOW && C == LOW && R == LOW) {
    moveForward();
}
  // Case 5: No line detected
else {
    stopRobot();
}
}

// ==================== RTOS Tasks ====================

// --- Bluetooth Task: reads commands and updates global control variables ---
void TaskBT(void* pv) {
for (;;) {
    if (SerialBT.available()) {
    char cmd = SerialBT.read();

    if (cmd == 'X') {
        // Enable auto (line follower) mode
        autoMode   = true;
        currentCmd = 'S';
    }
    else if (cmd == 'x') {
        // Disable auto mode
        autoMode   = false;
        currentCmd = 'S';
        stopRobot();
    }
    else if (cmd >= '0' && cmd <= '9') {
        // Map 0–9 to 0–255
        speedValue = map(cmd - '0', 0, 9, 0, 255);
    }
    else if (cmd == 'q') {
        // Max speed
        speedValue = 255;
    }
    else {
        // Direction command
        currentCmd = cmd;
    }
    }

    vTaskDelay(pdMS_TO_TICKS(15));
}
}

// --- Main Control Task: cliff > obstacle > auto/manual driving ---
void TaskControl(void* pv) {
for (;;) {

    // 1) Highest priority: Cliff / Edge avoidance
    if (isAnyCliff()) {
    stopRobot();

      // Backup a bit
    moveBackward();
    vTaskDelay(pdMS_TO_TICKS(250));

      // Decide which way to turn
    bool cliffL = isCliffLeft();
    bool cliffR = isCliffRight();

    if (cliffL && !cliffR) {
        // Cliff on left -> turn right
        spinRight();
    } else if (cliffR && !cliffL) {
        // Cliff on right -> turn left
        spinLeft();
    } else {
        // Cliff on both or unknown -> default turn right
        spinRight();
    }

    vTaskDelay(pdMS_TO_TICKS(300));
    stopRobot();
    vTaskDelay(pdMS_TO_TICKS(50));
      // skip rest of this cycle
    continue;
    }

    // 2) Second priority: Obstacle avoidance
    long distance = getDistance();
    if (distance < stopDistance) {
    stopRobot();
      // Simple avoidance: reverse then turn
    moveBackward();
    vTaskDelay(pdMS_TO_TICKS(200));
    spinRight();
    vTaskDelay(pdMS_TO_TICKS(300));
    stopRobot();
    }
    // 3) Auto mode: line following
    else if (autoMode) {
    lineFollowerLogic();
    }
    // 4) Manual mode via Bluetooth
    else {
    switch (currentCmd) {
        case 'F': moveForward();    break;
        case 'B': moveBackward();   break;
        case 'L': spinLeft();       break;
        case 'R': spinRight();      break;
        case 'G': turnLeftSoft();   break;
        case 'I': turnRightSoft();  break;
        case 'S':
        case 'D':
        default:
        stopRobot();              break;
    }
    }

    vTaskDelay(pdMS_TO_TICKS(20));
}
}

// ==================== Setup & Loop ====================

void setup() {
Serial.begin(115200);

  // Motor pins
pinMode(IN1, OUTPUT);
pinMode(IN2, OUTPUT);
pinMode(IN3, OUTPUT);
pinMode(IN4, OUTPUT);

  // Ultrasonic pins
pinMode(TRIG_PIN, OUTPUT);
pinMode(ECHO_PIN, INPUT);

  // Line sensor pins
pinMode(LEFT_SENSOR,   INPUT);
pinMode(CENTER_SENSOR, INPUT);
pinMode(RIGHT_SENSOR,  INPUT);

  // Cliff sensor pins
pinMode(CLIFF_LEFT,  INPUT);
pinMode(CLIFF_RIGHT, INPUT);

  // PWM setup for ESP32
ledcSetup(ENA_CH, PWM_FREQ, PWM_RES);
ledcSetup(ENB_CH, PWM_FREQ, PWM_RES);
ledcAttachPin(ENA, ENA_CH);
ledcAttachPin(ENB, ENB_CH);

  // Bluetooth init
SerialBT.begin("ESP32_Pro_Robot");

  // Create RTOS tasks
xTaskCreatePinnedToCore(TaskBT,      "BT_Task",      4096, NULL, 2, NULL, 0);
xTaskCreatePinnedToCore(TaskControl, "Control_Task", 4096, NULL, 1, NULL, 1);
}

void loop() {
  // Empty: all logic handled in FreeRTOS tasks
}

