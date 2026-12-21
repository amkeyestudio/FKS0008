### Lesson 6: Servo & Motor

#### **6.1 Introduction:**

<!-- FIGURE TODO: intro_l6.jpg — 本课场景图 -->

This is where the car learns to move. A servo holds an exact angle; two DC motors drive the wheels through an H-bridge. Master both and every later project becomes a variation of these two skills.

#### **6.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| Servo ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/wps10.jpg) | ![](../media/wps20.jpg) |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **6.3 Experiment 1: Servo Control**

##### **6.3.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **6.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **6.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l6_e1_flow.svg)

##### **6.3.4 Code Explanation:**

To make it clearer how the code works, we break down the core logic:

1.  **Module Import and Initialization**:
    *   `from machine import Pin, PWM`: Import hardware control modules. `Pin` is used to specify the pin (telling the system which metal pin we want to use), and `PWM` is used to generate pulse signals.
    *   `servo = PWM(Pin(SERVO_PIN), freq=50)`: Configure GPIO42 as a PWM output and strictly set the frequency to 50Hz (20ms period), which is the basis for the servo to recognize signals.
2.  **Angle Mapping Function `set_angle(angle)`**:
    *   **Boundary Protection**: First, use an `if` statement to limit the input angle between 0 and 180 degrees to prevent incorrect commands from damaging the hardware.
    *   **Pulse Width Calculation**: Use the linear formula `pulse_us = 500 + (angle / 180) * 2000` to convert the angle into a target pulse width of 500~2500 microseconds.
    *   **Duty Cycle Conversion**: The 16-bit PWM maximum value of the ESP32 is 65535. Convert the microsecond-level pulse width into a duty cycle value that the chip can understand via `duty = int(pulse_us / 20000 * 65535)`, and finally output the signal via `servo.duty_u16(duty)`.
3.  **Smooth Motion Control**:
    *   In the main loop, use `for angle in range(...)` to gradually change the angle value.
    *   After each angle change, add a `time.sleep_ms(15)` delay. These 15 milliseconds are crucial as they give the servo time to physically rotate. If the delay is removed, the servo will instantly jump to the final position instead of achieving a "smooth scanning" effect.


#### **6.4 Experiment 2: Motor Driving and Speed Control**

##### **6.4.1 Expected Behavior:**

After uploading the code and connecting the external power supply, please observe your motor (or car):

1.  **Smooth Forward Movement**: After receiving the command, the motor starts to accelerate very smoothly from a standstill and rotates (forward). You will hear the motor sound gradually getting louder. After the acceleration is complete, it maintains full-speed rotation for about 1 second.
2.  **Smooth Backward Movement**: Next, the motor smoothly decelerates until it stops, then seamlessly starts smooth reverse acceleration, backing up at full speed for about 0.6 seconds.
3.  **Differential Steering**: Subsequently, the car demonstrates turning left in place (left wheel reverse, right wheel forward) for 2 seconds, followed by turning right in place for 2 seconds. At this point, the car rotates rapidly around its center point.
4.  **Cyclic Pause**: After completing all actions, the motor completely stops for 2 seconds, and then repeats the entire process described above.

If you open the **Serial Monitor (a window on the computer used to display text information sent back by the development board)** (with the **Baud Rate (speed of data transmission)** set to 115200), you will see the program print out current status prompts such as "Forward", "Backward", "Turn Left", etc., which helps you confirm which step the program is currently running.

**Awesome! If you see the motor running smoothly at this rhythm, congratulations! You have successfully controlled real mechanical power!**

##### **6.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **6.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l6_e2_flow.svg)

##### **6.4.4 Code Explanation:**

Let's break down this code to see how it commands our "mighty worker." Don't be intimidated by the length of the code; let's divide it into a few chunks:

1.  **The "Call for Helper" Stage (Import and Initialization)**:
    *   `from ... import ...` and `car = ...`: Just like buying a set of Lego blocks, these two steps involve taking the blocks out of the box and assembling the base. We bring in a specialized "toolkit" to control this car and name it `car`.
2.  **The "Recognize Fingers" Stage (Pin Definitions)**:
    *   `MOTOR_AIN = 40` and the other four lines: The brain (development board) has many "fingers" (pins), and we must clearly tell it that finger number 40 is responsible for the left wheel's direction, and 41 is responsible for the left wheel's speed. This prevents it from giving messy commands.
    *   `car.Motor_init(...)`: Formally hands over the list of recognized fingers to the car program, completing "pre-job training."
3.  **The "Safe Start" Stage (Initial State)**:
    *   `car.stop_motor()`: Hits the brakes right at the beginning. Why? Because just in case the motors were still spinning when the power was last cut off, or to prevent the car from suddenly darting forward and startling you when power is first applied, stopping first is the safest option.
    *   `print(...)` : Broadcasts a message on the computer telling you "I am ready."
4.  **The "Infinite Loop" Stage (Main Loop)**:
    *   `while True:`: This is a magic instruction meaning "repeat the things below forever." As long as the battery has power, the car will continuously loop through this set of actions.
    *   `car.forward(255, 255)`: `255` is the maximum value for speed (like pressing the gas pedal all the way down). This line of code makes the left and right wheels move forward at full speed.

    *   `time.sleep(2)`: Let time "fly" for 2 seconds. During these 2 seconds, the car keeps its current action unchanged.
    *   The subsequent moving backward, turning left, turning right, and stopping follow the exact same logic: perform an action first, then maintain it for a period of time. By changing the combinations of speed and direction of the left and right wheels, various fancy actions are achieved!

#### **6.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Pan servo | IO42; 50 Hz, pulse 500–2500 µs |
| Motor channels | A (left) IO40 / IO41, B (right) IO38 / IO21 |
| Speed range | −255 to +255 (negative reverses, 0 stops) |

#### **6.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Pan servo | Signal | GPIO 42 | Carries the ultrasonic |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **6.7 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **6.7.1 Experiment: Servo Control**

(1) The servo keeps twitching, or makes a "clucking" sound, but does not rotate.

*   **Cause**: Usually caused by insufficient power supply. The USB power supply of the ESP32S3 Pro may cause voltage fluctuations when driving the servo, or the servo load is too large.
*   **Solution**: Check if the red wire is indeed connected to 5V. If it still twitches, try reducing the rotation angle range (e.g., only rotating from 30 degrees to 150 degrees) to avoid the limit positions at both ends of the servo where internal resistance is usually highest.

(2) The servo only rotates in one direction and does not return.

*   **Cause**: The loop logic in the code might be reversed, or the `for` loop for reverse rotation was omitted when modifying the code. Additionally, if you are using a 360-degree continuous rotation servo, it lacks angle feedback and can only control direction and speed, making automatic return impossible.
*   **Solution**: Check whether the code has a reverse loop logic like `range(180, -1, -1)`. Confirm that you are using a 180-degree standard servo rather than a 360-degree servo.

(3) An error occurs when uploading the code.

*   **Cause**: If you are using MicroPython code, it might be because the development board hasn't had the MicroPython firmware flashed, or the wrong serial port (the communication channel between the computer and the development board) / board model was selected in the IDE (Integrated Development Environment, the software used for writing code).
*   **Solution**: Confirm that the MicroPython firmware has been correctly flashed to the development board. Check whether the serial port selection in the IDE (for example, Thonny's **Run → Configure interpreter...**) is correct, ensuring no other program is occupying the serial port. Also make sure the `ESP32S3_4WD_Car.py` library has been uploaded to the board's `/lib` directory, because `Servo_init()` and `Servo_set_angle()` come from it.

(4) The servo stops halfway, or the angle is incorrect.

*   **Cause**: Different brands and batches of servos may have slight differences in the physical limits of their internal potentiometers. The fixed 500~2500 microsecond pulse width in the code may not completely match your servo.
*   **Solution**: You can fine-tune the minimum and maximum values of `pulse_us` in the code (e.g., changing them to 600~2400 microseconds) for personalized calibration until the servo can perfectly cover 0~180 degrees without gear slipping.

(5) Beginner-exclusive pitfall - Wires plugged backward or into the wrong pins.

*   **Cause**: Pushing the jumper wires in too hard caused misalignment, or misreading the pin numbers (e.g., mistaking GPIO42 for GPIO24).
*   **Solution**: Cut off the power! Re-verify the "Wiring Instructions" table, checking wire by wire. Remember the mantra: "Brown/Black to ground (GND), Red to power (5V), Orange/Yellow to signal (GPIO42)."

(6) Beginner-exclusive pitfall - Not saving the code or not clicking "Run" before checking the results.

*   **Cause**: After modifying the code, you directly unplugged/plugged in the power or forgot to click the "Run/Download" button in the software, which means the old code is still running on the development board.
*   **Solution**: Form a good habit: every time you modify the code, click "Save" first, then click "Run" or "Download to development board". Wait until the software prompts "Success" before observing the servo's movement.

##### **6.7.2 Experiment: Motor Driving and Speed Control**

No common issues reported.

