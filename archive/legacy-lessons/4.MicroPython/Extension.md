# 4.7 Extended Tutorial

Note: The Video Smart Car project (Project 4 in the Arduino extended tutorial) is Arduino-only, because the TinyVision video program is written in C/C++. The other three extended projects - Color Sorting, Vision Line-Following, and Soccer - are available in both Arduino and MicroPython versions.

> **Note**: The TinyVision AI vision module used in these projects is **not included** in the FKS0008 kit and must be purchased separately.

## Installation Diagram

![FKS0008_44](./media/FKS0008_44-1790642501780-1.png)

![4ae992e1debe12b5aef52fc67dbb6f15](./media/4ae992e1debe12b5aef52fc67dbb6f15-1790642501781-2.jpg)

## 1. Color Sorting Car

![afd4g56df1](./media/afd4g56df1.jpg)

### 1.1 Introduction

This project aims to build an intelligent color sorting smart car by leveraging the powerful color recognition features of the TinyVision module, combined with the football gripper mechanical structure of the car. The system can capture and recognize specific color targets within its field of view in real time, autonomously plan its movement trajectory based on the recognition results, and precisely deliver items of different colors to designated locations: red items are sorted to the left area, and yellow items to the right area.

---

### 1.2 Required Items

Before starting the experiment, please check and prepare the following hardware components. Reasonable selection is the basis for a successful project.

| Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Smart Car | ESP32S3 4WD Smart Car | 1 | Includes chassis, motors, battery, and main control board |
| TinyVision | AI Vision Module | 1 | The color recognition model needs to be pre-configured in the TinyVision PC software |
| Football Gripper | 4WD Car Football Gripper | 1 | Can be used to launch footballs or grip objects; must be installed at the front of the car |
| LEGO (Self-provided) | 5x7 LEGO pieces | 1 | Used to build barriers or signs for the sorting target area |
| Red & Yellow Objects (Self-provided) | Any material | 1 | Used for AI vision color recognition; dimensions must ensure the car gripper can securely hold them |

---

### 1.3 Code Explanation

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

---

### 1.4 Experimental Verification

1. **Power-on Initialization**: After the car is powered on, the servo turns to 160 degrees, and the football gripper fully opens. The car remains stationary in place, and the TinyVision module camera indicator lights up.
2. **Recognizing Red Objects**: When a red object is placed directly in front of the camera, the car's football gripper quickly closes (70 degrees) to clamp the object; the car then rotates in place to the left by about 90 degrees; next, it drives straight forward for a certain distance; upon reaching the designated location, it stops, and the football gripper opens to release the object; afterwards, the car reverses back to near the origin, rotates 90 degrees to the right to realign the car body, and finally stops and waits.
3. **Recognizing Yellow Objects**: The action flow is identical to that of the red object, but the turning direction is reversed (turns right first, then turns left to realign after releasing).
4. **No Target or Wrong Color**: The car remains stationary, and the football gripper stays open.



## 2. Vision Line-Following Car

![a4fgd5fg5ds1g](./media/a4fgd5fg5ds1g.jpg)

### 2.1 Introduction

The vision line-following smart car is a classic application project combining artificial intelligence and robotics technology.

In this project, the **TinyVision module** acts as the "eyes" of the car, responsible for capturing track images in real time and performing AI vision algorithm processing to extract the center offset and angle information of the line; the **ESP32S3 main control board** acts as the "brain" and "nervous center" of the car. After receiving data from the vision module, it calculates the target rotational speeds of the left and right wheels through motion control algorithms, thereby driving the **4WD smart car** to achieve smooth and precise automatic line-following.

### 2.2 Required Items

Before starting the experiment, please ensure you have prepared the following hardware items:

| Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :---: | :--- |
| Car | ESP32S3 4WD Car | 1 | Includes chassis, 4 DC geared motors, ESP32S3 control board, and motor driver module |
| TinyVision | AI Vision Module | 1 | Built-in AI computing power, supports multiple vision algorithms, communicates with the main control via UART |
| Car Track | Included in the ESP32S3 4WD Car Kit | 1 | Usually a black line on a white background or a white line on a black background, used to provide a line-following trajectory |

### 2.3 Code Explanation

```python
from machine import Pin
import time
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
from aicam import AiCam  # Assuming the AiCam class above is saved in aicam.py

# Initialize AiCam, camera connected to GPIO17 (TX) and GPIO16 (RX), baud rate 9600
cam = AiCam()
cam.begin(tx=17, rx=18, baud=9600)

# Set to line detection mode (you can also change it to FACE / QR / CARD / LINE)
cam.setMode(AiCam.LINE)

print("AiCam started, waiting for data...")

car = Keyes_ESP32S3_4WD()
# Define the pins for motor control (pins are the metal interfaces on the development board used to output electrical signals)
MOTOR_AIN = 40  # Define A-channel (left wheel) direction control pin as 40, which determines whether the left wheel rotates forward or backward
MOTOR_AEN = 41  # Define A-channel (left wheel) speed control pin as 41, which determines how fast the left wheel rotates
MOTOR_BIN = 38  # Define B-channel (right wheel) direction control pin as 38, which determines whether the right wheel rotates forward or backward
MOTOR_BEN = 21  # Define B-channel (right wheel) speed control pin as 21, which determines how fast the right wheel rotates

# Tell the car that the motors are connected to the 40, 41, 38, and 21 pins defined above, and initialize (start) the motors
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)
# Define speed parameters (value range is 0 to 255, 255 is the fastest, 0 is stop)
BASE_SPEED = 220  # Set the base forward speed to 220, which is relatively fast yet controllable

# Stop all motors initially to prevent the car from running around as soon as it is powered on
car.stop_motor()

while True:
    # Continuously read and parse serial data
    cam.readData()
    
    angleVal = cam.lineAngle()
    offsetVal = cam.lineOffset()
    validVal = cam.lineValid()
    if abs(angleVal) <= 25 and abs(offsetVal) <= 50 and validVal == 5:
        car.forward(80,80)
    elif angleVal > 25 or offsetVal > 50:
        car.right(80,255)
    elif angleVal < -25 or offsetVal < -50:
        car.left(255,80)
    else :
        car.forward(80,80)
        time.sleep(0.3)
        car.stop_motor()

```



### 2.4 Experimental Verification

- **At Power-on**: The car will remain stationary for about 1.5 seconds (the `delay` in the code).
- **Straight Driving**: When `validVal` is 5, and `offsetVal` and `angleVal` are close to 0, the car moves straight forward at a moderate speed (PWM=80).
- **Cornering**: When the car approaches a curve, `angleVal` or `offsetVal` will exceed the threshold (such as >25), and the car will automatically trigger the `right` or `left` function, smoothly negotiating the curve through the speed difference between the left and right wheels.
- **Line Loss**: If the car accidentally deviates from the track causing `validVal` to not be 5, it will move forward briefly for 0.3 seconds and then stop completely to prevent running off the track entirely.
