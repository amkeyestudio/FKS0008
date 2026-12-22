# 2. Color Sorting Car

![afd4g56df1](./media/afd4g56df1.jpg)

## 2.1 Introduction

This project aims to build an intelligent color sorting car by utilizing the powerful color recognition capabilities of the TinyVision module, combined with the football gripper mechanical structure of the car. The system can capture and recognize specific color targets within its field of view in real time, autonomously plan its movement trajectory based on the recognition results, and accurately transport items of different colors to designated locations: red items are sorted to the left area, and yellow items are sorted to the right area.

## 2.2 Parts List

Parts used in this project:

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Mechanical Gripper ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps32.png) |
| TinyVision AI Vision Module ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/tinyvision.png) | ![](../media/wps20.jpg) |  |

**⚠️The TinyVision AI vision module is not included in the FKS0008 kit and must be purchased separately. Prepare your own Red & Yellow Items before starting — they are not supplied in the kit.**

**Mounting**: this project uses **Method B (frame mount)** for the TinyVision module — fit the module into the yellow frame, then fix the frame to the camera holder with four black standoffs. See [1. Module Installation](./Extension_01_Module_Installation.md) for the step-by-step pictures.

## 2.3 Expected Behavior


After power-on the gripper opens to 160° and the car waits. Place a red object in front of the camera: the gripper closes to 70° to grab it, the car turns left about 90°, drives forward to the target area, stops and releases the object, then reverses and turns back to centre. A yellow object triggers the same sequence with the directions reversed. With no target or a wrong colour, the car stays still and the gripper remains open.

![Color sorting car demo](./media/01.gif)


## 2.4 Test Code

Code file: see the resource pack for this project's source.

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

## 2.5 Flowchart

![Flowchart](./media/ext3_1_flow.svg)

## 2.6 Code Explanation

- **Vision module**: `AiCam.h` drives the TinyVision camera; `cam.setMode(COLOR)` puts it in colour-recognition mode. The module reports the detected colour over serial.
- **Actuation**: on a red result the car turns one way, on yellow the other; `myServo` (GPIO11) opens and closes the gripper to hold the item while the motors (GPIO40/41/38/21) move it to the target area.
- **Loop**: the main loop reads the camera result and maps it to a motor direction — the same drive functions used in the earlier lessons.

## 2.7 Parameters

| Item | Parameter |
| --- | --- |
| Vision mode | `color` — returns RED / YELLOW |
| Gripper | closed 70°, open 160° |
| Turn speed | 220 (0–255) |
| Vision serial | IO18 RX / IO17 TX, 9600 8N1 |

## 2.8 Wiring

Power off before touching any wire. **Common ground is mandatory.**

| Module | Pin | ESP32S3 Pro | Note |
| :-- | :-- | :-- | :-- |
| Vision module | TX / RX | IO18 / IO17 | crossed serial |
| Gripper servo | Signal | GPIO 11 | 5 V supply |
| Motors A/B | AIN/AEN, BIN/BEN | IO40/41, IO38/21 | H-bridge |

## 2.9 Troubleshooting

(1) The car does not react to the color/line: confirm the vision mode and crossed serial wires (TX↔RX). Check the printed result in the Serial Monitor.

(2) The gripper does not move: check the servo signal on GPIO11 and 5 V supply with a common ground.

(3) The car turns the wrong way: swap the motor plugs or flip the left/right mapping in code.
