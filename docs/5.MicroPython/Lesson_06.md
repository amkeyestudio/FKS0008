### Lesson 6: Line Tracking

#### **6.1 Introduction:**

![Line tracking car](./media/lesson_06.jpg)


*Note: the 8×16 LED matrix shown lit in the photo is fitted on the car, but this lesson's code does not drive it — the image is illustrative only.*
A black line on a white floor becomes a road the car can follow on its own. The 5-channel sensor reads the line through an I2C expander; the first experiment reads the probes, the second drives the car along the track.

#### **6.2 Principle:**


![Infrared reflection and line tracking](./media/pr6_line_tracking.png)
- **Infrared reflectivity**: each probe pairs an IR emitter with a receiver. A white surface reflects the infrared light back (logic HIGH); a black line absorbs it (logic LOW). Five probes therefore report a 5-bit pattern describing where the line sits under the sensor.
- **I2C I/O expansion**: the PCF8574 is an 8-bit I/O expander at I2C address `0x20`. It turns two wires (`SDA`/`SCL`) into eight digital inputs, so all five probe states can be read over I2C with `Line_init(SCL, SDA)` and `Line_get_data()`.
- **Pattern-to-action mapping**: in Experiment 2 the code packs the five probe readings (1 = black line) into a 5-bit `state` and switches on it — centre probe on the line means straight, an off-centre pattern slows or reverses the inner wheel to steer, and `00000` (line lost) keeps turning toward the side where the line was last seen.

#### **6.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery holder ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| 5-Channel Line Tracking Sensor ×1 | Geared Motor with wheel ×4 | Car Track ×1 |
| ![](../media/wps7.jpg) | ![](../media/wps20.jpg) | ![](../media/wps31.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **6.4 Experiment 1: 5-Channel Line Tracking Sensor**

##### **6.4.1 Expected Behavior:**

Open Thonny's REPL and hold the sensor over a black line: the corresponding probe prints **1** (line detected), while probes over white print **0**. Move the sensor across the line and watch all five readings change. The values are read over I2C at address 0x20 and returned by `Line_get_data()` with inversion already applied.

![Serial output of the five line-tracking probes](./media/P6-1.jpg)

##### **6.4.2 Test Code:**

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

##### **6.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l6_e1_flow.png)

##### **6.4.4 Code Explanation:**

- **Library and pins**: `Keyes_ESP32S3_4WD` provides `Line_init()` and `Line_get_data()`. SDA = GPIO8, SCL = GPIO9; `time` supplies delays.
- **Reading**: `Line_get_data()` returns the five probe values in one call over I2C, already inverted so `1` means a black line and `0` means white; this sketch prints them directly.

#### **6.5 Experiment 2: Line-Tracking Car**

##### **6.5.1 Expected Behavior:**

Place the car on a black line on white paper. It stays stopped for about 2 seconds (`START_DELAY_MS`) so you can place it on the line, then drives forward along the line; if the line curves under the left probes the car steers left, and under the right probes it steers right. With no line detected it keeps turning toward the side where the line was last seen (or stops if no side was recorded yet). The car should follow a gentle curve without leaving the track.

![Line-tracking car demo](./media/6-2.gif)

##### **6.5.2 Test Code:**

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

##### **6.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l6_e2_flow.png)

##### **6.5.4 Code Explanation:**

- **State code**: the five probe values combine into a 5-bit number with `<<` (left shift) and `|` (bitwise OR), e.g. `01110` means the three centre probes see black.
- **Actions**: `if/elif` matches the pattern and calls `car.drive_motors()` with signed left/right speeds, or `car.stop_motor()` when the line is lost and `last_dir` is 0. `BASE_SPEED` (190) sets the straight speed, `SPIN_SPEED` (210) sets the sharpest turns, and `time.sleep_ms(2)` paces the loop.

#### **6.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Line sensor | PCF8574 I2C at 0x20, SDA IO8 / SCL IO9 |
| Base speed | set in code; lower it if the car overshoots curves |
| Probes | 5 channels; center probe = straight ahead |

#### **6.7 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Line tracking (PCF8574) | SDA / SCL | GPIO 8 / 9 | I2C address 0x20 |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/19e2b0fb-87c2-4747-a2e0-70aecfac057e-1789865892220-22.png)

![](./media/f0fa2181-9ec7-44bb-9a3a-2e99c1deae40.png)

#### **6.8 Troubleshooting:**

##### **6.8.1 Experiment: 5-Channel Line Tracking Sensor**

(1) All probes read the same value, or nothing changes: SDA/SCL are swapped or the I2C address is wrong. SDA = GPIO8, SCL = GPIO9, address 0x20.

(2) A black line reads 0: `Line_get_data()` returns 1 for black and 0 for white; check the probe wiring and the I2C address (0x20).

For library problems (`ImportError`), see Section 5.4.

##### **6.8.2 Experiment: Line-Tracking Car**

(3) The car does not follow the line: place the probes over the black line at power-on and check the sensor readings from Experiment 1.

(4) It overshoots or wobbles on curves: `BASE_SPEED` (190) is too high. Lower it first.

(5) It stops when the line disappears: `00000` should keep the last turning direction. Check the pattern branches in the loop.

(6) The car jerks or drives backwards: motor pins are reversed. See Section 2.6.
