# 4.9 Line-Tracking Car

## 4.9.1 Course Introduction

Imagine you are driving a super smart racing car, but this racing car doesn't require you to hold a steering wheel—it can steadily run along the black line on the ground all by itself! Does this sound like magic? Actually, no, this is the credit of "machine vision" (allowing machines to understand images like humans) and "logical judgment" (deciding what to do next based on what is seen). In real life, automated guided vehicles in factories and automated guided carts in supermarkets operate on similar principles. They look at the road through "eyes" (**sensors**: electronic components that can perceive the surrounding environment and convert it into electrical signals), think with a "brain" (**ESP32S3 Pro development board**: a small computer integrating a microcontroller and various interfaces), and then command the "legs" (motors) to act.

Today, we are going to string together all the knowledge we've learned before! We will use the motor driver learned in Lesson 6 and the 5-channel line tracking sensor learned in Lesson 7. We will write a smart piece of code to turn the car into a "track detective," constantly staring at the black line on the ground. If it drifts to the left, we make it turn right; if it drifts to the right, we make it turn left.

After completing this lesson, you will not only be able to make the car move, but also make it "intelligent." Congratulations, you are about to make a huge leap from "controlling a single part" to "building a complete smart system"! Ready to witness the magic? Let's get started!

## 4.9.2 Lesson Objectives

*   Correctly connect the 5-channel line tracking sensor and motor driver module to the ESP32S3 Pro development board (**Development Board**: Our core control board featuring many **pins**, which are metal interfaces used to connect various electronic components).
*   Understand the role of "if... then..." logical judgments in line tracking (e.g., if the left side sees a black line, turn right).
*   Write and upload code to make the car automatically and smoothly drive along a black track.
*   Learn to adjust the sensitivity of the car by observing data from the **Serial Monitor** (a "dialogue" window on the computer used to display text information sent back by the car).

## 4.9.3 Lesson Equipment

| Component Name        | Specification/Model                     | Qty  | Notes (Layman's Explanation)                                 |
| :-------------------- | :-------------------------------------- | :--- | :----------------------------------------------------------- |
| Main Control Board    | ESP32S3 Pro Development Board           | 1    | The core brain responsible for thinking and issuing commands |
| Line Tracking Sensor  | 5-Channel Infrared Line Tracking Module | 1    | The car's "eyes," used to recognize black and white lines on the ground |
| Expansion Board       | ESP32S3 Pro Expansion Board             | 1    | An "assistant" plugged into the development board with a built-in motor driver chip for easy wiring |
| DC Geared Motor       | TT Motor                                | 4    | Equipped with wheels, responsible for converting electrical energy into mechanical energy to make the car run |
| External Power Supply | 18650 Battery or AA Battery Box         | 1    | Provides electrical power, equivalent to the car's "lunchbox" |
| Line Tracking Map     | Black Electrical Tape + White Paper     | 1    | A simple black track providing a driving route for the car   |

## 4.9.4 Lesson Principles

### 4.9.4.1 How Do the "Eyes" of the Line Tracking Sensor See?

Remember the line tracking sensor we learned in Lesson 7? It has a row of **infrared transmitting tubes** (bulbs emitting invisible light) and **receiving tubes** (eyes receiving light) at the bottom. Simply put, it constantly asks the ground: "Are you white or black?"

*   **Encountering White Ground**: Infrared light is reflected back, the sensor receives the signal, and outputs a **High Level** (can be understood as "powered," representing the digit 1 in computers).
*   **Encountering Black Lines**: Infrared light is absorbed by the black color, very little is reflected, the sensor receives no signal, and outputs a **Low Level** (can be understood as "unpowered," representing the digit 0 in computers).

We have 5 such "eyes" arranged in a row. The middle eye is the most important because it is responsible for watching the road directly ahead.

### 4.9.4.2 How Does the "Brain" of the Car Think?

The ESP32S3 Pro development board is our commander. It checks the sensor status hundreds of times per second. Its thinking logic is very simple, just like keeping your balance when riding a bicycle:

*   **Case A**: The middle sensor sees the black line -> **Go straight** (Awesome, correct direction!)
*   **Case B**: The left sensor sees the black line -> **Turn right** (Oops, the car has drifted to the left, need to correct to the right)
*   **Case C**: The right sensor sees the black line -> **Turn left** (Oops, the car has drifted to the right, need to correct to the left)

This is called "**feedback control**" (sending the output result back to influence the current control, forming a closed loop). We don't need complex mathematical formulas; we only need simple "if... then..." logic.

### 4.9.4.3 How Do the Motors Coordinate for Steering?

To make the car turn, we don't need to turn the front wheels like a real car. We rely on "**differential steering**" (turning by running the left and right wheels at different speeds). Three levels are used, and the harder the correction, the further the line has drifted:

*   **Level 1 — gentle veer**: the inner wheel drops to half speed while the outer wheel keeps full speed.
*   **Level 2 — pivot**: the inner wheel stops completely and the car swings around it.
*   **Level 3 — spin in place**: the inner wheel reverses, so the car rotates on the spot.

For a left turn the inner wheel is the left one; for a right turn it is the right one.

## 4.9.5 Wiring Instructions

Wiring is the most critical step in the car experiment because there are many wires, making it easy to make mistakes. Please **power off** the ESP32S3 Pro development board first (unplug the USB cable and battery, **Why do this? To prevent short circuits and burning out the expensive development board while wiring!**), and then carefully connect according to the steps below.

**Detailed Pin Correspondence Table**:

| 5-Channel Line Tracking Sensor | ESP32S3 Pro Development Board/Expansion Board Pin |                         Description                          |
| :----------------------------: | :-----------------------------------------------: | :----------------------------------------------------------: |
|              VCC               |                        5V                         |          Sensor power positive, supplies 5V voltage          |
|              GND               |                        GND                        | Sensor power negative, must share a common ground with the battery negative |
|              SDA               |                        IO8                        |        I2C data line, used to transmit specific data         |
|              SCL               |                        IO9                        | I2C clock line, used to synchronize the rhythm of data transmission |

## 4.9.6 Sample Program

This program reads the five probes once per cycle, packs them into a five-bit state code, and answers with one of three levels of correction — a gentle veer, a pivot on one wheel, or a spin in place. When the line disappears completely, the car remembers which side it last saw and spins back to look for it.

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

## 4.9.7 Code Explanation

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

## 4.9.8 Experimental Phenomenon

When you upload the code to the ESP32S3 Pro development board and place the car on a white sheet of paper with a black tape track:

1.  **Initial State**: The motors stay stopped for two seconds (`START_DELAY_MS`), which gives you time to place the car on the tape.
2.  **Placed on the Line**: When you align the middle sensor of the car with the black line, the car should start **moving straight forward**.
3.  **Deviation Correction**:
    *   If you intentionally push the car slightly to the right so that the black line appears under the left sensors, the car should immediately **turn right** in an attempt to find the black line again.
    *   Conversely, if the black line appears on the right, the car will **turn left**.
    *   A small deviation only slows one wheel down, a bigger one makes the car pivot around the stopped wheel, and a shove makes it spin on the spot. Push gently first and then harder — the three levels are easy to tell apart.
4.  **Success Indicator**: The car can travel continuously along the curved black tape track without running off it. Even with mild curves in the track, it automatically adjusts its direction.

Open the **Serial Monitor** (set the **Baud Rate** to 115200; the **Baud Rate** is the "speaking speed" for communication between the computer and the car—both sides must use the same speed to understand each other). Twice a second the program prints a line such as `ABCDE=01110  state=0b1110`, which means the middle three sensors see the black line. When the car turns, the `1`s shift left or right. The print is rate-limited on purpose: sending text over USB costs time, and doing it on every cycle would slow the steering down.

## 4.9.9 Common Errors and Solutions

When beginners build a line-following car for the first time, they typically stumble into the following pitfalls. Don't worry, encountering problems is a great opportunity to learn!

**Error 1: The car keeps spinning in place and won't move forward**

*   **Cause**: The wiring for the left and right motors might be reversed, or the left/right logic in the code is inverted. For example, the code says "turn left," but actually only the left wheel turns while the right wheel stays still, causing a right turn.
*   **Solution**:
    1.  Open the Serial Monitor to observe the data. When the black line is on the left (the left side of the state code is 1), check whether the car turns right.
    2.  If it turns left (reversed), the two motor channels are swapped: either change `MOTOR_AIN / MOTOR_AEN` with `MOTOR_BIN / MOTOR_BEN` in the pin section, or swap the two plugs on the driver board.
    3.  Alternatively, physically swap the wiring of the left and right motors.

**Error 2: The car drives crookedly, dancing around (swaying wildly left and right)**

*   **Cause**: The sensitivity is too high or the speed is too fast. The car turns sharply at the slightest deviation, only to overshoot to the other side, creating an "oscillation" effect.
*   **Solution**:
    1.  Lower the value of `BASE_SPEED` in the code, for example, from 190 down to 150, to make the car run slower.
    2.  Increase the value of `time.sleep_ms()` at the end of the `while True` loop, for example, changing it from 2 to 5 or 10, to slow down the car's reaction time and give the mechanical structure a buffer.
    3.  If the rear of the car swings out on curves, lower `SPIN_SPEED` as well — it is currently 210, and 180 is often enough.

**Error 3: The car doesn't move at all, acting like a wooden figure**

*   **Cause**: The battery is dead, the motor driver's enable pin is not connected properly, or **most crucially: lacking a common ground (GND)**.
*   **Solution**:
    1.  Check the battery voltage to ensure it has power.
    2.  **Key Check**: Is the battery negative terminal connected **simultaneously** to the motor driver GND and the ESP32S3 Pro GND? This is the most easily overlooked mistake for beginners! Without a common ground, the development board's signals cannot reach the motors.
    3.  Gently spin the wheels by hand to check for resistance, ruling out mechanical jamming.

**Error 4: Sensor readings are all 1s or all 0s, unable to distinguish black from white**

*   **Cause**: The ambient light is too bright, interfering with the infrared sensors, or the sensors are positioned too high/low from the ground.
*   **Solution**:
    1.  Adjust the potentiometer on the sensor module (if available, turn it with a Phillips screwdriver) until the indicator light switches sensitively at the black-and-white boundary.
    2.  Ensure the sensors are about 1-2 centimeters away from the ground (roughly the thickness of a finger).
    3.  Avoid testing under direct sunlight (sunlight contains strong infrared radiation); indoor lighting works best.

## 4.9.10 Safety and Precautions

*   **Anti-Entanglement Warning**: The wheels spin at high speeds when the car is running. Please keep fingers, hair, and loose clothing away from the wheel axles and motor gears.
*   **Anti-Fall Warning**: Please conduct tests on an open, flat floor to prevent the car from driving off the track, falling, and damaging the development board or sensors.
*   **Electrical Safety**: If you smell a burning odor or notice the battery or motors becoming abnormally hot, immediately disconnect the battery power!
*   **Power Management**: After the experiment, make sure to turn off the power switch on the expansion board or unplug the battery case to prevent over-discharge and battery damage.