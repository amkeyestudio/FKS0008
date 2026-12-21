# 3.7 Extended Tutorial

> **Note**: The TinyVision AI vision module used in these projects is **not included** in the FKS0008 kit and must be purchased separately.

## Installation Diagram

![FKS0008_44](./media/FKS0008_44.png)

![4ae992e1debe12b5aef52fc67dbb6f15](./media/4ae992e1debe12b5aef52fc67dbb6f15.jpg)

## 1. Color Sorting Car

![afd4g56df1](./media/afd4g56df1.jpg)

### 1.1 Introduction

This project aims to build an intelligent color sorting car by utilizing the powerful color recognition capabilities of the TinyVision module, combined with the football gripper mechanical structure of the car. The system can capture and recognize specific color targets within its field of view in real time, autonomously plan its movement trajectory based on the recognition results, and accurately transport items of different colors to designated locations: red items are sorted to the left area, and yellow items are sorted to the right area.

---

### 1.2 Required Items

Before starting the experiment, please check and prepare the following hardware materials. Reasonable selection is the basis for the success of the project.

| Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Car | ESP32S3 4WD Car | 1 | Includes chassis, motors, battery, and main control board |
| TinyVision | AI Vision Module | 1 | The color recognition model needs to be pre-configured in the TinyVision PC software |
| Football Gripper | 4WD Car Football Gripper | 1 | Can be used to launch footballs or grip items, must be installed at the front of the car |
| LEGO (Self-provided) | 5x7 LEGO pieces | 1 | Used to build baffles or markers for the sorting target area |
| Red & Yellow Items (Self-provided) | Any material | 1 | Used for AI vision color recognition; size must ensure the car gripper can securely hold them |

---

### 1.3 Code Explanation

```cpp
#include "AiCam.h"
#include <ESP32Servo.h>

Servo myServo;  // Create a servo object to control the opening and closing of the football gripper

// Create a TinyVision vision module instance, parameters 18 and 17 correspond to the RX and TX pins of the ESP32 respectively
AiCam aiCam(18, 17);

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Channel A direction control pin (controls left wheel forward/reverse)
#define MOTOR_AEN 41  // Channel A PWM control pin (controls left wheel speed)
#define MOTOR_BIN 38  // Channel B direction control pin (controls right wheel forward/reverse)
#define MOTOR_BEN 21  // Channel B PWM control pin (controls right wheel speed)

// ================= Servo Pin and Status =================
const int SERVO_PIN = 11;  // Servo signal pin, connected to GPIO 11 of the ESP32
int servoAngle = 160;      // Initial servo angle, at 160 degrees the football gripper is open

// ================= Motor Control Functions =================

// Set the PWM speed of the left and right motors, parameter range 0-255
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);   // Write PWM duty cycle value for the left wheel
  ledcWrite(MOTOR_BEN, rightSpeed);  // Write PWM duty cycle value for the right wheel
}

// Forward function: both left and right wheels rotate forward simultaneously
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH);  // Left wheel direction pin set to HIGH, forward
  digitalWrite(MOTOR_BIN, HIGH);  // Right wheel direction pin set to HIGH, forward
  setMotor(leftSpeed, rightSpeed); // Set speed
}

// Backward function: both left and right wheels rotate in reverse simultaneously
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel direction pin set to LOW, reverse
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel direction pin set to LOW, reverse
  setMotor(leftSpeed, rightSpeed);
}

// Turn left function: differential drive, left wheel reverses, right wheel moves forward, spinning left in place
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);   // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH);  // Right wheel moves forward
  setMotor(leftSpeed, rightSpeed);
}

// Turn right function: left wheel moves forward, right wheel reverses, spinning right in place
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH);  // Left wheel moves forward
  digitalWrite(MOTOR_BIN, LOW);   // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop motor function: set PWM duty cycle to 0
void stop_Motor() {
  setMotor(0, 0);  // Both left and right wheel speeds set to 0
}

// ================= Initialization Setup =================
void setup() {
  // Initialize serial communication, baud rate set to 115200 for debugging printouts
  Serial.begin(115200);

  // Initialize AiCam vision module, establish serial communication
  aiCam.begin();
  // Set the working mode of the vision module to "color" (color recognition mode)
  aiCam.setAiCamMode("color");

  // Set motor direction control pins to output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channel (Note: This uses the new syntax of ESP32 Arduino Core 3.x)
  // Parameter description: pin number, PWM frequency (1000Hz is suitable for DC motors), resolution (8-bit, meaning duty cycle range 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Ensure motors are stopped in the initial state
  stop_Motor();

  // Initialize servo, bind signal pin
  myServo.attach(SERVO_PIN);
  // Set the initial angle of the servo to 160 degrees to keep the football gripper open and ready for gripping
  myServo.write(servoAngle);  
}

// ================= Main Loop =================
void loop() {
  // Continuously read and process data sent via serial from the TinyVision module
  aiCam.readEspSerial();  

  // Get the recognized color category string
  String strColor = aiCam.getColor();

  // Check if a red or yellow target is recognized
  if (strColor == "RED" || strColor == "YELLOW") {
    // 1. Close the football gripper to grip the item (70 degrees is the clamped state)
    myServo.write(70);
    delay(300); // Wait for the servo action to complete
    
    // 2. Turn according to the color, preparing to head towards the target area
    if (strColor == "RED") {
      left(220, 220);  // Red item, turn left
    } else {
      right(220, 220); // Yellow item, turn right
    }
    delay(300); // Turn duration
    
    // 3. Move forward to transport the item to the target area
    forward(220, 220);
    delay(300); // Forward duration
    
    // 4. Arrive at the target area, stop motors
    stop_Motor();
    delay(300); 
    
    // 5. Open the football gripper to release the item
    myServo.write(160); // Restore to 160 degrees open state
    delay(200); 
    
    // 6. Move backward to leave the target area
    back(220, 220);
    delay(300); 
    
    // 7. Reverse turn to align the car body straight again
    if (strColor == "RED") {
      right(220, 220); // Previously turned left, now turn right to straighten
    } else {
      left(220, 220);  // Previously turned right, now turn left to straighten
    }
    delay(300); // Straightening duration
    
    // 8. Action completed, stop motors, wait for the next recognition
    stop_Motor();
  } else {
    // Target color not recognized, keep motors stopped
    stop_Motor();
  }
}
```

### 1.4 Experimental Verification

1. **Power-on Initialization**: After the car is powered on, the servo rotates to 160 degrees, and the football gripper fully opens. The car remains stationary in place, and the TinyVision module camera indicator light turns on.
2. **Identifying Red Objects**: When a red object is placed directly in front of the camera, the car's football gripper rapidly closes (70 degrees) to clamp the object; then the car rotates in place to the left by about 90 degrees; next, it drives straight forward for a certain distance; upon reaching the designated position, it stops, and the football gripper opens to release the object; subsequently, the car reverses back to near the origin, rotates 90 degrees to the right to straighten the chassis, and finally stops and waits.
3. **Identifying Yellow Objects**: The action sequence is completely identical to that for red objects, but the turning direction is reversed (turns right first, then turns left back to center after releasing).
4. **No Target or Wrong Color**: The car remains stationary, and the football gripper stays in the open state.



## 2. Vision Line-Following Car

![a4fgd5fg5ds1g](./media/a4fgd5fg5ds1g.jpg)

### 2.1 Introduction

The vision line-following car is a classic application project combining artificial intelligence and robotics technology.

In this project, the **TinyVision module** acts as the "eyes" of the car, responsible for collecting track images in real time and performing AI vision algorithm processing to extract the center offset and angle information of the line; the **ESP32S3 main control board** serves as the "brain" and "nerve center" of the car. After receiving the data from the vision module, it calculates the target speeds for the left and right wheels through motion control algorithms, thereby driving the **4WD car** to achieve smooth and precise automatic line following.

### 2.2 Required Items

Before starting the experiment, make sure you have prepared the following hardware items:

| Name | Specification/Model | Qty | Remarks |
| :--- | :--- | :---: | :--- |
| Car | ESP32S3 4WD Car | 1 | Includes chassis, 4 DC gear motors, ESP32S3 main control board, and motor driver module |
| TinyVision | AI Vision Module | 1 | Built-in AI computing power, supports multiple vision algorithms, communicates with the main controller via UART |
| Car Track | Included in the ESP32S3 4WD Car kit | 1 | Usually a black background with white lines or white background with black lines track, used to provide the line-following trajectory |

### 2.3 Code Explanation

```c
#include "AiCam.h"

// MOTOR_SWAP = true  : swap left/right wheel output if the motors are wired backwards
// MOTOR_SWAP = false : normal wiring
#define MOTOR_SWAP false

// OFFSET_SIGN = -1 : use when the vision module reports positive offset for a line on the left
// OFFSET_SIGN = +1 : normal, offset > 0 means the line is on the right
#define OFFSET_SIGN 1

// ===== Motor pins =====
#define MOTOR_AIN 40  // Left wheel direction
#define MOTOR_AEN 41  // Left wheel PWM
#define MOTOR_BIN 38  // Right wheel direction
#define MOTOR_BEN 21  // Right wheel PWM

// ===== Line-following parameters =====
#define BASE_SPEED   130  // Straight-line base speed
#define KP           1.6  // Proportional gain
#define KD           0.4  // Derivative gain
#define TURN_MAX     170  // Correction limit
#define D_MAX         40  // Derivative term limit
#define INNER_MIN      0  // Inner wheel floor: may stop but never reverse

// ===== Sharp-turn stage =====
#define HARD_OFFSET   35   // |offset| above this counts as a sharp turn
#define HARD_ANGLE    15   // |angle| above this counts as a sharp turn, in degrees
#define HARD_OUTER   235   // Outer wheel speed during a sharp turn
#define HARD_INNER   -30   // Inner wheel speed, small reverse; the sum stays above 200

// ===== Line-loss search =====
#define ARC_OUTER    180   // Stage 1 outer wheel speed
#define ARC_INNER     10   // Stage 1 inner wheel speed, keeps some forward drive
#define ARC_PHASE_MS 350   // Stage 1 duration before treating the loss as real
#define SPIN_SPEED   170   // Stage 2 spin-in-place speed
#define SEARCH_DEAD    6   // Search dead zone, no turn when the last error is smaller
#define LOST_TIMEOUT 1600  // Overall search timeout, in milliseconds

// ===== Line validity =====
// 5 is a full line, 4/3/2 means the line runs partly out of frame on a curve.
// 2 and above still carries usable offset/angle, so it keeps running PD/hard turn.
// Below 2 is treated as a real line loss.
#define LINE_MIN_VALID 2

// ===== Control state =====
int lastError = 0;            // Previous offset, used by the D term
bool hasLast = false;         // Whether lastError holds a valid sample
unsigned long lostStart = 0;  // Timestamp when the line was lost, 0 means still on track
unsigned long lastPrint = 0;  // Timestamp of the last debug print
char modeTag = 'S';           // Active stage: P=PD H=sharp A=arc R=spin X=stop

// Correction direction at the moment the line was lost: +1 was turning right, -1 left, 0 unknown.
// The search stage reuses this instead of the last offset sign, so a wrong sign in the
// offset convention cannot make the car keep turning the same way while searching.
int8_t lostTurnDir = 0;

AiCam aiCam(18, 17);  // Vision module on RX=18, TX=17

// ===== Motor driver: signed speed, positive drives forward =====
// Clamp to +-255 first, then use the sign for the direction pin and the absolute
// value for the PWM duty cycle
void driveMotorsRaw(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }

  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);
  }
}

// Logical interface: lSpeed/rSpeed are logical left/right.
// MOTOR_SWAP flips only the final physical output, so the control logic never depends on wiring.
void driveMotors(int lSpeed, int rSpeed) {
#if MOTOR_SWAP
  driveMotorsRaw(rSpeed, lSpeed);
#else
  driveMotorsRaw(lSpeed, rSpeed);
#endif
}

void stopCar() {
  driveMotors(0, 0);
}

void setup() {
  Serial.begin(115200);  // USB serial for debug output

  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // ESP32 Arduino Core 3.x: bind the pin, 1 kHz, 8-bit resolution
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  stopCar();  // Stay still on power-up

  aiCam.begin();
  aiCam.setAiCamMode("line");
  delay(1000);  // Wait for the mode switch to take effect
}

void loop() {
  aiCam.readEspSerial();

  int offset = aiCam.getLineOffset() * OFFSET_SIGN;  // Negative left, positive right
  int angle  = aiCam.getLineAngle()  * OFFSET_SIGN;  // Negative tilted left, positive right
  int valid  = aiCam.getLineValid();                 // 5 full line, 4/3/2 partly out of frame, below 2 lost

  int leftOut = 0;   // Actual left wheel output, mirrored to the debug log
  int rightOut = 0;  // Actual right wheel output, mirrored to the debug log

  if (valid >= LINE_MIN_VALID) {
    // ===== Line is usable =====
    bool justRecovered = (lostStart != 0);
    lostStart = 0;
    lostTurnDir = 0;

    // First frame after recovery: drop the previous error so the D term does not
    // jump on the offset discontinuity and slam the correction to its limit.
    if (justRecovered) hasLast = false;

    bool hardTurn = (abs(offset) >= HARD_OFFSET) || (abs(angle) >= HARD_ANGLE);
    int  turnDir  = (offset != 0) ? offset : angle;  // Offset first, fall back to angle

    if (hardTurn) {
      // Sharp turn: outer wheel flat out, inner wheel slightly reversed,
      // the sum of both wheels stays above 200 so the car keeps moving.
      modeTag = 'H';
      if (turnDir > 0) {                 // Line is to the right, turn right
        leftOut  = HARD_OUTER;           // Left wheel is the outer one
        rightOut = HARD_INNER;           // Right wheel is the inner one, small reverse
      } else {                           // Line is to the left, turn left
        leftOut  = HARD_INNER;
        rightOut = HARD_OUTER;
      }
      driveMotors(leftOut, rightOut);
    } else {
      // Gentle curve or straight: PD differential
      modeTag = 'P';
      int error = offset;

      int dError = 0;
      if (hasLast) {
        dError = error - lastError;
        dError = constrain(dError, -D_MAX, D_MAX);
      }

      int correction = (int)(error * KP + dError * KD);
      correction = constrain(correction, -TURN_MAX, TURN_MAX);

      // Positive correction means the line is on the right: left wheel speeds up,
      // right wheel slows down, so the car steers right.
      leftOut  = BASE_SPEED + correction;
      rightOut = BASE_SPEED - correction;

      // Keep the inner wheel from reversing, it may stop but never drive backwards
      if (leftOut  < INNER_MIN) leftOut  = INNER_MIN;
      if (rightOut < INNER_MIN) rightOut = INNER_MIN;

      driveMotors(leftOut, rightOut);
    }

    lastError = offset;
    hasLast = true;
  } else {
    // ===== Line lost =====
    if (lostStart == 0) {
      // Entering the loss state: latch the correction direction for the whole search.
      lostStart = millis();
      if (hasLast) {
        if (lastError >  SEARCH_DEAD) lostTurnDir = +1;   // Was steering right
        else if (lastError < -SEARCH_DEAD) lostTurnDir = -1;  // Was steering left
        else lostTurnDir = 0;
      } else {
        lostTurnDir = 0;
      }
      hasLast = false;  // Freeze the D term while the line is lost
    }

    unsigned long lostMs = millis() - lostStart;

    if (lostMs < ARC_PHASE_MS) {
      // Stage 1: most likely the line is partly out of frame on a curve, so keep driving
      modeTag = 'A';
      if (lostTurnDir > 0) {
        leftOut  = ARC_OUTER;
        rightOut = ARC_INNER;
      } else if (lostTurnDir < 0) {
        leftOut  = ARC_INNER;
        rightOut = ARC_OUTER;
      } else {
        leftOut  = BASE_SPEED;
        rightOut = BASE_SPEED;
      }
      driveMotors(leftOut, rightOut);

    } else if (lostMs < LOST_TIMEOUT) {
      // Stage 2: the arc search failed, spin on the spot to widen the scan
      modeTag = 'R';
      if (lostTurnDir > 0) {
        leftOut  = SPIN_SPEED;
        rightOut = -SPIN_SPEED;
      } else if (lostTurnDir < 0) {
        leftOut  = -SPIN_SPEED;
        rightOut = SPIN_SPEED;
      } else {
        leftOut  = 0;
        rightOut = 0;
      }
      driveMotors(leftOut, rightOut);

    } else {
      // Overall timeout, wait for the line to come back
      modeTag = 'X';
      leftOut = 0;
      rightOut = 0;
      stopCar();
    }
  }

  // Debug print every 100 ms
  if (millis() - lastPrint >= 100) {
    Serial.print("mode=");
    Serial.print(modeTag);     // P=PD H=sharp A=arc R=spin X=stop
    Serial.print(" offset=");
    Serial.print(offset);
    Serial.print(" angle=");
    Serial.print(angle);
    Serial.print(" valid=");
    Serial.print(valid);
    Serial.print(" dir=");
    Serial.print(lostTurnDir);
    Serial.print(" L=");
    Serial.print(leftOut);
    Serial.print(" R=");
    Serial.println(rightOut);
    lastPrint = millis();
  }

  delay(5);  // 5 ms per cycle, keeps the control period stable
}
```

### 2.4 Experimental Verification

- **Power-on Initialization**: The car stays still for about 1 second after reset — `setup()` calls `stopCar()`, switches the vision module to line mode and then waits for that mode to take effect. The serial monitor prints `mode=`, `offset=`, `angle=`, `valid=`, `dir=`, `L=` and `R=` every 100 ms. `dir=` is the turn direction latched when the line was last lost (`+1` right, `-1` left, `0` unknown), which is useful for checking whether the search chose the correct side.
- **Straight Running (mode `P`)**: a full line gives `valid` = 5, `offset` and `angle` stay close to 0, and both wheels run at the base speed (PWM 130). The PD term only trims the two wheels slightly, so the car tracks the line instead of weaving. Note that `valid` = 4/3/2 on a curve still counts as usable — the code accepts `valid >= 2` and keeps running PD or a sharp turn; only `valid < 2` is treated as a real line loss.
- **Normal Curve (mode `P`)**: `offset` grows, and the correction `offset × KP + dError × KD` (KP 1.6, KD 0.4, limited to ±170) speeds the outer wheel up and slows the inner one down. The inner wheel is clamped at 0, so it may stop but never reverses on a gentle curve.
- **Sharp Turn (mode `H`)**: once `|offset| ≥ 35` or `|angle| ≥ 15` degrees, the outer wheel jumps to 235 while the inner wheel reverses slightly to -30. The sum of both wheels stays above 200, so the car keeps rolling through the corner instead of stalling at the apex.
- **Line Loss (mode `A`, then `R`, then `X`)**: when `valid` drops below 2, the car first assumes the line is running out of frame on a curve and arcs for 350 ms (outer 180, inner 10). The search direction is latched once on entry (`lostTurnDir`, from the last offset sign) and held for the whole search — the live offset is no longer used, so a sign error in the offset convention cannot make the car keep turning the same way. If the line is still missing it spins on the spot at ±170 to widen the search. After 1.6 s with no line it stops and waits (mode `X`) until the line comes back into view.
- **Calibration Switches**: two macros at the top of the sketch handle mismatched wiring or a reversed vision module. Set `MOTOR_SWAP` to `true` if the left/right wheels are wired backwards — it only swaps the final physical output, leaving all control logic unchanged. Set `OFFSET_SIGN` to `-1` if the module reports a positive offset for a line on the left; it flips both `offset` and `angle` at the moment they are read. Change these two first if the car consistently turns away from the line.

## 3. Video Smart Car

![ad45sadf51ds5f1](./media/ad45sadf51ds5f1.jpg)

### 3.1 Introduction

This project aims to use TinyVision's Wi-Fi communication capabilities and camera module to build a Wi-Fi video smart car with real-time image transmission. The system adopts a dual-core architecture: TinyVision acts as the "brain" and "eyes", responsible for camera video stream capture, Wi-Fi network establishment, and Web server setup; the ESP32S3 development board acts as the "cerebellum" and "limbs", responsible for underlying motor driving and motion control.

The car and your phone or tablet join the same Wi-Fi network (your home router). Users can view real-time video footage in the browser and send control commands through virtual buttons on the web page. After receiving the commands, TinyVision sends the data for the car's forward, backward, left turn, right turn, and 4 other custom function buttons to the ESP32S3 development board via the UART serial port. The ESP32S3 parses the commands and drives the motors, thereby achieving smooth remote control of the Wi-Fi video smart car.

### 3.2 Required Items

| Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Smart Car | ESP32S3 4WD Smart Car | 1 | |
| TinyVision | AI Vision Module | 1 | |
| Phone or Tablet | | 1 | Used for Wi-Fi car control |

### 3.3 ESP32S3 Development Board Code

The following is the underlying motion control code for the ESP32S3 development board. This code is responsible for initializing motor pins, configuring PWM, and looping to listen for serial data to execute corresponding actions.

```c
// Define the serial pins for communication with TinyVision
#define ESP_RX_PIN 18  // ESP32S3 receive pin, connected to TinyVision's TX
#define ESP_TX_PIN 17  // ESP32S3 transmit pin, connected to TinyVision's RX

// ================= Pin Definitions =================
// Define motor control pins connected to the motor driver module
#define MOTOR_AIN 40  // Channel A direction control (left wheel) - controls forward/reverse of the left wheel
#define MOTOR_AEN 41  // Channel A PWM control (left wheel) - controls the speed of the left wheel
#define MOTOR_BIN 38  // Channel B direction control (right wheel) - controls forward/reverse of the right wheel
#define MOTOR_BEN 21  // Channel B PWM control (right wheel) - controls the speed of the right wheel

// ================= Motor Control Functions =================

// Set PWM speeds for left and right motors (0-255)
// Parameters: leftSpeed for left wheel, rightSpeed for right wheel
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);   // Write left wheel PWM value; duty cycle determines speed
  ledcWrite(MOTOR_BEN, rightSpeed);  // Write right wheel PWM value; duty cycle determines speed
}

// Forward function
// Parameters: leftSpeed for left wheel, rightSpeed for right wheel
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH);  // Set left wheel direction pin HIGH for forward rotation
  digitalWrite(MOTOR_BIN, HIGH);  // Set right wheel direction pin HIGH for forward rotation
  setMotor(leftSpeed, rightSpeed); // Set speeds for both sides
}

// Backward function
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Set left wheel direction pin LOW for reverse rotation
  digitalWrite(MOTOR_BIN, LOW);  // Set right wheel direction pin LOW for reverse rotation
  setMotor(leftSpeed, rightSpeed);
}

// Left turn function (left wheel reverses, right wheel moves forward, spinning left in place)
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);   // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH);  // Right wheel rotates forward
  setMotor(leftSpeed, rightSpeed); // Both wheels get the same speed, so the car spins around its center
}

// Right turn function (left wheel moves forward, right wheel reverses, spinning right in place)
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH);  // Left wheel rotates forward
  digitalWrite(MOTOR_BIN, LOW);   // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop motor function
void stopMotor() {
  setMotor(0, 0);  // Set both left and right wheel PWM speeds to 0 to stop the motors
}

void setup() {
  // Initialize hardware serial port Serial1 for communication with TinyVision
  // Parameters: baud rate 9600, data format 8 data bits, no parity, 1 stop bit, RX pin, TX pin
  Serial1.begin(9600, SERIAL_8N1, ESP_RX_PIN, ESP_TX_PIN);
  
  // Initialize USB virtual serial port for connecting to computer to view debug info
  Serial.begin(115200);  
  Serial.println("Car ready"); // Print startup prompt

  // Set motor direction control pins to output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (Note: This uses the new syntax of ESP32 Arduino Core 3.x)
  // Parameters: pin number, PWM frequency (1000Hz suitable for motor control), resolution (8-bit, value range 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Initial state: Ensure motors are stopped upon power-up to prevent the car from running away wildly
  stopMotor();
  Serial.println("Initialization complete, starting execution!");
}

void loop() {
  // Check if data has arrived in the Serial1 serial buffer
  if (Serial1.available()) {
    // Read a single byte of data (i.e., the control command character)
    char cmd = Serial1.read();

    // Print the received command to the USB debug serial port for easy troubleshooting
    Serial.print("Receive: ");
    Serial.println(cmd);

    // Use switch-case structure to parse commands and execute corresponding actions
    switch (cmd) {
      case 'F':
        // Received 'F', motors move forward
        {
          Serial.println("MOTOR FORWARD");
          forward(200, 200); // Set left and right wheel speeds to 200 (max 255) to prevent abrupt startup
        }
        break;

      case 'B':
        // Received 'B', motors move backward
        {
          Serial.println("MOTOR BACKWARD");
          back(200, 200);
        }
        break;

      case 'L':
        // Received 'L', turn left
        {
          Serial.println("MOTOR LEFT");
          left(200, 200); 
        }
        break;

      case 'R':
        // Received 'R', turn right
        {
          Serial.println("MOTOR RIGHT");
          right(200, 200);
        }
        break;

      case 'S':
        // Received 'S', stop
        {
          Serial.println("MOTOR STOP");
          stopMotor();
        }
        break;

      case 'O':
        // Received 'O', servo open (reserved function)
        Serial.println("SERVO OPEN");
        break;

      case 'C':
        // Received 'C', servo close (reserved function)
        Serial.println("SERVO CLOSE");
        break;

      case '1':
        // Received '1', extension function 1 (reserved function)
        Serial.println("EXT1");
        break;

      case '2':
        // Received '2', extension function 2 (reserved function)
        Serial.println("EXT2");
        break;
        
      default:
        // If an unknown character is received, handling logic can be added here
        break;
    }
  }
  // Short delay of 20ms to reduce CPU usage and act as software debounce for serial reception
  delay(20);
}
```

### 3.4 TinyVision Code

<span style="color:red;font-size:25px">Please note that the "index_html.h" library file is included in the code files we provide. Do not simply copy and paste this code without it, or it will throw an error stating that the "index_html.h" library does not exist!</span>

Below is the core code for the TinyVision module. This code is responsible for camera initialization, Wi-Fi connection, web server setup, video streaming, and TFT screen status display.

```c
// generated by KidsBlock
#include <Arduino.h>
#include "esp_camera.h"       // ESP32 camera driver library
#include "img_converters.h"   // Image format conversion library (used for RGB565 to JPEG)
#include <WiFi.h>             // Wi-Fi function library
#include <AsyncTCP.h>         // Asynchronous TCP library (underlying dependency for AsyncWebServer)
#include <ESPAsyncWebServer.h>// Asynchronous Web Server library, handles high concurrency without blocking
#include "index_html.h"       // Web frontend code (HTML/CSS/JS), included from an external file
#include <SPI.h>              // SPI communication library
#include <Adafruit_GFX.h>     // TFT screen graphics base library
#include <Adafruit_ST7789.h>  // ST7789 screen driver library

// ================= Camera Pin Definitions (for TinyVision Hardware) =================
#define PWDN_GPIO_NUM -1      // Power down pin, -1 means not used
#define RESET_GPIO_NUM -1     // Reset pin, -1 means not used
#define XCLK_GPIO_NUM 15      // External clock pin
#define SIOD_GPIO_NUM 4       // SCCB data line (I2C SDA)
#define SIOC_GPIO_NUM 5       // SCCB clock line (I2C SCL)
#define Y2_GPIO_NUM 11        // Data pins D0-D7
#define Y3_GPIO_NUM 9
#define Y4_GPIO_NUM 8
#define Y5_GPIO_NUM 10
#define Y6_GPIO_NUM 12
#define Y7_GPIO_NUM 18
#define Y8_GPIO_NUM 17
#define Y9_GPIO_NUM 16
#define VSYNC_GPIO_NUM 6      // Vertical synchronization pin
#define HREF_GPIO_NUM 7       // Horizontal reference pin
#define PCLK_GPIO_NUM 13      // Pixel clock pin

// Camera initialization function
void setupCamera() {
  camera_config_t config = {}; // Create configuration struct and zero it out
  
  // Configure LEDC channel and timer to generate XCLK clock
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  
  // Map data pins D0-D7
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  
  // Map control pins
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  
  // Set XCLK frequency to 20MHz
  config.xclk_freq_hz = 20000000;
  
  // Set pixel format to RGB565 (will be converted to JPEG later)
  config.pixel_format = PIXFORMAT_RGB565;
  
  // Set resolution: QVGA (320x240), suitable for web transmission, balancing clarity and bandwidth
  config.frame_size = FRAMESIZE_QVGA;
  
  // Set frame buffer count to 1 to save memory
  config.fb_count = 1;
  // Frame buffer allocated in internal DRAM
  config.fb_location = CAMERA_FB_IN_DRAM;
  // Grab image when buffer is empty
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

  // Execute camera initialization
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    // If initialization fails, print error code and enter infinite loop
    Serial.printf("Camera init failed: 0x%x\n", err);
    while (true) delay(1000);
  }

  // Get camera sensor object for subsequent configuration
  sensor_t *s = esp_camera_sensor_get();
  if (s) {
    Serial.printf("Sensor PID: 0x%04X\n", s->id.PID); // Print sensor ID
    s->set_vflip(s, 0); // Set vertical flip, 0 for no flip (adjust based on camera mounting orientation)
  }
  Serial.println("Camera init OK");
}

// ================= Serial Communication Definitions =================
#define CAR_TX_PIN 20       // TinyVision transmit pin, connects to ESP32S3's RX
#define CAR_RX_PIN 19       // TinyVision receive pin, connects to ESP32S3's TX
#define CAR_BAUD 9600       // Serial baud rate

// Send control commands to ESP32S3
void sendToCar(const String &cmd) {
  Serial.printf("Car TX -> %s\n", cmd.c_str()); // Debug print
  Serial1.println(cmd);                         // Send via hardware serial
}

// ================= Wi-Fi Configuration =================
// Please modify "your_SSID" to your Wi-Fi name (be sure to keep the English double quotes)
const char *ssid = "your_SSID";
// Please modify "your_PASSWORD" to your Wi-Fi password (be sure to keep the English double quotes)
const char *password = "your_PASSWORD";

// Create asynchronous Web Server instance, listening on port 80
AsyncWebServer server(80);
// Define MJPEG video stream boundary string to separate each JPEG frame
static const char *BOUNDARY = "123456789000000000000987654321";

// Video stream state management struct
struct StreamState {
  uint8_t *jpg = nullptr;   // JPEG image data pointer
  size_t jpgLen = 0;        // JPEG data length
  size_t sent = 0;          // Number of bytes sent
  char header[128];         // HTTP response header buffer
  size_t headerLen = 0;     // Response header length
  size_t headerSent = 0;    // Number of response header bytes sent

  // Destructor to ensure memory is released
  ~StreamState() { release(); }

  // Release memory for the current frame
  void release() {
    if (jpg) free(jpg);
    jpg = nullptr;
    jpgLen = sent = 0;
    headerLen = headerSent = 0;
  }

  // Grab a frame of image and convert to JPEG
  bool capture() {
    camera_fb_t *fb = esp_camera_fb_get(); // Get a frame of raw data from camera
    if (!fb) return false;

    if (fb->format == PIXFORMAT_JPEG) {
      // If camera outputs JPEG directly (current config is RGB565, won't enter this branch)
      jpg = (uint8_t *)malloc(fb->len);
      if (!jpg) {
        esp_camera_fb_return(fb);
        return false;
      }
      memcpy(jpg, fb->buf, fb->len);
      jpgLen = fb->len;
    } else {
      // Convert RGB565 to JPEG, parameter 80 indicates JPEG compression quality (1-100)
      if (!frame2jpg(fb, 80, &jpg, &jpgLen)) {
        esp_camera_fb_return(fb);
        return false;
      }
    }
    esp_camera_fb_return(fb); // Return frame buffer to driver

    // Construct HTTP boundary header for MJPEG stream
    headerLen = snprintf(header, sizeof(header),
                         "\r\n--%s\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                         BOUNDARY, (unsigned)jpgLen);
    return true;
  }

  // Fill data chunks into network buffer (core flow control logic)
  size_t fill(uint8_t *buffer, size_t maxLen) {
    // If there is currently no image data, try to capture a frame
    if (jpg == nullptr && !capture()) return RESPONSE_TRY_AGAIN;

    size_t written = 0;
    // 1. Send HTTP response header first
    if (headerSent < headerLen) {
      size_t n = min(maxLen, headerLen - headerSent);
      memcpy(buffer, header + headerSent, n);
      headerSent += n;
      written += n;
    }
    // 2. Send JPEG image data
    if (written < maxLen && sent < jpgLen) {
      size_t n = min(maxLen - written, jpgLen - sent);
      memcpy(buffer + written, jpg + sent, n);
      sent += n;
      written += n;
    }
    // 3. If current frame is completely sent, release memory to prepare for the next frame
    if (sent >= jpgLen && headerSent >= headerLen) release();
    return written;
  }
};

// Route callback for handling video stream requests
void handleStream(AsyncWebServerRequest *request) {
  Serial.println("Stream client connected");
  StreamState *st = new StreamState(); // Create state instance for each connected client

  char contentType[80];
  // Set Content-Type to multipart/x-mixed-replace, which is the standard format for MJPEG streams
  snprintf(contentType, sizeof(contentType),
           "multipart/x-mixed-replace;boundary=%s", BOUNDARY);

  // Use Chunked Response to avoid loading the entire image into memory at once
  AsyncWebServerResponse *response = request->beginChunkedResponse(
    contentType,
    [st](uint8_t *buffer, size_t maxLen, size_t) {
      return st->fill(buffer, maxLen); // Call fill method to populate data on demand
    });

  // Add HTTP headers to disable browser caching and allow CORS
  response->addHeader("Cache-Control", "no-cache");
  response->addHeader("Access-Control-Allow-Origin", "*");
  
  // Register disconnect callback to release memory
  request->onDisconnect([st]() {
    Serial.println("Stream client disconnected");
    delete st;
  });
  request->send(response);
}

// Define whitelist of valid control commands
static const char *VALID_CMDS[] = {"F", "B", "L", "R", "S", "O", "C", "1", "2"};

// Route callback for handling control command requests
void handleControl(AsyncWebServerRequest *request) {
  // Check if "cmd" parameter is included in the request
  if (!request->hasParam("cmd")) {
    request->send(400, "text/plain", "Missing command");
    return;
  }

  // Get parameter value
  String cmd = request->getParam("cmd")->value();
  
  // Verify if command is in the whitelist
  for (auto valid : VALID_CMDS) {
    if (cmd == valid) {
      sendToCar(cmd); // Valid command, forward to ESP32S3
      request->send(200, "text/plain", "OK");
      return;
    }
  }

  // Invalid command handling
  Serial.printf("Unknown command: %s\n", cmd.c_str());
  request->send(400, "text/plain", "Unknown command");
}

// ================= TFT Screen Driver Definitions =================
// 1.54-inch ST7789 TFT screen pin definitions
static const int TFT_SCK_PIN = 45;  // SPI Clock
static const int TFT_MOSI_PIN = 48; // SPI Master Out Slave In
static const int TFT_DC_PIN = 47;   // Data/Command selection
static const int TFT_CS_PIN = 21;   // Chip Select

// Initialize SPI bus and screen object
SPIClass tinyVisionTftSPI(FSPI);
Adafruit_ST7789 tinyVisionTft(&tinyVisionTftSPI, TFT_CS_PIN, TFT_DC_PIN, -1);
bool tinyVisionTftReady = false;

// Screen status display function
void tinyVisionTftStatus(const String &title, const String &line1,
                         const String &line2, const String &line3) {
  if (!tinyVisionTftReady) return;
  tinyVisionTft.fillScreen(ST77XX_BLACK);       // Clear screen
  tinyVisionTft.setTextWrap(false);             // Disable auto-wrapping
  tinyVisionTft.setTextSize(2);                 // Set font size
  tinyVisionTft.setTextColor(ST77XX_CYAN);      // Title color: Cyan
  tinyVisionTft.setCursor(12, 18);
  tinyVisionTft.println(title);
  tinyVisionTft.drawFastHLine(12, 44, 216, ST77XX_BLUE); // Draw a blue dividing line
  tinyVisionTft.setTextColor(ST77XX_WHITE);     // Body text color: White
  tinyVisionTft.setCursor(12, 72);
  tinyVisionTft.println(line1);
  tinyVisionTft.setCursor(12, 110);
  tinyVisionTft.println(line2);
  tinyVisionTft.setTextColor(ST77XX_GREEN);     // Status color: Green
  tinyVisionTft.setCursor(12, 148);
  tinyVisionTft.println(line3);
}

// TFT screen initialization
void tinyVisionTftInit() {
  tinyVisionTftSPI.begin(TFT_SCK_PIN, -1, TFT_MOSI_PIN, TFT_CS_PIN);
  tinyVisionTft.init(240, 240);       // Initialize 240x240 resolution
  tinyVisionTft.setRotation(2);       // Set screen rotation orientation
  tinyVisionTftReady = true;
  tinyVisionTftStatus("TinyVision", "TFT: ST7789", "Camera: Starting", "WiFi: Waiting");
  Serial.println("TFT ST7789 status screen ready");
}

// ================= Main Program Entry =================
void setup() {
  Serial.begin(115200); // Initialize USB debug serial port
  delay(500);
  Serial.println("\n================================");
  Serial.println("ESP32-S3 Smart Car");
  Serial.println("================================");
  Serial.printf("PSRAM: %u, Free Heap: %u\n", ESP.getPsramSize(), ESP.getFreeHeap());
  
  tinyVisionTftInit(); // Initialize screen
  
  // Initialize serial port for communication with ESP32S3 car control
  Serial1.begin(CAR_BAUD, SERIAL_8N1, CAR_RX_PIN, CAR_TX_PIN);
  Serial.printf("Car Serial1: TX=GPIO%d, RX=GPIO%d\n", CAR_TX_PIN, CAR_RX_PIN);
  
  setupCamera(); // Initialize camera
  tinyVisionTftStatus("TinyVision", "Camera: OK", "WiFi: Connecting", "");
  
  WiFi.begin(ssid, password); 
  WiFi.setSleep(false); // Disable Wi-Fi sleep to ensure low-latency video streaming
  Serial.print("WiFi connecting");
  tinyVisionTftStatus("TinyVision", "Camera: OK", "WiFi: Connecting", "");
  
  // Wait for Wi-Fi connection to succeed
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.printf("IP address: %s\n", WiFi.localIP().toString().c_str());
  tinyVisionTftStatus("TinyVision", "Camera: OK", "WiFi: Connected", "IP: " + WiFi.localIP().toString());
  
  // Configure Web Server routes
  // Root path returns frontend HTML page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  // Control command route
  server.on("/control", HTTP_GET, handleControl);
  // Video stream route
  server.on("/stream", HTTP_GET, handleStream);
  
  server.begin(); // Start server
  Serial.printf("HTTP server started\nOpen: http://%s\n", WiFi.localIP().toString().c_str());
  tinyVisionTftStatus("TinyVision Ready", "Camera: OK", "WiFi: Connected", "IP: " + WiFi.localIP().toString());
}

void loop() {
  // Asynchronous server handles interrupts in the background, main loop just needs to keep running
  delay(1 * 1000);
}
```

### 3.5 Experimental Verification and Expected Phenomena

#### 1. Hardware Connection Check
1. Ensure the TinyVision module is securely mounted on top of the car.
2. Check whether the serial ribbon cable between TinyVision and ESP32S3 is firmly plugged in. Confirm that **TX connects to RX, RX connects to TX**, and **GND shares a common ground**.
3. Ensure the car motor wires are correctly connected to the driver board, and the battery has sufficient charge.

#### 2. Flashing and Running Steps
1. Use a Type-C data cable to connect the ESP32S3 development board to the computer, select the correct COM port, and flash the ESP32S3 code from **Section 3.3**.
2. Connect the TinyVision module to the computer, **making sure that the `index_html.h` file is in the same directory as the code**, and flash the TinyVision code from **Section 3.4**.
3. After flashing is complete, power on the car.

#### 3. Expected Phenomena Description
- **Screen Display**: The TinyVision TFT screen will sequentially display the startup status and finally stay on the `TinyVision Ready` interface, showing the IP address assigned by your router (e.g., `192.168.1.105`).
- **Wi-Fi Connection**: Make sure your phone or tablet is connected to the **same Wi-Fi network** as the car.
- **Web Access**: Open the browser on your phone and enter the IP address displayed on the screen into the address bar.
- **Video and Control**:
  - After the web page loads, you should see the real-time video feed from the camera (there may be a 1-2 second delay).
  - Direction control buttons (Forward, Backward, Left Turn, Right Turn, Stop) and other function buttons should appear on the webpage.
  - Click the "Forward" button, and the car should move forward smoothly; click "Stop", and the car should stop immediately. When turning, the car should execute differential steering.

#### 4. Result Analysis
This experiment successfully verifies the feasibility of the dual-core architecture. Utilizing its powerful image processing capabilities and asynchronous web server, TinyVision achieves low-latency MJPEG video streaming push; meanwhile, the ESP32S3 precisely executes motion control commands through high-precision PWM and stable serial communication. Together, they complete a comprehensive IoT video car project.

### 3.6 Common Issues and Troubleshooting (FAQ)

**Q1: Compiling the TinyVision code throws an error `index_html.h: No such file or directory`?**
**A**: This is because the front-end web header file is missing. Please check your downloaded code materials package and ensure that the `index_html.h` file is placed in the same folder directory as the `.ino` or `.c` code file.

**Q2: The video stream is extremely lagging, has high latency, or frequently turns black?**
**A**:

1. **Wi-Fi Interference**: Ensure that your phone and the car are connected to the same Wi-Fi network, keep the distance reasonable, and stay away from 2.4G interference sources such as microwave ovens.
2. **Image Quality Too High**: In the TinyVision code, find `frame2jpg(fb, 80, &jpg, &jpgLen)`, and lower `80` (JPEG quality) to `50` or `40` to significantly reduce the data volume and increase the frame rate.
3. **Resolution Too High**: Change `FRAMESIZE_QVGA` (320x240) to `FRAMESIZE_QQVGA` (160x120) to further reduce bandwidth pressure.

**Q3: Clicking the web buttons does nothing, or the direction is reversed?**
**A**:

1. **No Response**: Open the ESP32S3 USB serial monitor (baud rate 115200) to check if print information like `Receive: F` appears. If not, it indicates serial communication has failed. Please check whether the TX/RX connections between TinyVision and ESP32S3 are crossed, and ensure they share a common ground.
2. **Direction Reversed**: If moving forward results in moving backward, you can swap `HIGH` and `LOW` in the `forward` function within the ESP32S3 code; or directly swap the two wires of the corresponding motor in hardware.

**Q4: The TinyVision screen keeps displaying "WiFi: Connecting" and fails to obtain an IP address?**
**A**: Check whether the `ssid` and `password` in the code match your router's Wi-Fi name and password exactly (case-sensitive). Also make sure your router is broadcasting on 2.4 GHz (the ESP32-S3 does not support 5 GHz), and that the phone is connected to that same network.
