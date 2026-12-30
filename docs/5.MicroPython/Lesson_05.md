### Lesson 5: Ultrasonic Sensing

#### **5.1 Introduction:**

![Ultrasonic sensing car](./media/lesson_05.jpg)


*Note: the 8×16 LED matrix shown lit in the photo is fitted on the car, but this lesson's code does not drive it — the image is illustrative only.*
The car gets eyes. An HC-SR04 module measures distance by timing an echo, and a servo turns it into a scanning "neck". Three experiments build up: read a distance, follow a moving object, and dodge obstacles.

#### **5.2 Principle:**


![HC-SR04 echo time-of-flight](./media/pr5_ultrasonic.png)
- **Echo time-of-flight**: pulling `Trig` HIGH for 10 µs makes the HC-SR04 emit an ultrasonic burst. The `Echo` pin then stays HIGH for the time the sound takes to travel out, reflect off an object, and return. `ultrasonic.Ultrasonic_measure_distance()` returns the distance in centimetres from that round-trip time.
- **Distance formula**: distance = speed of sound (~340 m/s) × round-trip time ÷ 2. The library returns centimetres; readings outside 2–300 cm are unreliable (echo too weak or timed out) and are discarded.
- **Threshold control**: following and obstacle avoidance are simple feedback loops built on that one distance number. Following uses the 30–50 cm forward, 10–30 cm stop, and below 10 cm reverse bands; avoidance watches the 15 cm danger distance and scans left and right with the pan servo before choosing a direction.

#### **5.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery holder ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| HC-SR04 Ultrasonic Sensor ×1 | Servo ×1 | Geared Motor with wheel ×4 |
| ![](../media/wps4.jpg) | ![](../media/wps10.jpg) | ![](../media/wps20.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **5.4 Experiment 1: Ultrasonic Sensor**

##### **5.4.1 Expected Behavior:**

Open Thonny's REPL and move your hand in front of the sensor:

1. With a palm about 10 cm away, the REPL shows a value near `Distance: 10 cm`.
2. Moving the hand away makes the value increase.
3. With nothing in front (or beyond 3 m), it shows `0 cm` — the library returns 0 when the echo times out or is out of range.

The numbers should track your hand smoothly.

![Serial output of measured distance](./media/P5-1.jpg)

##### **5.4.2 Test Code:**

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

##### **5.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l5_e1_flow.png)

##### **5.4.4 Code Explanation:**

- **Setup**: `TRIG_PIN` (13) and `ECHO_PIN` (12) name the pins; `Ultrasonic_init()` binds them to the car library. `while True` keeps measuring.
- **Reading**: `Ultrasonic_measure_distance()` returns the distance in cm; `print()` shows it in the REPL and `time.sleep(1)` slows the readout so it is readable.

#### **5.5 Experiment 2: Ultrasonic Following Car**

##### **5.5.1 Expected Behavior:**

Open Thonny's REPL: scrolling numbers show the current distance, e.g. `Distance: 45 cm`. Then test the follow behaviour:

1. Block the sensor at about 40 cm — the wheels turn forward to approach you.
2. Move your hand closer; below about 30 cm the car stops. Move beyond 50 cm and it also stops (so it does not run away).
3. Bring your hand under 10 cm — the car backs up to increase the distance.

If the car moves smoothly without shaking, the following car works.

![Ultrasonic following car demo](./media/5-2.gif)

##### **5.5.2 Test Code:**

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

##### **5.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l5_e2_flow.png)

##### **5.5.4 Code Explanation:**

- **Thresholds**: the follow bands use literal values 30 cm (forward start), 10 cm (reverse limit), and 50 cm (upper follow limit) directly in the comparison chain. The ranging code from Experiment 1 is reused.
- **Three bands**: 30–50 cm → `car.forward`; 10–30 cm (or beyond 50) → `car.stop_motor`; 1–9 cm (`distance > 0`) → `car.back`. The `if/elif/elif` chain runs exactly one action per loop. A reading of 0 (time-out / no echo) matches none of the three branches, so the motors keep their previous state.

#### **5.6 Experiment 3: Ultrasonic Obstacle-Avoidance Car**

##### **5.6.1 Expected Behavior:**

Place the car in an open area and power on. It drives forward until something is within about 15 cm, then stops and turns the ultrasonic "head" left and right to measure both sides. It steers toward the side with more room and resumes forward driving. Keep your hands clear while it runs — the car moves on its own.

![Ultrasonic obstacle-avoidance car demo](./media/5-3.gif)

##### **5.6.2 Test Code:**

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

##### **5.6.3 Flowchart:**

![Experiment 3 flowchart](./media/l5_e3_flow.png)

##### **5.6.4 Code Explanation:**

- **Trigger**: the avoidance threshold is 15 cm here — within 15 cm the car brakes and scans; beyond it, it drives forward. Note that `distance <= 15` does not exclude `0`, so an invalid (timed-out) reading of 0 also triggers the brake-and-scan branch.
- **Scan and choose**: the servo sweeps 180° (left), 0° (right), back to 90°. Each turn waits 300 ms so the servo settles before measuring; the car turns toward the side with more room.
- **Safe start**: `car.stop_motor()` and a centered servo on startup prevent a lurch. Ranging reuses Experiment 1's function.

#### **5.7 Parameters:**

| Item | Parameter |
| --- | --- |
| Ultrasonic | Trig IO13, Echo IO12; valid range 2–300 cm |
| Follow thresholds | 10 / 30 / 50 cm (close / safe / max) |
| Avoid threshold | 15 cm |
| Pan servo | IO42; scans 0°–180° |

#### **5.8 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Ultrasonic | TRIG / ECHO | GPIO 13 / 12 | Range finding |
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

![](./media/19e2b0fb-87c2-4747-a2e0-70aecfac057e-1789868448953-24.png)

![](./media/f0fa2181-9ec7-44bb-9a3a-2e99c1deae40.png)

#### **5.9 Troubleshooting:**

##### **5.9.1 Experiment: Ultrasonic Ranging**

(1) The REPL value is always 0 or a huge number: an invalid reading is filtered to 0, or the sensor is out of the 2–300 cm range. Check the wiring and face a flat surface.

(2) The distance jumps around: the sensor is interfered with or the object is angled. Keep it still and face a hard, flat object.

(3) The value never changes: Trig/Echo are swapped or disconnected. Trig = GPIO13, Echo = GPIO12.

For library or REPL problems, see Chapter 5, Section 5.5 (`00_Introduction.md`).

##### **5.9.2 Experiment: Ultrasonic Following Car**

(4) The car does not follow: check the three bands — 30–50 cm forward, 10–30 cm stop, under 10 cm back. Thresholds must match the code. The back-up branch uses `distance > 0`, so a timed-out reading of 0 is excluded and does not make the car reverse.

##### **5.9.3 Experiment: Ultrasonic Avoidance Car**

(5) The car stops or turns when there is no obstacle: an invalid reading returns 0, and this experiment's condition `distance <= 15` does not exclude 0, so a timed-out reading is treated as a near obstacle and makes the car brake and scan left and right. Check the wiring and aim the sensor at a flat surface; prop the car up while testing.

(6) The car crashes instead of avoiding: the reading never drops below 15 cm, or the servo does not sweep. Check the sensor and servo.

(7) It turns the wrong way: the code turns toward the side with the *larger* distance (more room). Swap the comparison if your layout differs.

(8) The servo jitters: it is stalled at a limit, or measuring happens before it settles. Keep the 300 ms waits after each turn.
