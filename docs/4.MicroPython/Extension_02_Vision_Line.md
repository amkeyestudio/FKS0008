# 2. Vision Line-Following Car

![a4fgd5fg5ds1g](./media/a4fgd5fg5ds1g.jpg)

## 2.1 Introduction

The vision line-following smart car is a classic application project combining artificial intelligence and robotics technology.

In this project, the **TinyVision module** acts as the "eyes" of the car, responsible for capturing track images in real time and performing AI vision algorithm processing to extract the center offset and angle information of the line; the **ESP32S3 main control board** acts as the "brain" and "nervous center" of the car. After receiving data from the vision module, it calculates the target rotational speeds of the left and right wheels through motion control algorithms, thereby driving the **4WD smart car** to achieve smooth and precise automatic line-following.

## 2.2 Parts List

Parts used in this project:

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | TinyVision AI Vision Module ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/tinyvision.png) |
| Car Track ×1 |  |  |
| ![](../media/wps31.jpg) |  |  |

**⚠️The TinyVision AI vision module is not included in the FKS0008 kit and must be purchased separately. Prepare your own LEGO pieces and color items before starting — they are not supplied in the kit.**

## 2.3 Expected Behavior

- **At Power-on**: The car will remain stationary for about 1.5 seconds (the `delay` in the code).
- **Straight Driving**: When `validVal` is 5, and `offsetVal` and `angleVal` are close to 0, the car moves straight forward at a moderate speed (PWM=80).
- **Cornering**: When the car approaches a curve, `angleVal` or `offsetVal` will exceed the threshold (such as >25), and the car will automatically trigger the `right` or `left` function, smoothly negotiating the curve through the speed difference between the left and right wheels.
- **Line Loss**: If the car accidentally deviates from the track causing `validVal` to not be 5, it will move forward briefly for 0.3 seconds and then stop completely to prevent running off the track entirely.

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

## 2.5 Flowchart

![Flowchart](./media/ext4_2_flow.svg)

## 2.6 Code Explanation

See the comments in the code above.

## 2.7 Parameters

| Item | Parameter |
| --- | --- |
| Vision mode | `line` — returns offset and angle |
| Base speed | set in code; lower if overshooting |
| Vision serial | IO18 RX / IO17 TX, 9600 8N1 |

## 2.8 Wiring

Power off before touching any wire. **Common ground is mandatory.**

| Module | Pin | ESP32S3 Pro | Note |
| :-- | :-- | :-- | :-- |
| Vision module | TX / RX | IO18 / IO17 | crossed serial |
| Motors A/B | AIN/AEN, BIN/BEN | IO40/41, IO38/21 | motor library |

## 2.9 Troubleshooting

(1) The car does not react to the color/line: confirm the vision mode and crossed serial wires (TX↔RX). Check the printed result in the Serial Monitor.

(2) The gripper does not move: check the servo signal on GPIO11 and 5 V supply with a common ground.

(3) The car turns the wrong way: swap the motor plugs or flip the left/right mapping in code.
