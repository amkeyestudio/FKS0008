# 3.17 Gripper Control and Grabbing

## 3.17.1 Lesson Introduction

![intro_09](./media/intro_09.jpg)

In Lesson 6 we met the servo — a small motor that can stop at an exact angle instead of spinning freely. We used one on the ultrasonic pan. The car has a second servo that drives the mechanical gripper on the front, and you have already seen it at work: the WiFi car in Lesson 16 opens and closes it from a web page, and the soccer car in Lesson 18 uses it to shoot a ball.

Before a gripper can grab or shoot, it has to be able to open and close on command. That is the whole goal of this lesson: drive the gripper directly with a short sketch, open it, close it, and watch what happens. Once you can do that, using it as a tool in later projects is only a matter of sending the right angle at the right moment.

> **Note**: The gripper is a **standard part** of the FKS0008 car and is already fitted during assembly. This lesson only exercises its movement — no disassembly is needed.

## 3.17.2 Lesson Objectives

After completing this lesson, you will be able to:

*   **Recognise the Gripper on the Car**: Understand that the two fingers are moved by one servo and that only two angles are used — 70° for closed, 160° for open.
*   **Use the ESP32Servo Library**: Set up a 50 Hz signal with a 500–2500 µs pulse range and attach the servo to GPIO11.
*   **Reserve Hardware Timers**: Know why all four `ESP32PWM` timers must be allocated before `attach()`.
*   **Write a Smooth Sweep**: Move the fingers one degree at a time instead of jumping straight to the target angle.
*   **Debug Gripper Problems**: Locate a wrong pin, a stalled servo or stripped gears from the movement and the Serial output.

## 3.17.3 Lesson Equipment

The gripper and its servo are standard parts of the car assembled in Chapter 2, so you only need the car and a USB cable for this lesson.

| Component Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Main Control Board | ESP32S3 Pro Development Board | 1 | Core controller, runs the sketch |
| Expansion Board | ESP32S3 Pro Expansion Board | 1 | Integrated with DRV8835 motor drive, carries the servo header |
| Mechanical Gripper | 3D-printed two-finger gripper | 1 | Standard part, fitted during assembly in Chapter 2 |
| Gripper Servo | 9 g servo, 180°, with cross horn | 1 | Drives the two fingers, connected to GPIO11 |
| USB Data Cable | Type-C | 1 | Powers the board and uploads the sketch |


## 3.17.4 Lesson Principles

### 1. How a Servo Holds an Angle

Think of a servo as an "angle housekeeper". Inside it there is a small motor, a set of reduction gears and a potentiometer that reports the current angle. You send a command — "go to 90°" — and the housekeeper compares that command with the potentiometer. If the two disagree, it runs the motor; the moment they match, it stops and holds the position, even if you gently push the horn.

The command is a **PWM** signal: a 50 Hz frame lasting 20 ms, in which the width of the HIGH pulse tells the servo which angle to hold. Roughly 0.5 ms means 0°, 1.5 ms means 90°, and 2.5 ms means 180°. The servo does not care how the pulse is generated — it only reads its width.

```cpp
clawServo.setPeriodHertz(50);               // one 20 ms frame
clawServo.attach(CLAW_SERVO_PIN, 500, 2500); // pin, min pulse, max pulse (us)
```

`attach()` takes three arguments here: the signal pin, the shortest pulse and the longest pulse. In Lesson 6 we called `attach()` with the pin alone and let the library use its default 544–2400 µs range. Passing **500–2500 µs** explicitly gives this servo a slightly wider travel; whether the extra degrees are useful depends on the mechanical travel of the gripper.

### 2. Why 70° Is Closed and 160° Is Open

The gripper has no sensor and no motor for each finger. The two fingers are linked mechanically, so one servo rotation moves both at once. Of all the angles the servo can reach, only two matter in this project:

| Angle | Fingers | Meaning |
| :--- | :--- | :--- |
| 70° | Closest together | Grip an object / shoot a ball |
| 160° | Widest open | Release an object / get ready to catch |

These two values are the calibration of this gripper, not arbitrary numbers: 70° is where the fingers meet an object at full squeeze, and 160° is where the linkage is fully unfolded. Both sit well inside the servo's 0–180° range, and that margin is deliberate — writing 0° or 180° would push the linkage past its stops and leave the gears straining against a dead point. For the same reason the sketch parks at 70° on power-on, and you should never force the fingers by hand while the servo is powered — switch off first if you want to check the free travel.

### 3. Reserve the Timers Before `attach()`

The `ESP32Servo` library generates its pulses with the ESP32's hardware timers. The chip has four of them, and the motor PWM (LEDC) can claim them first if the servo library does not ask for them. The sketch therefore reserves all four in `setup()`:

```cpp
ESP32PWM::allocateTimer(0);
ESP32PWM::allocateTimer(1);
ESP32PWM::allocateTimer(2);
ESP32PWM::allocateTimer(3);
```

Skip these lines and the servo may jitter, or not move at all. Lesson 16, which drives two servos and four motors at once, relies on the same rule.

### 4. Sweep Instead of Jump

A direct `clawServo.write(160)` puts the fingers at 160° immediately. The jaws snap open with a "pop" and stop before a ball has had time to roll in. The sketch walks the angle up one degree at a time instead:

```cpp
for (int pos = 70; pos <= 160; pos += 1) {
  clawServo.write(pos);
  delay(STEP_DELAY);
}
```

Ninety-one writes at 15 ms take about 1.37 s. That slower movement is not a limitation — it is the point. It gives an object time to settle between the fingers. The `delay()` is **not** waiting for the servo to arrive (the servo moves itself); it spaces out the PWM updates so the servo can follow them smoothly instead of jittering.

### 5. One Cycle of the Program

The loop has no branches and no sensors to read. It opens the gripper to 160°, pauses, closes it back to 70°, pauses, and repeats. The sequence is drawn in 3.17.6.

## 3.17.5 Wiring Instructions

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

## 3.17.6 Example Program

The sketch attaches the gripper servo, sets it to 70°, then opens and closes it in a loop. Before compiling, install the `ESP32Servo` library in the Arduino IDE (Tools → Manage Libraries → search `ESP32Servo`); without it the compiler reports "ESP32Servo.h: No such file or directory".

```cpp
#include <ESP32Servo.h>

const int CLAW_SERVO_PIN = 11; // Gripper servo signal
const int STEP_DELAY     = 15; // Delay per degree (ms), smaller is faster

Servo clawServo;

void setup() {
  Serial.begin(115200);

  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 50 Hz, pulse width 500~2500 µs
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);

  // Initial 70°
  clawServo.write(70);
  Serial.println("Gripper servo started, opening and closing repeatedly between 70° and 160°...");
  delay(1000);
}

void loop() {
  // 70° → 160°
  for (int pos = 70; pos <= 160; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 160° → 70°
  for (int pos = 160; pos >= 70; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```



## 3.17.7 Code Explanation

To see how the sketch works, we break it into the following parts.

### 1. The Library and the Servo Object

```cpp
#include <ESP32Servo.h>
Servo clawServo;
```

The first line borrows the ESP32 servo library, which hides the low-level timer and pulse code. The second line creates an object named `clawServo` — the software handle for the physical servo. You can rename it, as long as the name is used consistently afterwards.

### 2. Pin and Speed Constants

```cpp
const int CLAW_SERVO_PIN = 11; // Gripper servo signal
const int STEP_DELAY     = 15; // Delay per degree (ms), smaller is faster
```

`CLAW_SERVO_PIN` is 11 because the gripper servo sits on GPIO11 on this car. (The pan servo in Lesson 6 uses GPIO42.) `STEP_DELAY` controls how fast the fingers sweep: a smaller value means a faster movement.

### 3. Timer Allocation

```cpp
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
```

These four lines sit at the top of `setup()`. They reserve the chip's four hardware timers for the servo library before anything else can take them. Without this step the motor PWM may win the race and the servo will jitter or stay still.

### 4. Servo Setup

```cpp
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);
  clawServo.write(70);
```

`setPeriodHertz(50)` selects a 20 ms frame. `attach()` binds the servo to GPIO11 and sets the pulse range to 500–2500 µs. `write(70)` parks the fingers at the closed position on power-on, keeping well clear of the 0° dead point where the gears would be under load. After a one-second pause, `loop()` takes over.

### 5. Opening: 70° → 160°

```cpp
  for (int pos = 70; pos <= 160; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
```

This is the classic one-degree-at-a-time loop: `pos` starts at 70, each round adds 1, and the loop stops after 160. Each `write()` is followed by a 15 ms delay, so the sweep takes roughly 1.37 s — slow enough for a ball to roll into the fingers. Set `STEP_DELAY` to 0 and the jaws snap open before the ball arrives.

### 6. Closing: 160° → 70°

```cpp
  for (int pos = 160; pos >= 70; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
```

The return sweep is the mirror image: `pos` runs from 160 down to 70 with the same `write()` and `delay(STEP_DELAY)` each round. Closing slowly lets the object settle instead of flicking it away. Gripping force comes from the servo's stall torque, not from a "tighter" angle — writing 65° instead of 70° does not grip harder, it only drives the gears into their limit.

### 7. The Two Pauses

```cpp
  delay(500); // Pause 0.5 s
```

Half a second at full open and another at full close make the movement easy to follow. One full cycle is 1365 + 500 + 1365 + 500 = **3730 ms**, roughly 16 open-close cycles per minute.

This lesson only checks the mechanism. Its real use comes in Lesson 16 (WiFi Car) and Lesson 18 (Soccer Smart Car), where the gripper grabs an object or shoots a ball and then moves on to the next step instead of swinging back and forth.

## 3.17.8 Experimental Results

After uploading the sketch, watch the gripper go through one full cycle:

1.  **Power-on**: the fingers close to 70° and hold for one second — this is `write(70)` in `setup()` taking effect.
2.  **Opening**: the fingers move to 160° in about 1.37 s, one degree at a time.
3.  **Full open**: the gripper pauses for half a second at 160°.
4.  **Closing**: the fingers return to 70° in about 1.37 s.
5.  **Full close**: the gripper pauses for half a second at 70°, then starts the next round.

![A9](./media/A-17.gif)

**How to judge success**: the fingers open and close smoothly and repeatedly. If they only buzz, or move once and then stop, go through the FAQ below.

## 3.17.9 FAQ

**Issue: The fingers do not move at all after power-on**

*   **Cause**: The signal wire is not on GPIO11, or the servo has no timer because the motor PWM claimed them.
*   **Solution**: Check that the orange / yellow wire goes to GPIO11. If the Serial Monitor also keeps restarting, add the four `allocateTimer()` lines before `attach()`.

**Issue: The fingers open so wide that they cannot hold anything**

*   **Cause**: 160° is the widest open position of the linkage; for a small object the jaws close too late.
*   **Solution**: Reduce the open angle from 160 to about 150 — a smaller opening often grips more securely. Do not push the closing angle below 65°, where the servo strains and heats up.

**Issue: The jaws snap shut with a "pop" and the ball flies away**

*   **Cause**: The degree-by-degree sweep was replaced by a direct `write(70)`, or `STEP_DELAY` was set to 0.
*   **Solution**: Keep the `for` loop and a non-zero `STEP_DELAY`. The 1.37 s interval is what gives the ball time to roll into the fingers.

**Issue: The fingers buzz at a certain angle**

*   **Cause**: The servo is stalled against a mechanical limit.
*   **Solution**: Cut the power, move the fingers by hand to find the free travel, then pull 70° or 160° back a few degrees in the code.

**Issue: Compilation fails with `ESP32Servo.h: No such file or directory`**

*   **Cause**: The servo library is not installed.
*   **Solution**: In the Arduino IDE open Tools → Manage Libraries, search for `ESP32Servo` and install it. The same library is used by Lesson 6.

## 3.17.10 Safety Tips

*   **Do Not Force the Fingers**: While the servo is powered and holding an angle, never bend the fingers by hand. This strips the plastic gears or damages the driver circuit. Check the free travel with the power off.
*   **Watch Out for Heat**: A stalled servo heats up quickly. If the servo or the linkage feels hot, disconnect the power immediately and clear the obstruction.
*   **Power Off for Wiring**: Always wire with the power disconnected, then check the three wires before powering on. A short circuit can destroy the board.
*   **Keep Clear of the Jaws**: The gripper closes with real force. Keep fingers, cables and loose clothing away from it while the program runs.
