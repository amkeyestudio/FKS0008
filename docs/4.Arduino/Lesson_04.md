### Lesson 4: Servo & Motor

#### **4.1 Introduction:**

![Servo and motor car](./media/lesson_04.jpg)

This is where the car learns to move. A servo holds an exact angle; four DC motors (two per side, driven as left/right pairs through an H-bridge) drive the wheels. Master both and every later project becomes a variation of these two skills.

#### **4.2 Principle:**

![Servo angle vs. pulse width](./media/pr4_servo.svg)

A servo is a closed-loop positioning device rather than a plain motor: give it a pulse width and it turns to the matching angle and stays there. Closed loop means it senses and holds its own position — the controller never has to read the angle back.

##### **4.2.1 PWM input**

The control signal is a 50 Hz PWM with a 20 ms period. The high-level width sets the target angle: 0.5 ms for 0°, 1.5 ms for 90°, 2.5 ms for 180°, approximately linear across the travel. Equivalently, 1 ms gives 45° and 2 ms gives 135°. In the sketches, the pan servo is attached with 500–2400 µs (Lessons 5 and 9) and the gripper servo with 500–2500 µs (Lesson 8); both stay within this range.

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

```cpp
#include <ESP32Servo.h>  // Include the ESP32 servo control library

Servo myServo;           // Create a servo object named myServo

// Define the pin connected to the servo signal line as GPIO42 (please modify according to actual wiring)
const int SERVO_PIN = 42; 

void setup() {
  // Initialize the servo
  myServo.attach(SERVO_PIN);
  myServo.write(90);        // Initialize the servo angle to 90 degrees
  delay(1000);              // Wait for 1000 milliseconds (1 second) for the servo to stabilize
}

void loop() {
  // Phase 1: Smoothly rotate from 0 degrees to 180 degrees
  for (int angle = 0; angle <= 180; angle += 1) { 
    myServo.write(angle);   // Command the servo to turn to the current angle
    delay(15);              // Wait for 15 milliseconds to give the servo time to move
  }

  delay(1000);              // Pause for 1 second upon reaching 180 degrees

  // Phase 2: Smoothly rotate back from 180 degrees to 0 degrees
  for (int angle = 180; angle >= 0; angle -= 1) { 
    myServo.write(angle);   // Command the servo to turn to the current angle
    delay(15);              // Wait 15 milliseconds as well
  }

  delay(1000);              // Pause for another 1 second after returning to 0 degrees
}
```

##### **4.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l4_e1_flow.svg)

##### **4.4.4 Code Explanation:**

- **Library and object**: `ESP32Servo.h` drives the servo; `myServo` is the object. `attach()` binds it to a pin and maps `write(0)`–`write(180)` to pulse widths.
- **Safe start**: `write(90)` centres the servo on power-on — if it starts at 0°, going straight to the sweep can make it jerk. The middle position keeps movement gentle.
- **Sweep**: a `for` loop walks `angle` from 0 to 180 and back, with a small `delay()` per step for smooth motion. Change the step or delay to speed it up or slow it down.

#### **4.5 Experiment 2: Motor Driving and Speed Control**

##### **4.5.1 Expected Behavior:**

After power-on, the motors run a fixed-speed, five-step loop at full PWM duty (255), two seconds per step:

1. Forward for 2 seconds.
2. Backward for 2 seconds.
3. Turn left in place for 2 seconds (left wheel reverses, right wheel goes forward).
4. Turn right in place for 2 seconds (left wheel goes forward, right wheel reverses).
5. Stop for 2 seconds, then repeat.

The Serial Monitor at **115200** prints two startup lines only ("Motor driver system initializing..." and "Initialization complete, starting execution!"); it does not print each step.

![Motor driving demo](./media/4-2.gif)

##### **4.5.2 Test Code:**

```cpp
// ================= Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (left wheel)
#define MOTOR_AEN 41  // Motor A PWM control (left wheel)
#define MOTOR_BIN 38  // Motor B direction control (right wheel)
#define MOTOR_BEN 21  // Motor B PWM control (right wheel)

// ================= Motor Control Functions =================

// Set PWM speeds for left and right motors (0-255)
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);  // Write PWM value for left wheel
  ledcWrite(MOTOR_BEN, rightSpeed); // Write PWM value for right wheel
}

// Move Forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Move Backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverse
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverse
  setMotor(leftSpeed, rightSpeed);
}

// Turn Left (Left wheel reverses, right wheel moves forward: spins left in place)
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Turn Right (Left wheel moves forward, right wheel reverses: spins right in place)
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop Motors
void stopMotor() {
  setMotor(0, 0); // Set speed to 0
}
// ================= Initialization and Main Loop =================

void setup() {
  // Initialize serial communication with a baud rate of 115200
  Serial.begin(115200);
  Serial.println("Motor driver system initializing...");

  // Set PWM resolution to 8-bit (0-255)
  // analogWriteResolution(8);

  // Set motor direction pins to output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);
  
  // Initial state: Stop motors
  stopMotor();
  Serial.println("Initialization complete, starting execution!");
}

void loop() {
  // 1. Move forward at full speed for 2 seconds
  forward(255, 255);
  delay(2000);

  // 2. Move backward at full speed for 2 seconds
  back(255, 255);
  delay(2000);
  
  // 3. Spin left in place for 2 seconds
  left(255, 255);
  delay(2000);
  
  // 4. Spin right in place for 2 seconds
  right(255, 255);
  delay(2000);
  
  // 5. Stop for 2 seconds, preparing for the next loop
  stopMotor();
  delay(2000);
}
```

##### **4.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l4_e2_flow.svg)

##### **4.5.4 Code Explanation:**

- **Pins and PWM**: pin macros keep wiring in one place. `ledcAttach(MOTOR_AEN, 1000, 8)` sets a 1000 Hz, 8-bit PWM channel (duty 0–255); direction pins use `pinMode(OUTPUT)`. In ESP32 Arduino Core 3.x the pin itself is the channel — no separate channel number.
- **Motion logic**: `forward()` sets AIN/BIN HIGH and writes PWM to AEN/BEN. `left()`/`right()` set the two direction pins oppositely so the wheels counter-rotate and the car pivots in place. `back()` reverses both direction pins.

#### **4.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Pan servo | IO42; 50 Hz, 20 ms period; attached with 500–2400 µs in Lessons 5 and 9 |
| Motor channels | A (left) IO40 / IO41, B (right) IO38 / IO21 |
| Speed range | 0–255 (8-bit PWM duty; direction is set by the AIN/BIN pins) |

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

(1) The servo jitters or does not move: it is stalled at a limit, or the PWM timer was claimed by the motor driver. Keep the sweep within 0–180° and call `attach()` after reserving timers.

(2) The servo jerks on power-on: it started at 0° and swept too fast. Park at 90° first, as in the code.

For library installation (`ESP32Servo.h` missing), see Chapter 4, Section 4.4 (`00_Introduction.md`).

##### **4.8.2 Experiment: Motor Driving and Speed Control**

(3) A wheel spins backwards: the AIN/BIN direction pins are swapped. Check the wiring in Section 2.6.

(4) The car does not move: the battery is flat, the motor-driver GND is not tied to the board GND, or the PWM pins are wrong. Check the common ground first.

(5) The speed is too low or uneven: raise the PWM duty (0–255) or charge the battery. Both motors should receive the same duty for straight driving.
