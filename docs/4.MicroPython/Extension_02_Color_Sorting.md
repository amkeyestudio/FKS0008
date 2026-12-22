# 2. Color Sorting Car

![afd4g56df1](./media/afd4g56df1.jpg)

## 2.1 Introduction

This project aims to build an intelligent color sorting smart car by leveraging the powerful color recognition features of the TinyVision module, combined with the football gripper mechanical structure of the car. The system can capture and recognize specific color targets within its field of view in real time, autonomously plan its movement trajectory based on the recognition results, and precisely deliver items of different colors to designated locations: red items are sorted to the left area, and yellow items to the right area.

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

```python
from machine import Pin
import time
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
from aicam import AiCam  # Assuming the AiCam class above is saved in aicam.py

# Initialize AiCam, camera connected to GPIO17 (TX) and GPIO16 (RX), baud rate 9600
cam = AiCam()
cam.begin(tx=17, rx=18, baud=9600)

# Set to color recognition mode (you can also change it to FACE / QR / CARD / LINE)
cam.setMode(AiCam.COLOR)

print("AiCam started, waiting for data...")

car = Keyes_ESP32S3_4WD()
# Define motor control pins (pins are the metal interfaces on the development board used to output electrical signals)
MOTOR_AIN = 40  # Define direction control pin for channel A (left wheel) as 40, which determines whether the left wheel rotates forward or backward
MOTOR_AEN = 41  # Define speed control pin for channel A (left wheel) as 41, which determines how fast the left wheel rotates
MOTOR_BIN = 38  # Define direction control pin for channel B (right wheel) as 38, which determines whether the right wheel rotates forward or backward
MOTOR_BEN = 21  # Define speed control pin for channel B (right wheel) as 21, which determines how fast the right wheel rotates

# Tell the car that the motors are connected to the previously defined pins 40, 41, 38, and 21, and initialize (start) the motors
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)
# Define speed parameters (value range is 0 to 255, 255 is the fastest, 0 is stopped)
BASE_SPEED = 220  # Set the base straight-line speed to 220, which is relatively fast without losing control

# In the initial state, stop all motors to prevent the car from running around randomly when powered on
car.stop_motor()

# Assign a "house number" (pin number) to the servo signal line; here we choose pin 11
SERVO_PIN = 11   
# Tell the magic box: "Please initialize (prepare) pin 11, we are going to start controlling the servo!"
car.Servo_init(SERVO_PIN)

# Issue the first command: make the servo turn to 160 degrees first (gripper open)
car.Servo_set_angle(160)

while True:
    # Continuously read and parse serial data

    cam.flush()
    time.sleep(0.1)
    cam.readData()
    colorVal = cam.color()
    if colorVal == "RED" or colorVal == "YELLOW" :
        car.Servo_set_angle(70)
        time.sleep(0.3)
        print(colorVal)
        if colorVal == "RED":
            car.left(BASE_SPEED, BASE_SPEED)
        else :
            car.right(BASE_SPEED, BASE_SPEED)   
        time.sleep(0.3)
        car.forward(BASE_SPEED, BASE_SPEED)
        time.sleep(0.3)
        car.stop_motor()
        time.sleep(0.3)
        car.Servo_set_angle(160)
        time.sleep(0.2)
        car.back(BASE_SPEED, BASE_SPEED)
        time.sleep(0.3)
        if colorVal == "RED":
            car.right(BASE_SPEED, BASE_SPEED)
        else :
            car.left(BASE_SPEED, BASE_SPEED)
        time.sleep(0.3)
        car.stop_motor()
    else :
        car.stop_motor()
```

## 2.5 Flowchart

![Flowchart](./media/ext4_1_flow.svg)

## 2.6 Code Explanation

- **Vision module**: `from aicam import AiCam` loads the driver; `cam.setMode(AiCam.COLOR)` selects colour recognition. The module returns the detected colour over serial.
- **Actuation**: `car.Motor_init()` binds the four motor pins; a red result steers one way, yellow the other, and the gripper servo holds the item.
- **Loop**: the main loop reads the camera result and calls `car.forward()` / `car.left()` / `car.right()` accordingly.

## 2.7 Parameters

| Item | Parameter |
| --- | --- |
| Vision mode | `color` — returns RED / YELLOW |
| Gripper | closed 70°, open 160° |
| Motor speed | set in code (0–255) |
| Vision serial | IO18 RX / IO17 TX, 9600 8N1 |

## 2.8 Wiring

Power off before touching any wire. **Common ground is mandatory.**

| Module | Pin | ESP32S3 Pro | Note |
| :-- | :-- | :-- | :-- |
| Vision module | TX / RX | IO18 / IO17 | crossed serial |
| Gripper servo | Signal | GPIO 11 | library `set_angle()` |
| Motors A/B | AIN/AEN, BIN/BEN | IO40/41, IO38/21 | motor library |

## 2.9 Troubleshooting

(1) The car does not react to the color/line: confirm the vision mode and crossed serial wires (TX↔RX). Check the printed result in the Serial Monitor.

(2) The gripper does not move: check the servo signal on GPIO11 and 5 V supply with a common ground.

(3) The car turns the wrong way: swap the motor plugs or flip the left/right mapping in code.
