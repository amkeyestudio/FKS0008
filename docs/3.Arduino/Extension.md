# Extension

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
int servoAngle = 140;      // Initial servo angle, at 140 degrees the football gripper is open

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
  // Set the initial angle of the servo to 140 degrees to keep the football gripper open and ready for gripping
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
    // 1. Close the football gripper to grip the item (90 degrees is the clamped state)
    myServo.write(90);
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
    myServo.write(140); // Restore to 140 degrees open state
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

1. **Power-on Initialization**: After the car is powered on, the servo rotates to 140 degrees, and the football gripper fully opens. The car remains stationary in place, and the TinyVision module camera indicator light turns on.
2. **Identifying Red Objects**: When a red object is placed directly in front of the camera, the car's football gripper rapidly closes (90 degrees) to clamp the object; then the car rotates in place to the left by about 90 degrees; next, it drives straight forward for a certain distance; upon reaching the designated position, it stops, and the football gripper opens to release the object; subsequently, the car reverses back to near the origin, rotates 90 degrees to the right to straighten the chassis, and finally stops and waits.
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

// ===== Motor pins: channel A drives the left wheel, channel B drives the right wheel =====
#define MOTOR_AIN 40  // Left wheel direction
#define MOTOR_AEN 41  // Left wheel PWM
#define MOTOR_BIN 38  // Right wheel direction
#define MOTOR_BEN 21  // Right wheel PWM

// ===== Line-following parameters =====
// On a differential drive, L+R sets the forward speed and L-R sets the turn rate.
// 235/-30 gives a sum of 205 and a difference of 265: it turns hard and still moves.
// 160/-100 gives a sum of 60, which spins on the spot and never clears a curve.
#define BASE_SPEED   130  // Straight-line base speed
#define KP           1.6  // Proportional gain; 0.4 produced only 16 of correction at offset 40
#define KD           0.4  // Derivative gain, kept low because KP is already large
#define TURN_MAX     170  // Correction limit
#define D_MAX         40  // Derivative term limit
#define INNER_MIN      0  // Inner wheel floor: it may stop but must never reverse

// ===== Sharp-turn stage: outer wheel flat out, inner wheel slightly reversed =====
#define HARD_OFFSET   35   // |offset| above this counts as a sharp turn
#define HARD_ANGLE    15   // |angle| above this counts as a sharp turn, in degrees
#define HARD_OUTER   235   // Outer wheel speed during a sharp turn
#define HARD_INNER   -30   // Inner wheel speed, a small reverse; the sum stays above 200

// ===== Line-loss search: arc first, then spin on the spot =====
#define ARC_OUTER    180   // Stage 1 outer wheel speed
#define ARC_INNER     10   // Stage 1 inner wheel speed, keeps some forward drive
#define ARC_PHASE_MS 350   // Stage 1 duration before treating the loss as real
#define SPIN_SPEED   170   // Stage 2 spin-in-place speed
#define SEARCH_DEAD    6   // Search dead zone, no turn when the last error is smaller
#define LOST_TIMEOUT 1600  // Overall search timeout, in milliseconds

// ===== Line validity =====
// The third field counts detected boxes: 5 is a full line, 4/3/2 means the line
// runs partly out of frame on a curve, below 2 means no line at all. Only 5 runs
// the PD fine tuning; 4/3/2 must go to the search branch and turn hard.
#define LINE_MIN_VALID 5

// ===== Control state =====
int lastError = 0;            // Previous offset, used by the D term and the search direction
bool hasLast = false;         // Whether lastError holds a valid sample
unsigned long lostStart = 0;  // Timestamp when the line was lost, 0 means still on track
unsigned long lastPrint = 0;  // Timestamp of the last debug print
char modeTag = 'S';           // Active stage: P=PD H=sharp A=arc R=spin X=stop

AiCam aiCam(18, 17);  // Vision module on RX=18, TX=17

// ===== Motor driver: signed speed, positive drives forward =====
// Clamp to +-255 first, then use the sign for the direction pin and the absolute
// value for the PWM duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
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

  int offset = aiCam.getLineOffset();  // Negative means left, positive means right
  int angle  = aiCam.getLineAngle();   // Negative means tilted left, positive means right
  int valid  = aiCam.getLineValid();   // 5 full line, 4/3/2 partly out of frame, below 2 lost

  int leftOut = 0;   // Actual left wheel output, mirrored to the debug log
  int rightOut = 0;  // Actual right wheel output, mirrored to the debug log

  if (valid == LINE_MIN_VALID) {
    lostStart = 0;  // Back on the line, reset the loss timer

    bool hardTurn = (abs(offset) >= HARD_OFFSET) || (abs(angle) >= HARD_ANGLE);
    int  turnDir  = (offset != 0) ? offset : angle;  // Offset first, fall back to angle

    if (hardTurn) {
      // Sharp turn: the sum of both wheels stays above 200, so the car keeps moving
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

      // A positive correction means the line is on the right: left wheel speeds up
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
    // valid != 5: assume a curve first and arc-search, spin only after it times out
    if (lostStart == 0) {
      lostStart = millis();
    }

    unsigned long lostMs = millis() - lostStart;

    if (lostMs < ARC_PHASE_MS) {
      // Stage 1: most likely the line is partly out of frame on a curve, so keep driving
      modeTag = 'A';
      if (lastError > SEARCH_DEAD) {          // Line was on the right
        leftOut  = ARC_OUTER;
        rightOut = ARC_INNER;
        driveMotors(leftOut, rightOut);
      } else if (lastError < -SEARCH_DEAD) {  // Line was on the left
        leftOut  = ARC_INNER;
        rightOut = ARC_OUTER;
        driveMotors(leftOut, rightOut);
      } else {                                // Direction unknown, drive straight
        leftOut  = BASE_SPEED;
        rightOut = BASE_SPEED;
        driveMotors(leftOut, rightOut);
      }
    } else if (lostMs < LOST_TIMEOUT) {
      // Stage 2: the arc search failed, spin on the spot to widen the scan
      modeTag = 'R';
      if (lastError > SEARCH_DEAD) {
        leftOut  = SPIN_SPEED;
        rightOut = -SPIN_SPEED;
        driveMotors(leftOut, rightOut);
      } else if (lastError < -SEARCH_DEAD) {
        leftOut  = -SPIN_SPEED;
        rightOut = SPIN_SPEED;
        driveMotors(leftOut, rightOut);
      } else {
        leftOut  = 0;
        rightOut = 0;
        stopCar();
      }
    } else {
      // Overall timeout, wait for the line to come back
      modeTag = 'X';
      stopCar();
      leftOut  = 0;
      rightOut = 0;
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
    Serial.print(" L=");
    Serial.print(leftOut);
    Serial.print(" R=");
    Serial.println(rightOut);
    lastPrint = millis();
  }

  delay(5);  // 5 ms per cycle, keeps the control period stable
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
