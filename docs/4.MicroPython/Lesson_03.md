### Lesson 3: Ultrasonic Sensing

#### **3.1 Introduction:**

<!-- FIGURE TODO: intro_l3.jpg — 本课场景图 -->

The car gets eyes. An HC-SR04 module measures distance by timing an echo, and a servo turns it into a scanning "neck". Three experiments build up: read a distance, follow a moving object, and dodge obstacles.

#### **3.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| HC-SR04 Ultrasonic Sensor ×1 | Servo ×1 |  |
| ![](../media/wps4.jpg) | ![](../media/wps10.jpg) |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **3.3 Experiment 1: Ultrasonic Sensor**

##### **3.3.1 Expected Behavior:**

1.  **Upload the Code**: Click the "Run" or "Upload" button in the programming software (such as Thonny or the MicroPython plugin for Arduino IDE) and wait for the progress bar to finish.
2.  **Open the Serial Monitor**: Click the "Serial Monitor" or "REPL" window in the software, and make sure the "Baud rate" in the lower right corner is set to **115200**. (*Fun fact: Baud rate is the speaking speed between the computer and the development board. Both sides must set the same speaking speed, otherwise what the other person says will turn into garbled text*).
3.  **Observe the Data**:
    *   If you place your palm about 10 cm in front of the sensor, you should see a value of around `Distance: 10 cm` displayed on the screen.
    *   Slowly move your palm away from the sensor, and the value will gradually increase.
    *   If there is no object in front (or the object exceeds 3 meters), you may see `Distance: 0 cm` or a large random number. This happens because the sound wave is not reflected back, causing a timeout.
4.  **Success Indicator**: When you move your hand and the numbers on the screen change responsively, it means your "super ears" have been successfully installed! Awesome, you are now a junior programmer!

##### **3.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# Import the Keyes_ESP32S3_4WD toolkit from the ESP32S3_4WD_Car file, which contains various functions to control the car
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module to pause and delay the program
import time

# Define the pins (telling the program which numbered interface our wires are plugged into)
TRIG_PIN = 13   # Trigger pin (Trig) connected to the IO13 interface of the development board
ECHO_PIN = 12   # Echo pin (Echo) connected to the IO12 interface of the development board

# Create an object named ultrasonic, which is equivalent to activating the sensor function
ultrasonic = Keyes_ESP32S3_4WD()

# Initialize the ultrasonic sensor, telling it that Trig and Echo are connected to pins 13 and 12 respectively
ultrasonic.Ultrasonic_init(TRIG_PIN, ECHO_PIN)

# Main loop: while True means "when the condition is true", since True is always true, the code below will repeat endlessly like a clock
while True:
    # Call the measurement function to make the sensor measure the distance once, and store the result in the distance variable
    distance = ultrasonic.Ultrasonic_measure_distance()

    # Print the measurement result through the serial port (chat window on the computer) with the unit cm (centimeters)
    print("Distance:", distance, "cm")

    # Let the program rest (wait) for 1 second before the next measurement to prevent the data from refreshing too fast for the eyes to see
    time.sleep(1)
```

##### **3.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l3_e1_flow.svg)

##### **3.3.4 Code Explanation:**

To help you fully understand this code, we will break it down piece by piece:

1.  **`from ... import ...` and `import time`**:
    This is like taking the required "tools" and "ingredients" out of the cabinet before cooking. We pulled out the special toolkit for controlling the car and the `time` tool used to manage time.
2.  **`TRIG_PIN = 13` and `ECHO_PIN = 12`**:
    This is like "labeling" the pins. The program doesn't know where your wires are plugged in initially, so we tell it: "The trigger wire is plugged into port 13, and the echo wire is plugged into port 12."
3.  **`ultrasonic = Keyes_ESP32S3_4WD()`**:
    This is "waking up" the sensor. We created an assistant named `ultrasonic` and got it ready to work.
4.  **`ultrasonic.Ultrasonic_init(...)`**:
    This is "assigning a task" to the assistant. We tell it: "You are responsible for monitoring interfaces 13 and 12."
5.  **`while True:`**:
    This is an "infinite loop". Without it, the program would finish executing once and then quit. With it, the program will keep measuring tirelessly.
6.  **`distance = ultrasonic.Ultrasonic_measure_distance()`**:
    This is the core action! It tells the assistant to measure the distance once, and the resulting number (such as 15) is placed into the "small box" (variable) called `distance` for storage.
7.  **`print(...)`**:
    This displays the number from the small box onto the computer's serial monitor so you can see it.
8.  **`time.sleep(1)`**:
    This makes the program "sleep" for 1 second. If it didn't sleep, it could measure hundreds of times per second, and the numbers on the screen would flash so fast they'd make your eyes dizzy.


#### **3.4 Experiment 2: Ultrasonic Following Car**

##### **3.4.1 Expected Behavior:**

After uploading the code, we need to check whether the car truly "sees" things.

**How to view data?** 
At the top of the programming software, find and open the **Serial Monitor** (the "dialog box" where the computer and development board chat). The **Baud rate** (the "speech speed" of the car and computer chatting) must be set to **115200** (consistent with the code, otherwise mismatched speeds are like a Chinese person listening to French—all they hear is gibberish).

You should see lines of jumping numbers displaying the current distance value, such as `Distance: 45 cm` (Current distance: 45 cm).

**Observing the car's actions:**

1.  **Away Test**: Block 40 cm in front of the ultrasonic sensor with your hand or a book. You will find the car's two wheels rotating forward to approach you.
2.  **Follow Test**: Slowly move your hand closer. When the distance is about 15–20 cm, the car should suddenly stop and stay quietly there. If you move your hand away beyond 50 cm, the car will also stop (preventing it from running away).
3.  **Avoid Test**: Continue to bring your hand closer until the distance is less than 10 cm. The car should immediately back up, trying to increase the distance between it and you.

If the car moves smoothly without strange shaking, congratulations! You have successfully built a following smart car with preliminary artificial intelligence! Give yourself a round of applause!

##### **3.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD  # Import the car-controlling "expert" (class) from the dedicated library file to get ready for work
import time  # Import the time module, like equipping the car with a watch to control waiting and delays

# Define pins (give interfaces friendly names for later use)
TRIG_PIN = 13   # Define the trigger pin number as 13, telling the car that the command to "emit ultrasonic waves" is sent from interface 13
ECHO_PIN = 12   # Define the echo pin number as 12, telling the car that the command to "receive echo" is read from interface 12

car = Keyes_ESP32S3_4WD()  # Create a car object named car, equivalent to giving the car an "ID card," so we can control it using car later

car.Ultrasonic_init(TRIG_PIN,ECHO_PIN)  # Initialize the ultrasonic sensor, telling it to use interfaces 13 and 12, and getting it ready to "see" things

# Motor pins (define the interfaces that control wheel rotation)
MOTOR_AIN = 40  # Define the left wheel (Path A) direction control pin as 40, used to determine whether the left wheel rotates forward or backward
MOTOR_AEN = 41  # Define the left wheel (Path A) speed control pin as 41, used to adjust how fast the left wheel rotates (via PWM technology)
MOTOR_BIN = 38  # Define the right wheel (Path B) direction control pin as 38, used to determine whether the right wheel rotates forward or backward
MOTOR_BEN = 21  # Define the right wheel (Path B) speed control pin as 21, used to adjust how fast the right wheel rotates

car.Motor_init(MOTOR_AIN,MOTOR_AEN,MOTOR_BIN,MOTOR_BEN)  # Initialize the motors by passing the 4 pins defined above to the car, getting the motor "muscles" ready for work

# Speed parameters (set how fast the car runs)
BASE_SPEED = 220  # Set the base driving speed to 220 (max is 255), making the car run relatively fast without getting out of control
TURN_SPEED = 220  # Set the turning speed to 220, keeping it the same speed as moving straight

# Stop motors in initial state
car.stop_motor()  # Make the car stop at the very beginning to ensure safety and prevent it from running around and crashing right after code upload

# Main loop (make the car repeat the following actions endlessly)
while True:  # Start an infinite loop; as long as power is on, the car will keep executing the code below
    # Measure distance
    distance = car.Ultrasonic_measure_distance()  # Have the ultrasonic sensor measure the distance once and store the result in the variable (data container) named "distance"

    # Print results via serial port
    print("Distance:", distance, "cm")  # Print the current distance value on the computer screen so we can observe what the car "sees"
    
    # Execute corresponding actions based on obstacle distance (start making choices)
    if distance >= 30 and distance <= 50:  # If the distance is greater than or equal to 30 cm and (and) less than or equal to 50 cm (target is at a proper following distance)
        car.forward(BASE_SPEED, BASE_SPEED)  # Make the car move forward at base speed to catch up with the target ahead
    elif (distance >= 10 and distance < 30) or distance > 50:  # Otherwise (elif), if the distance is between 10 and 30 cm (too close), or (or) greater than 50 cm (too far and lost track)
        car.stop_motor()  # Make the car stop moving and stand by in place
    elif distance < 10 and distance > 0:  # Otherwise, if the distance is less than 10 cm and greater than 0 (about to collide)
        car.back(BASE_SPEED, BASE_SPEED)  # Make the car reverse at base speed to safely avoid a collision
    time.sleep(0.1)  # Pause the program for 0.1 seconds (i.e., 100 milliseconds) to give the sensor a short break and make movements smoother, avoiding twitching caused by being overly sensitive
```

##### **3.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l3_e2_flow.svg)

##### **3.4.4 Code Explanation:**

To make sure you thoroughly understand how the smart car thinks, let's break down the code piece by piece:

1.  **"Invoking Experts" and "Getting a Watch"**:
    The first two lines of code, `from ... import ...` and `import time`, are like bringing the manual (library files) and a time manager for the smart car into our program. Without them, the car wouldn't know how to move or when to wait.
2.  **"Recognizing Interfaces" and "Getting an ID Card"**:
    Next, we use statements like `TRIG_PIN = 13` to give each interface an easy-to-remember name. Then, the line `car = Keyes_ESP32S3_4WD()` is crucial; it "clones" a virtual smart car inside the computer and names it `car`. From then on, whenever we call `car`, it knows we are talking to it.
3.  **"Initialization" (Warm-up Exercises)**:
    `car.Ultrasonic_init` and `car.Motor_init` are like having the smart car warm up before running. They tell its "eyes" (sensors) and "muscles" (motors) which interfaces they are connected to, putting them into a ready state.
4.  **"Infinite Loop" (Perpetual Motion Machine)**:
    `while True:` is a very classic structure in programming. `True` means "truth/correct", so this sentence means "as long as the condition is always true, keep looping endlessly." Because the condition is always true, the smart car will tirelessly repeat the code below until you unplug the power.
5.  **"Taking a Multiple-Choice Test" (Logical Judgment)**:
    `if` and `elif` mean "if" and "else if". The program checks the conditions one by one from top to bottom.
    *   First, look at `if`: Is the distance between 30 and 50? If so, execute `car.forward` (move forward), then skip the remaining conditions and go straight back to the beginning of the loop.
    *   If not, look at `elif`: Is the distance between 10–30, or greater than 50? If so, execute `car.stop_motor` (stop).
    *   If still not, look at the last `elif`: Is the distance less than 10? If so, execute `car.back` (move backward).
        This structure ensures that the car only executes one action at any given moment and doesn't get "schizophrenic."


#### **3.5 Experiment 3: Ultrasonic Obstacle-Avoidance Car**

##### **3.5.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **3.5.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# Import the car control class from the ESP32S3_4WD_Car library, equivalent to hiring an "assistant" who understands car control
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module to pause the program (delay), just like humans need time to react
import time

# Define the pin numbers for the ultrasonic sensor for easy future reference
TRIG_PIN = 13   # Trigger pin connected to IO13, telling the sensor to "emit"
ECHO_PIN = 12   # Echo pin connected to IO12, receiving the sensor's "returned" signal

# Create a car object named car, through which we will control the car later
car = Keyes_ESP32S3_4WD()

# Initialize the ultrasonic sensor, telling it which pins Trig and Echo are connected to
car.Ultrasonic_init(TRIG_PIN,ECHO_PIN)

# Define the pin numbers of the motor driver to control the left and right wheels
MOTOR_AIN = 40  # Channel A direction control pin (controls left wheel forward or reverse rotation)
MOTOR_AEN = 41  # Channel A PWM control pin (controls left wheel rotation speed)
MOTOR_BIN = 38  # Channel B direction control pin (controls right wheel forward or reverse rotation)
MOTOR_BEN = 21  # Channel B PWM control pin (controls right wheel rotation speed)

# Initialize the motors, telling the car assistant the 4 pins defined above
car.Motor_init(MOTOR_AIN,MOTOR_AEN,MOTOR_BIN,MOTOR_BEN)

# Define the basic driving speed parameter, ranging from 0 (stop) to 255 (full speed), set to 220 here for stability
BASE_SPEED = 220  # Basic driving speed (0-255)

# Stop the motors in the initial state to prevent the car from running around as soon as power is turned on
car.stop_motor()

# Define the pin number for servo control
SERVO_PIN = 42    # Servo signal line connected to IO42

# Initialize the servo, telling it which pin the signal line is connected to
car.Servo_init(SERVO_PIN)

# Initialize the servo to the 90-degree position, meaning the "neck" faces straight ahead
car.Servo_set_angle(90)
# Wait for 1 second to give the servo enough time to turn to 90 degrees and stabilize
time.sleep(1)

# Main loop: while True means "infinite loop", making the car constantly repeat the following actions
while True:
    # Measure the distance ahead and assign the result to the variable distance
    distance = car.Ultrasonic_measure_distance()

    # Print the result via the serial port (the communication channel between computer and development board) for easy viewing on the computer
    print("Distance:", distance, "cm")
    
    # Conditional check: if the distance ahead is less than or equal to 15 centimeters (danger encountered)
    if distance <= 15 :
        # Stop the motors immediately, apply brakes
        car.stop_motor()
        # Rotate the servo to 180 degrees, meaning the "neck" looks to the far left
        car.Servo_set_angle(180)
        # Wait for 0.3 seconds to let the servo reach position and stabilize, otherwise distance measurement will be inaccurate
        time.sleep(0.3)
        # Measure the distance on the left and save it in the leftDistance variable
        leftDistance = car.Ultrasonic_measure_distance()
        # Wait a little for 0.1 seconds to give the sensor a breathing interval
        time.sleep(0.1)

        # Rotate the servo to 0 degrees, meaning the "neck" looks to the far right
        car.Servo_set_angle(0)
        # Wait for 0.3 seconds to let the servo reach position and stabilize
        time.sleep(0.3)
        # Measure the distance on the right and save it in the rightDistance variable
        rightDistance = car.Ultrasonic_measure_distance()
        # Wait a little for 0.1 seconds
        time.sleep(0.1)
        
        # Rotate the servo to 90 degrees, returning the "neck" to the middle position facing straight ahead
        car.Servo_set_angle(90)
        
        # Conditional check: if the left distance is greater than the right distance (indicating the left side is more open)
        if leftDistance > rightDistance :
            # Control the car to turn left (left wheel moves backward, right wheel moves forward, speed is BASE_SPEED)
            car.left(BASE_SPEED, BASE_SPEED)
        # Otherwise (indicating the right side is more open, or both sides are equal)
        else :
            # Control the car to turn right (left wheel moves forward, right wheel moves backward, speed is BASE_SPEED)
            car.right(BASE_SPEED, BASE_SPEED)
        # Continue turning for 0.5 seconds, turning just about enough is fine
        time.sleep(0.5)
    # Otherwise (if the distance ahead is greater than 15 centimeters, very safe)
    else :
        # Control the car to move straight ahead (both left and right wheels rotate forward, speed is BASE_SPEED)
        car.forward(BASE_SPEED, BASE_SPEED)
    # After each loop ends, rest for 0.1 seconds to prevent the program from running too fast and leaving the sensor no time to react
    time.sleep(0.1)
```

##### **3.5.3 Flowchart:**

![Experiment 3 flowchart](./media/l3_e3_flow.svg)

##### **3.5.4 Code Explanation:**

1. **Import and Initialization Phase**:
   * Just like preparing ingredients and tools before cooking, at the beginning of the code we first `import` the car control library and time library.
   * Next, we define the **pin numbers** for various hardware connections (such as `TRIG_PIN = 13`). Defining pin numbers as variables (giving them English names) means we don't have to memorize numbers when writing code later, and it makes modifications much easier.
   * `car = Keyes_ESP32S3_4WD()` is a very crucial step. It is equivalent to waking up the "soul" of the car, allowing us to call various functions using the `car.xxx` format.

2. **Safe Startup Phase**:
   * Immediately after initializing the motors, execute `car.stop_motor()`. This is a very good programming habit! Because sometimes when code is just uploaded, motors might spin wildly due to an uncertain initial state. Braking first protects your car.

3. **Core Logic: `while True` Infinite Loop**:
   * The intelligence of the car is reflected in its ability to "observe continuously." `while True` is an infinite loop; as long as the car has power, it will repeat the process of "ranging -> judging -> acting".

4. **Obstacle Avoidance Decision Phase (`if...else`)**:
   * **Safe Condition (`else`)**: If `distance > 15`, execute `car.forward`, simple and clear.
   * **Dangerous Condition (`if distance <= 15`)**:
     * Brake first with `stop_motor()`.
     * **Why is `time.sleep(0.3)` needed?** The servo motor requires physical time to turn. If the code makes it turn to 180 degrees and measure distance immediately, the servo might still be moving halfway, and the distance measured by the ultrasound will be wrong. Therefore, it must wait to "settle down."
     * **Turning Logic**: Compare `leftDistance` and `rightDistance`. Whichever is larger indicates that the obstacle is farther away and there is more space, so the car turns toward that side (`car.left` or `car.right`).

#### **3.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Ultrasonic | Trig IO13, Echo IO12; valid range 2–300 cm |
| Follow thresholds | 10 / 30 / 50 cm (close / safe / max) |
| Avoid threshold | 15 cm |
| Pan servo | IO42; scans 0°–180° |

#### **3.7 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Ultrasonic | TRIG / ECHO | GPIO 13 / 12 | Range finding |
| Pan servo | Signal | GPIO 42 | Carries the ultrasonic |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **3.8 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **3.8.1 Experiment: Ultrasonic Sensor**

No common issues reported.

##### **3.8.2 Experiment: Ultrasonic Following Car**

As a beginner hitting the road, it's inevitable to fall into a few pits. Don't be discouraged; these are the necessary "trials" to becoming a master. If you encounter problems, use the "Pitfall Guide" below to troubleshoot:

**Pit 1: The distance displayed by the serial monitor is always 0 or a very large number (e.g., 3000+)**

*   **Cause**: Loose wiring may have prevented the signal from passing through; or Trig/Echo are connected backward; or there might be strong acoustic wave interference around, or something is blocking the front of the sensor.
*   **Solution**: Check whether pins 13 and 12 are connected correctly and plugged in tightly. Make sure there are no obstructions on the front of the sensor (the two metal cylinders that look like eyes). Try unplugging the USB cable and plugging it back in to restart the development board.

**Pit 2: The car only turns to one side, or spins in place**

*   **Cause**: The wiring polarity of one of the motors is reversed, or the control logic of the left and right motors is inconsistent (e.g., the left side moves forward, but the right side goes backward). In electronics, **HIGH level** (equivalent to turning on power, outputting high voltage) and **LOW level** (equivalent to grounding, outputting 0 voltage) determine the forward and reverse rotation of the motors.
*   **Solution**: Check the `forward` function in the code to ensure that the two direction pin level states of the left and right motors are consistent (both HIGH or both LOW). If a motor on one side still spins backward, the simplest physical solution is: power off, and swap the two wires connecting that side's motor to the driver module.

**Pit 3: The car's movements are sluggish or stuttering**

*   **Cause**: The pause time `delay(100)` in the code (Note: in this code it is `time.sleep(0.1)`) is too long, causing the car to "react a beat slow"; or the battery power is insufficient, resulting in insufficient motor **torque** ("strength" or "twist" generated when the motor rotates).
*   **Solution**: Try shortening the pause time in the code (such as `time.sleep(0.05)`) to make it react faster. If the battery voltage is low (the car runs weakly), please charge the battery or replace it with a new one.

**Pit 4: The ultrasonic sensor is severely heating up or even burning to the touch**

*   **Cause**: VCC (positive) and GND (negative) are connected backward, or connected to the wrong voltage pins, causing a short circuit.
*   **Solution**: **Cut off the power immediately!** Check whether VCC is connected to 5V and GND is connected to GND. Confirm they are not reversed. Wait for the sensor to cool down before re-checking the circuit.

**Pit 5: Code upload fails, prompting "Connection timed out" or "Board not found"**

*   **Cause**: The USB cable can only charge and cannot transmit data (many cheap cables only have charging functions); or the wrong board model or serial port (COM port, the USB interface number recognized by the computer) was selected in the software.
*   **Solution**: Switch to a USB cable confirmed to support data transmission. In the "Tools" menu of the software, re-select the correct board (ESP32S3) and the corresponding port number.

##### **3.8.3 Experiment: Ultrasonic Obstacle-Avoidance Car**

No common issues reported.

