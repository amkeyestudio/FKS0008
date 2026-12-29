### Lesson 4: Servo & Motor

#### **4.1 Introduction:**

![Servo and motor car](./media/lesson_04.jpg)

This is where the car learns to move. A servo holds an exact angle; four DC motors (two per side, driven as left/right pairs through an H-bridge) drive the wheels. Master both and every later project becomes a variation of these two skills.

#### **4.2 Principle:**

![Servo angle vs. pulse width](./media/pr4_servo.svg)

A servo is a closed-loop positioning device rather than a plain motor: give it a pulse width and it turns to the matching angle and stays there. Closed loop means it senses and holds its own position — the controller never has to read the angle back.

##### **4.2.1 PWM input**

The control signal is a 50 Hz PWM with a 20 ms period. The high-level width sets the target angle: 0.5 ms for 0°, 1.5 ms for 90°, 2.5 ms for 180°, approximately linear across the travel. Equivalently, 1 ms gives 45° and 2 ms gives 135°. This lesson converts angles to a 500–2500 µs pulse; the Arduino sketches use 500–2400 µs for the pan servo (Lessons 5 and 9) and 500–2500 µs for the gripper servo (Lesson 8).

#### **4.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery holder ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| Servo ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/wps10.jpg) | ![](../media/wps20.jpg) |  |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **4.4 Experiment 1: Servo Control**

##### **4.4.1 Expected Behavior:**

After power-on, the servo first moves to the centered 90° position, then sweeps smoothly from 0° to 180° and back, repeating continuously. The motion is step-by-step rather than a single jump; changing the per-step delay makes the sweep faster or slower. Keep the servo's travel unobstructed.

![Servo control demo](./media/4-1.gif)

##### **4.4.2 Test Code:**

```python
# Take out a "magic box" (control module) named Keyes_ESP32S3_4WD from the "Car/Robot" toolkit provided by the manufacturer
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the "time" toolkit, because we need the program to "wait" and control the rhythm of time
import time

# Assign a "house number" (pin number) to the servo's signal wire. Here we choose pin 42
SERVO_PIN = 42

# Open the "magic box" just taken out and create a control object named servo
servo = Keyes_ESP32S3_4WD()

# Tell the magic box: "Please initialize (prepare) pin 42, we are going to start controlling the servo!"
servo.Servo_init(SERVO_PIN)

# Issue the first command: make the servo rotate to 90 degrees (the exact middle position) first
servo.Servo_set_angle(90)
# Pause the program for 1 second, giving the servo a little time to slowly rotate to 90 degrees and stand firmly
time.sleep(1)

# Start a magic circle of "infinite loop". As long as the power is not cut off, the code inside will keep repeating execution
while True:
    # First stage: make the angle variable start from 0, add 1 each time, all the way up to 180 (inclusive)
    for angle in range(0, 181, 1):
        # Send the current angle value to the servo, commanding it to rotate to this angle
        servo.Servo_set_angle(angle)
        # After each rotation, pause for 15 milliseconds (15/1000 of a second) to give the servo time to physically rotate for a smooth effect
        time.sleep_ms(15)

    # After reaching 180 degrees, let the servo rest (pause) here for 1 second
    time.sleep(1)

    # Second stage: make the angle variable start from 180, subtract 1 each time, all the way down to 0 (inclusive)
    for angle in range(180, -1, -1):
        # Send the current angle value to the servo, commanding it to rotate in reverse to this angle
        servo.Servo_set_angle(angle)
        # Also pause for 15 milliseconds to maintain the smooth rotation rhythm
        time.sleep_ms(15)

    # After returning to 0 degrees, let the servo rest for another 1 second, then restart the next round of the loop
    time.sleep(1)
```

##### **4.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l4_e1_flow.svg)

##### **4.4.4 Code Explanation:**

- **PWM setup**: `PWM(Pin(SERVO_PIN), freq=50)` gives a 20 ms frame — the timing a servo expects. `Pin` selects the GPIO, `PWM` generates the pulse.
- **Angle mapping**: `Servo_set_angle(angle)` clamps the input to 0–180°, converts it to a 500–2500 µs pulse (`500 + angle/180*2000`), then to a 16-bit duty (`pulse_us/20000*65535`) for `duty_u16()`.
- **Sweep**: a loop steps the angle with a small `time.sleep_ms()` per step for smooth motion.

#### **4.5 Experiment 2: Motor Driving and Speed Control**

##### **4.5.1 Expected Behavior:**

After power-on, the motors run a fixed-speed, five-step loop at full speed (255), two seconds per step:

1. Forward for 2 seconds.
2. Backward for 2 seconds.
3. Turn left in place for 2 seconds (left wheel reverses, right wheel goes forward).
4. Turn right in place for 2 seconds (left wheel goes forward, right wheel reverses).
5. Stop for 2 seconds, then repeat.

The REPL prints the current step name ("Forward", "Backward", "Turn Left", "Turn Right", "Stop") before each action.

![Motor driving demo](./media/4-2.gif)

##### **4.5.2 Test Code:**

```python
# From the file (library) named ESP32S3_4WD_Car, import the Keyes_ESP32S3_4WD toolkit, which encapsulates the complex code for controlling the robot car for us
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD

# Import the time module so that we can "pause" or "delay" the program
import time

# Create an object named car, which is equivalent to activating the imported toolkit to prepare for controlling the car
car = Keyes_ESP32S3_4WD()

# ================= Pin Definitions =================
# Next, we tell the brain (development board) which finger (pin) is responsible for which action

# Define the direction control pin for Motor A as pin 40 (controls the forward/reverse rotation of the left wheel)
MOTOR_AIN = 40  

# Define the speed control pin for Motor A as pin 41 (controls the speed of the left wheel, i.e., the PWM pin)
MOTOR_AEN = 41  

# Define the direction control pin for Motor B as pin 38 (controls the forward/reverse rotation of the right wheel)
MOTOR_BIN = 38  

# Define the speed control pin for Motor B as pin 21 (controls the speed of the right wheel, i.e., the PWM pin)
MOTOR_BEN = 21  

# Call the initialization function to pass the 4 pin numbers defined above to the car program, preparing it to use these pins
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)

# ================= Initialization and Main Loop =================

# When starting up, first make the motors stop to ensure safety first and prevent the car from running around randomly as soon as power is applied
car.stop_motor()

# Print a prompt message on the computer screen to tell us that the system is ready
print("Motor driver system initialization complete, starting operation!")

# This is an "infinite loop", meaning as long as power is not cut off, the indented code below will repeat continuously
while True:
    
    # 1. Move forward at full speed for 2 seconds
    # Print "Forward" on the screen so we can observe which step the program is currently running
    print("Forward")
    
    # Call the forward function, where the two 255s represent that both left and right wheels output maximum speed (255 is full speed)
    car.forward(255, 255)
    
    # Pause (rest) the program for 2 seconds, keeping the car moving forward for 2 seconds
    time.sleep(2)

    # 2. Move backward at full speed for 2 seconds
    # Prompt "Backward" on the screen
    print("Backward")
    
    # Call the backward function, with both left and right wheels reversing at maximum speed
    car.back(255, 255)
    
    # Keep the backward state for 2 seconds
    time.sleep(2)

    # 3. Turn left in place for 2 seconds
    # Prompt "Turn Left" on the screen
    print("Turn Left")
    
    # Call the left turn function (usually the left wheel goes backward and the right wheel goes forward to achieve in-place spinning)
    car.left(255, 255)
    
    # Keep the left turn state for 2 seconds
    time.sleep(2)

    # 4. Turn right in place for 2 seconds
    # Prompt "Turn Right" on the screen
    print("Turn Right")
    
    # Call the right turn function (usually the left wheel goes forward and the right wheel goes backward)
    car.right(255, 255)
    
    # Keep the right turn state for 2 seconds
    time.sleep(2)

    # 5. Stop for 2 seconds, preparing for the next cycle
    # Prompt "Stop" on the screen
    print("Stop")
    
    # Call the stop function to cut power to all motors and stop them
    car.stop_motor()
    
    # Rest in place for 2 seconds, then return to the beginning of the while True loop to start the next round of actions
    time.sleep(2)
```

##### **4.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l4_e2_flow.svg)

##### **4.5.4 Code Explanation:**

- **Setup**: `car = Keyes_ESP32S3_4WD()` creates the control object; `Motor_init()` binds the four motor pins (two direction, two PWM). `car.stop_motor()` brakes on startup so the car cannot lurch.
- **Motion**: `car.forward(...)`, `car.back(...)`, `car.left(...)`, `car.right(...)`, `car.stop_motor()` cover the five states. Speed is a 0–255 value; `left()`/`right()` counter-rotate the two wheels to pivot in place.

#### **4.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Pan servo | IO42; 50 Hz, pulse 500–2500 µs |
| Motor channels | A (left) IO40 / IO41, B (right) IO38 / IO21 |
| Speed range | 0–255 command range (mapped to 16-bit `duty_u16`; direction is set by the AIN/BIN pins) |

#### **4.7 Wiring:**


**⚠️Do not force a servo past its mechanical limit: stalling overheats the gears and drains the battery. Power off immediately if you hear buzzing.**
All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Pan servo | Signal | GPIO 42 | Carries the ultrasonic |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/7201.png)

![](./media/19e2b0fb-87c2-4747-a2e0-70aecfac057e-1789865026866-16.png)

![](./media/f0fa2181-9ec7-44bb-9a3a-2e99c1deae40.png)

#### **4.8 Troubleshooting:**

##### **4.8.1 Experiment: Servo Control**

(1) The servo jitters or does not move: it is stalled at a limit, or the pin is not a PWM-capable output. Keep the angle within 0–180°.

(2) The servo jerks on power-on: start at the centered 90° position rather than 0°.

For library problems (`machine.PWM` missing), see Section 5.4.

##### **4.8.2 Experiment: Motor Driving and Speed Control**

(3) A wheel spins backwards: the motor direction pins are swapped. Check the wiring in Section 2.6.

(4) The car does not move: the battery is flat, the driver GND is not tied to the board GND, or the pins are wrong. Check the common ground first.

(5) The speed is too low or uneven: raise the 0–255 speed value or charge the battery. Both wheels should get the same value for straight driving.
