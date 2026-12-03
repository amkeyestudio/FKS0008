# 4.17 Gripper Control and Grabbing

## 4.17.1 Lesson Introduction

![intro_09](./media/intro_09.jpg)

In Lesson 6 we met the servo — a small motor that can stop at an exact angle instead of spinning freely. The car has a second servo that drives the mechanical gripper on the front, and you have already seen it at work: the WiFi car in Lesson 16 opens and closes it from a web page, and the soccer car in Lesson 18 uses it to shoot a ball.

Before a gripper can grab or shoot, it has to be able to open and close on command. That is the whole goal of this lesson: drive the gripper directly with a short MicroPython program, open it, close it, and watch what happens. Once you can do that, using it as a tool in later projects is only a matter of sending the right angle at the right moment.

> **Note**: The gripper is a **standard part** of the FKS0008 car and is already fitted during assembly (see 2.8 Gripper Assembly). This lesson only exercises its movement — no disassembly is needed.

## 4.17.2 Lesson Objectives

After completing this lesson, you will be able to:

*   **Recognise the Gripper on the Car**: Understand that the two fingers are moved by one servo and that only two angles are used — 70° for closed, 160° for open.
*   **Use the Car Library**: Initialise the claw servo with `car.Claw_Servo_init()` and set its angle with `car.Claw_Servo_set_angle()`.
*   **Keep the Rest of the Car Quiet**: Stop the motors and centre the pan servo so a floating input does not make the wheels creep or the claw jitter.
*   **Write a Smooth Sweep**: Move the fingers one degree at a time with `time.sleep_ms()` instead of jumping straight to the target angle.
*   **Debug Gripper Problems**: Locate a wrong pin, a stalled servo or stripped gears from the movement and the Thonny Shell output.

## 4.17.3 Lesson Equipment

The gripper and its servo are standard parts of the car assembled in Chapter 2, so you only need the car, a USB cable and the Thonny IDE for this lesson.

| Component Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Main Control Board | ESP32S3 Pro Development Board | 1 | Core controller, runs the MicroPython program |
| Expansion Board | ESP32S3 Pro Expansion Board | 1 | Integrated with DRV8835 motor drive, carries the servo header |
| Mechanical Gripper | 3D-printed two-finger gripper | 1 | Standard part, fitted during assembly in Chapter 2 |
| Gripper Servo | 9 g servo, 180°, with cross horn | 1 | Drives the two fingers, connected to GPIO11 |
| USB Data Cable | Type-C | 1 | Powers the board and uploads the program |


## 4.17.4 Lesson Principles

### 1. How a Servo Holds an Angle

Think of a servo as an "angle housekeeper". Inside it there is a small motor, a set of reduction gears and a potentiometer that reports the current angle. You send a command — "go to 90°" — and the housekeeper compares that command with the potentiometer. If the two disagree, it runs the motor; the moment they match, it stops and holds the position, even if you gently push the horn.

The command is a **PWM** signal: a 50 Hz frame lasting 20 ms, in which the width of the HIGH pulse tells the servo which angle to hold. Roughly 0.5 ms means 0°, 1.5 ms means 90°, and 2.5 ms means 180°. The servo only reads the pulse width. The library's `Claw_Servo_set_angle()` hides the pulse calculation for us:

```python
car.Claw_Servo_init(11)
car.Claw_Servo_set_angle(70)
```

### 2. Why 70° Is Closed and 160° Is Open

The gripper has no sensor and no motor for each finger. The two fingers are linked mechanically, so one servo rotation moves both at once. Of all the angles the servo can reach, only two matter in this project:

| Angle | Fingers | Meaning |
| :--- | :--- | :--- |
| 70° | Closest together | Grip an object / shoot a ball |
| 160° | Widest open | Release an object / get ready to catch |

These two values are the calibration of this gripper, not arbitrary numbers: 70° is where the fingers meet an object at full squeeze, and 160° is where the linkage is fully unfolded. Both sit well inside the servo's 0–180° range, and that margin is deliberate — writing 0° or 180° would push the linkage past its stops and leave the gears straining against a dead point. For the same reason the program parks at 70° on power-on, and you should never force the fingers by hand while the servo is powered — switch off first if you want to check the free travel.

### 3. Keep the Motors and Pan Servo Quiet

This lesson only moves the claw, but the rest of the car still needs fixed signal levels. A floating motor input makes the B-channel wheels creep, and a floating pan signal picks up interference from the claw PWM. The program therefore stops the motors and centres the pan servo first:

```python
car.Motor_init(40, 41, 38, 21)
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)
```

This is the same motor-pin setup used by Lesson 16, with the pan servo parked at its middle position.

### 4. Sweep Instead of Jump

A direct `car.Claw_Servo_set_angle(160)` puts the fingers at 160° immediately. The jaws snap open with a "pop" and stop before a ball has had time to roll in. The program walks the angle up one degree at a time instead:

```python
for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):
    car.Claw_Servo_set_angle(angle)
    time.sleep_ms(STEP_MS)
```

Ninety-one writes at 15 ms take about 1.37 s. That slower movement is the point: it gives an object time to settle between the fingers. `time.sleep_ms(15)` spaces out the updates so the servo follows smoothly instead of jittering — it is not waiting for the servo to arrive, because the servo moves itself.

### 5. One Cycle of the Program

The loop has no branches and no sensors to read. It opens the gripper to 160°, pauses, closes it back to 70°, pauses, and repeats. The sequence is drawn in 4.17.6.

## 4.17.5 Wiring Instructions

Before wiring, power off the car. A servo has three wires; their colours vary between brands, but the functions are always the same.

**Overall idea**: give the servo power (5 V and GND) and one signal line carrying the angle commands. The signal pin used here is GPIO11.

### Detailed Wiring Table

| Servo wire | Typical colour | ESP32S3 Pro pin | Description |
| :--- | :--- | :--- | :--- |
| Signal | Orange / yellow | GPIO 11 | Carries the 50 Hz angle command |
| Power | Red | 5 V | Servo supply; 5 V gives more torque than 3.3 V |
| Ground | Brown / black | GND | **Must share a common ground** with the board |

![7201](./media/7201.png)

![PRO9](./media/PRO9.png)

> **Important**:
> 1. **Identify by colour, not by memory**: the dark wire is GND, the middle red wire is VCC, and the remaining light-coloured wire is the signal line.
> 2. **Use 5 V rather than 3.3 V**: at 3.3 V the servo may jitter or lack torque.
> 3. **Trace before powering**: follow the three wires with your finger before plugging in the USB cable.

The gripper is wired during assembly, so the table is for reference only.

## 4.17.6 Example Program

The program initialises the car, parks the motors and pan servo, attaches the claw servo, then opens and closes it in a loop. Upload `17_Gripper_Control.py` and the `ESP32S3_4WD_Car.py` library to the ESP32S3 — both files must be on the board.

```python
# Import the car control class for the ESP32S3 4WD car
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module for delays
import time

STEP_MS = 15               # Delay per degree (ms), smaller is faster
CLAW_OPEN = 160            # Claw fully open
CLAW_CLOSE = 70            # Claw closed

# Create the car object
car = Keyes_ESP32S3_4WD()

# Keep the motors still and the pan servo centred: a floating motor input makes
# the wheels creep, and a floating pan signal picks up noise from the claw PWM
car.Motor_init(40, 41, 38, 21)
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)

# Initialise the claw servo on GPIO11 and start closed
car.Claw_Servo_init(11)
car.Claw_Servo_set_angle(CLAW_CLOSE)
time.sleep(1)

# Repeatedly open and close the claw, one degree at a time
while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):       # 70 -> 160: open
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1):   # 160 -> 70: close
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

The control sequence at a glance:

![gripper_flow](./media/gripper_flow.png)

## 4.17.7 Code Explanation

To see how the program works, we break it into the following parts.

### 1. Imports and the Car Object

```python
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
import time
```

The first line borrows the car library for the ESP32S3 4WD car; the second brings in `time` for the delays. `car = Keyes_ESP32S3_4WD()` then creates the object we use to control the hardware.

### 2. Constants

```python
STEP_MS = 15               # Delay per degree (ms), smaller is faster
CLAW_OPEN = 160            # Claw fully open
CLAW_CLOSE = 70            # Claw closed
```

`STEP_MS` sets how fast the fingers sweep — a smaller value means a faster movement. `CLAW_OPEN` and `CLAW_CLOSE` are the two angles the gripper uses, so they are named once and reused everywhere.

### 3. Silence the Motors and Pan Servo

```python
car.Motor_init(40, 41, 38, 21)
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)
```

`Motor_init()` takes the four motor pins (two direction, two PWM) and `stop_motor()` holds the wheels still. `Servo_init(42)` / `Servo_set_angle(90)` park the pan servo at the centre. Without these lines the wheels would creep and the claw would jitter from a floating signal.

### 4. Claw Servo Setup

```python
car.Claw_Servo_init(11)
car.Claw_Servo_set_angle(CLAW_CLOSE)
time.sleep(1)
```

`Claw_Servo_init(11)` attaches the claw servo to GPIO11. `Claw_Servo_set_angle(CLAW_CLOSE)` parks the fingers at 70° on power-on, keeping well clear of the 0° dead point where the gears would be under load. The one-second pause lets the servo settle before the loop starts.

### 5. Opening: 70° → 160°

```python
for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):
    car.Claw_Servo_set_angle(angle)
    time.sleep_ms(STEP_MS)
```

`range(70, 161)` walks the angle from 70 up to 160 one degree at a time. Each step writes the angle and waits 15 ms, so the sweep takes roughly 1.37 s — slow enough for a ball to roll into the fingers. Set `STEP_MS` to 0 and the jaws snap open before the ball arrives.

### 6. Closing: 160° → 70°

```python
for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1):
    car.Claw_Servo_set_angle(angle)
    time.sleep_ms(STEP_MS)
```

The return sweep is the mirror image: `range(160, 69, -1)` walks down from 160 to 70 with the same write-and-wait rhythm. Closing slowly lets the object settle instead of flicking it away. Gripping force comes from the servo's stall torque, not from a "tighter" angle — writing 65° instead of 70° does not grip harder, it only drives the gears into their limit.

### 7. The Two Pauses

```python
time.sleep_ms(500)
```

Half a second at full open and another at full close make the movement easy to follow. One full cycle is 1365 + 500 + 1365 + 500 = **3730 ms**, roughly 16 open-close cycles per minute.

This lesson only checks the mechanism. Its real use comes in Lesson 16 (WiFi Car) and Lesson 18 (Soccer Smart Car), where the gripper grabs an object or shoots a ball and then moves on to the next step instead of swinging back and forth.

## 4.17.8 Experimental Results

After uploading the program, watch the gripper go through one full cycle:

1.  **Power-on**: the fingers close to 70° and hold for one second — this is `Claw_Servo_set_angle(CLAW_CLOSE)` taking effect.
2.  **Opening**: the fingers move to 160° in about 1.37 s, one degree at a time.
3.  **Full open**: the gripper pauses for half a second at 160°.
4.  **Closing**: the fingers return to 70° in about 1.37 s.
5.  **Full close**: the gripper pauses for half a second at 70°, then starts the next round.

![A-17](./media/A-17.gif)

**How to judge success**: the fingers open and close smoothly and repeatedly. If they only buzz, or move once and then stop, go through the FAQ below.

## 4.17.9 FAQ

**Issue: The fingers do not move at all after power-on**

*   **Cause**: The signal wire is not on GPIO11, or the library file is missing / outdated.
*   **Solution**: Check that the orange / yellow wire goes to GPIO11, and that `ESP32S3_4WD_Car.py` is uploaded alongside the main program. Open the Thonny Shell to see any import error.

**Issue: The wheels creep or the fingers jitter while the claw moves**

*   **Cause**: The motor inputs or pan servo signal were left floating.
*   **Solution**: Keep the `Motor_init()` / `stop_motor()` and `Servo_init(42)` / `Servo_set_angle(90)` lines at the top — they give those signals fixed levels.

**Issue: The fingers open so wide that they cannot hold anything**

*   **Cause**: 160° is the widest open position of the linkage; for a small object the jaws close too late.
*   **Solution**: Reduce `CLAW_OPEN` from 160 to about 150 — a smaller opening often grips more securely. Do not push `CLAW_CLOSE` below 65°, where the servo strains and heats up.

**Issue: The jaws snap shut with a "pop" and the ball flies away**

*   **Cause**: The degree-by-degree sweep was replaced by a direct `write`, or `STEP_MS` was set to 0.
*   **Solution**: Keep the `for` loop and a non-zero `STEP_MS`. The 1.37 s interval is what gives the ball time to roll into the fingers.

**Issue: The fingers buzz at a certain angle**

*   **Cause**: The servo is stalled against a mechanical limit.
*   **Solution**: Cut the power, move the fingers by hand to find the free travel, then pull 70° or 160° back a few degrees in the code.

## 4.17.10 Safety Tips

*   **Do Not Force the Fingers**: While the servo is powered and holding an angle, never bend the fingers by hand. This strips the plastic gears or damages the driver circuit. Check the free travel with the power off.
*   **Watch Out for Heat**: A stalled servo heats up quickly. If the servo or the linkage feels hot, disconnect the power immediately and clear the obstruction.
*   **Power Off for Wiring**: Always wire with the power disconnected, then check the three wires before powering on. A short circuit can destroy the board.
*   **Keep Clear of the Jaws**: The gripper closes with real force. Keep fingers, cables and loose clothing away from it while the program runs.
