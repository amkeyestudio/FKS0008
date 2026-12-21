### Lesson 4: Line Tracking

#### **4.1 Introduction:**

<!-- FIGURE TODO: intro_l4.jpg — 本课场景图 -->

A black line on a white floor becomes a road the car can follow on its own. The 5-channel sensor reads the line through an I2C expander; the first experiment reads the probes, the second drives the car along the track.

#### **4.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| 5-Channel Line Tracking Sensor ×1 |  |  |
| ![](../media/wps7.jpg) |  |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **4.3 Experiment 1: 5-Channel Line Tracking Sensor**

##### **4.3.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **4.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# From the car toolkit prepared in advance (ESP32S3_4WD_Car), fetch the "magic book" specifically used to control this car (module Keyes_ESP32S3_4WD)
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module, as it contains many tools to control time, such as making the program "wait"
import time

# Create a "clone" for the car (called instantiating an object in programming), and name it line. From now on, we will command the car's line-tracking function through line
line = Keyes_ESP32S3_4WD()

# Tell the program that we want to use pin number 8 (io8) on the development board as the data line (SDA)
SDA = 8
# Tell the program that we want to use pin number 9 (io9) on the development board as the clock line (SCL)
SCL = 9

# Use the SCL and SDA pins defined just now to "wake up" the line-tracking sensor and connect it properly (this process is called initialization)
line.Line_init(SCL, SDA)

# Print a sentence in the computer's serial monitor (chat window) to tell us that the preparation work is done
print("5-channel line-tracking sensor initialization complete!")

# This is an "infinite loop" (while True), meaning that as long as power is not cut off, the indented code below will repeat indefinitely
while True:
    # Have the sensor "look" at the path once, and pack the results of the 5 probes into the 5 variables A, B, C, D, E (little data-storing boxes) respectively
    A, B, C, D, E = line.Line_get_data()

    # Print out the data in the 5 boxes A, B, C, D, E, separated by spaces, and automatically move to the next line after printing
    print(A,B,C,D,E)

    # Let the program rest for 500 milliseconds (half a second) to prevent the data from refreshing too fast for us to see clearly, and also to give the brain (CPU) a short break
    time.sleep_ms(500)
```

##### **4.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l4_e1_flow.svg)

##### **4.3.4 Code Explanation:**

To make you completely understand how the code works, let's break down the code above and explain it step by step:

1.  **Import the toolkit**: `from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD`. Just like taking out pots and pans before cooking, you need to bring the required tools before writing code. Here, we brought in the core code library that controls the car.
2.  **Import the time tool**: `import time`. We need the program to learn how to "wait," so we import the time module.

3.  **Create the car object**: `line = Keyes_ESP32S3_4WD()`. This line of code allocates a piece of space in memory specifically for storing the car's control information and tags it as `line`.
4.  **Define pin numbers**: `SDA = 8` and `SCL = 9`. We store the numbers 8 and 9 into the variables `SDA` and `SCL` respectively for later use. Why define variables? Because if we ever need to change the pins in the future, we only need to change the numbers here instead of modifying all the code below.
5.  **Initialize the sensor**: `line.Line_init(SCL, SDA)`. This line calls the `Line_init` function in the toolkit, which configures pins 8 and 9 on the development board to prepare them for I2C communication with the sensor.
6.  **Print a prompt message**: `print("5-channel line tracking sensor initialization complete!")`. This is purely for human readers so you know in the serial monitor that the program has successfully reached this point.
7.  **Start an infinite loop**: `while True:`. In robot control, we usually need the program to run continuously rather than exiting after executing once. `while True` makes the program enter a loop that it can never exit, constantly repeating the actions inside.
8.  **Read sensor data**: `A, B, C, D, E = line.Line_get_data()`. This is the core action! The program asks the sensor via the I2C line: "What do you see?" The sensor packages and sends back the status of the 5 probes, and the program splits them into 5 parts, putting them into the 5 variables A through E respectively.
9.  **Display data**: `print(A,B,C,D,E)`. Prints the 5 data points just obtained onto the computer screen so we can see them intuitively.
10.  **Delay and wait**: `time.sleep_ms(500)`. Pauses the program for 500 milliseconds. Without this line of code, the program would read and print frantically at high speed, instantly flooding the computer screen with data making it impossible to read clearly, while also wasting CPU resources.


#### **4.4 Experiment 2: Line-Tracking Car**

##### **4.4.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **4.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# ==================== Import Modules ====================
# Toolbox that drives the car hardware
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# time module for delays and the loop period
import time

# Create the car object; every command below goes through it
car = Keyes_ESP32S3_4WD()

# ==================== Line Tracking Sensor ====================
# The 5-channel module hangs on the PCF8574 expander, which talks over I2C
I2C_SCL = 9   # I2C clock line
I2C_SDA = 8   # I2C data line
car.Line_init(I2C_SCL, I2C_SDA)

# ==================== Motor Pins ====================
MOTOR_AIN = 40  # Left wheel direction
MOTOR_AEN = 41  # Left wheel speed
MOTOR_BIN = 38  # Right wheel direction
MOTOR_BEN = 21  # Right wheel speed
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)

# ==================== Speed Parameters ====================
BASE_SPEED = 190         # Straight-line speed
SPIN_SPEED = 210         # Differential speed for the sharpest turns
START_DELAY_MS = 2000    # Pause before the first move, so the car can be placed on the tape
DEBUG_INTERVAL_MS = 500  # Print ABCDE at most twice a second; set to 0 to silence

# Remember the last deviation: 0 straight, 1 line on the left, 2 line on the right
last_dir = 0

# Stop first, then wait, so the car does not jump off the table on power-up
car.stop_motor()
print("Line Tracking Start")
time.sleep_ms(START_DELAY_MS)

last_print = time.ticks_ms()

# ==================== Main Loop ====================
while True:
    # 1 means the probe sees the black line, 0 means white
    A, B, C, D, E = car.Line_get_data()

    # Pack the five probes into one 5-bit state code
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    # Three levels of correction: the further the line has drifted, the harder the turn
    if state in (0b00100, 0b01110, 0b11111):
        # Centred, wide line, or crossing: go straight
        car.drive_motors(BASE_SPEED, BASE_SPEED)
        last_dir = 0
    elif state == 0b01100:
        # Slightly left: only the inner wheel slows down
        car.drive_motors(BASE_SPEED // 2, BASE_SPEED)
        last_dir = 1
    elif state in (0b01000, 0b11100):
        # Left: pivot around the stopped left wheel
        car.drive_motors(0, BASE_SPEED)
        last_dir = 1
    elif state in (0b11000, 0b10000):
        # Far left: spin in place, left wheel reversed
        car.drive_motors(-SPIN_SPEED, SPIN_SPEED)
        last_dir = 1
    elif state == 0b00110:
        # Slightly right: only the inner wheel slows down
        car.drive_motors(BASE_SPEED, BASE_SPEED // 2)
        last_dir = 2
    elif state in (0b00010, 0b00111):
        # Right: pivot around the stopped right wheel
        car.drive_motors(BASE_SPEED, 0)
        last_dir = 2
    elif state in (0b00011, 0b00001):
        # Far right: spin in place, right wheel reversed
        car.drive_motors(SPIN_SPEED, -SPIN_SPEED)
        last_dir = 2
    elif state == 0b00000:
        # Line lost: search towards the side it was last seen on
        if last_dir == 1:
            car.drive_motors(-SPIN_SPEED, SPIN_SPEED)
        elif last_dir == 2:
            car.drive_motors(SPIN_SPEED, -SPIN_SPEED)
        else:
            car.stop_motor()
    # Any other combination is a crossing or noise: hold the previous command

    # Throttled status print, cheap enough to leave in the control loop
    if DEBUG_INTERVAL_MS and time.ticks_diff(time.ticks_ms(), last_print) >= DEBUG_INTERVAL_MS:
        print("ABCDE={}{}{}{}{}  state={}".format(A, B, C, D, E, bin(state)))
        last_print = time.ticks_ms()

    # Control period
    time.sleep_ms(2)
```

##### **4.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l4_e2_flow.svg)

##### **4.4.4 Code Explanation:**

To help you fully understand the code above, we break down the core logic and explain it in plain terms:

1.  **Import and Initialization**: Just like getting pots and pans ready before cooking, we first `import` the dedicated module for controlling the car and instantiate the car (naming it `car`). Next, we tell the car which "pins" (metal interfaces) the sensors and motors are plugged into.
2.  **Main Loop `while True:`**: This is a loop that is always true. As long as the car is not turned off, this code will execute several times a second like a heartbeat.
3.  **Reading Data `car.Line_get_data()`**: In each cycle, the car asks the sensors: "What do the 5 of you see right now?" The sensors reply with 5 numbers (0 or 1).
4.  **State Code Combination (Bitwise Operations)**:
    *   The `<<` in the code is the "left shift" operator, and `|` is the "bitwise OR" operator. Sounds intimidating? It's actually very simple!
    *   Suppose the sensors return `A=0, B=1, C=1, D=1, E=0`.
    *   The purpose of this line of code is to string these 5 independent numbers together into a 5-digit binary code, much like skewering candied haws: `01110`.
    *   This way, the car only needs to evaluate this single "state code" to know exactly where the black line is.
5.  **Logic Evaluation `if...elif...else`**: The state code selects one of eight groups, and each group sends a different pair of wheel speeds:
    *   `00100`, `01110`, `11111` — line centred, wide line, or a crossing: both wheels at `BASE_SPEED`.
    *   `01100` — slightly left: left wheel `BASE_SPEED // 2`, right wheel `BASE_SPEED`.
    *   `01000`, `11100` — further left: left wheel `0`, right wheel `BASE_SPEED`, so the car pivots around the stopped wheel.
    *   `11000`, `10000` — far left: `-SPIN_SPEED` and `+SPIN_SPEED`, a spin in place.
    *   `00110`, `00010` / `00111`, `00011` / `00001` — the exact mirror image for a line on the right.
    *   `00000` — line lost: look at `last_dir` and spin back towards the side it was last seen on.
    *   Any other combination (a crossing or noise) — hold the previous command for one cycle.
6.  **One Motor Function `car.drive_motors(left, right)`**: it replaces the four helpers `forward`, `back`, `left` and `right`. A positive value drives that wheel forward, a negative value reverses it, so `car.drive_motors(BASE_SPEED, BASE_SPEED)` is straight ahead, `car.drive_motors(0, BASE_SPEED)` pivots left, and `car.drive_motors(-SPIN_SPEED, SPIN_SPEED)` spins left on the spot.
7.  **Remembering the Side `last_dir`**: every correction also records where the line was (`1` left, `2` right, `0` straight). When all five probes suddenly read white, that memory decides which way to turn back, instead of stopping dead at the first gap in the tape.
8.  **Delay `time.sleep_ms(2)`**: the loop runs roughly 300 times a second. **Why so fast?** The car keeps rolling while the probes are read, so a slow loop means every correction arrives late and the car weaves. If yours still weaves, raise this value first (5 or 10 ms) before lowering the speed.

#### **4.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Line sensor | PCF8574 I2C at 0x20, SDA IO8 / SCL IO9 |
| Base speed | set in code; lower it if the car overshoots curves |
| Probes | 5 channels; center probe = straight ahead |

#### **4.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Line tracking (PCF8574) | SDA / SCL | GPIO 8 / 9 | I2C address 0x20 |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **4.7 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **4.7.1 Experiment: 5-Channel Line Tracking Sensor**

No common issues reported.

##### **4.7.2 Experiment: Line-Tracking Car**

No common issues reported.

