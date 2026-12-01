# 3.9 Line-Tracking Car

## 3.9.1 Course Introduction

Imagine you are driving a super smart racing car, but this racing car doesn't require you to hold a steering wheel—it can run steadily along the black line on the ground all by itself! Does this sound like magic? Actually, no, this is thanks to "machine vision" and "logical judgment". In real life, automated guided vehicles in factories and automated guided carts in supermarkets all work on similar principles. They look at the road through "eyes" (sensors), think with a "brain" (ESP32S3 Pro development board), and then command their "legs" (motors) to act.

Today, we are going to connect all the knowledge we learned previously! We will use the motor driver learned in Lesson 6 and the 5-channel line-tracking sensor learned in Lesson 7. We will write clever code to turn the car into a "track detective", constantly staring at the black line on the ground. If it drifts to the left, we make it turn right; if it drifts to the right, we make it turn left.

After completing this lesson, you will not only be able to make the car move, but also make it "intelligent". Congratulations, you are about to make a huge leap from "controlling a single component" to "building a complete intelligent system"! Ready to witness a miracle? Let's get started!

## 3.9.2 Course Objectives

*   Correctly connect the 5-channel line-tracking sensor and motor driver module to the ESP32S3 Pro development board.
*   Understand the role of "if... then..." logical judgment in line tracking (e.g., if the left side sees a black line, turn right).
*   Be able to write and upload code to make the car automatically and smoothly drive on a black track.
*   Learn to adjust the sensitivity of the car by observing the data from the Serial Monitor.

## 3.9.3 Course Equipment

| Component Name        | Specification/Model                     | Quantity | Remarks                                   |
| :-------------------- | :-------------------------------------- | :------- | :---------------------------------------- |
| Main Control Board    | ESP32S3 Pro Development Board           | 1        | Core Brain                                |
| Line-Tracking Sensor  | 5-Channel Infrared Line-Tracking Module | 1        | Car's "Eyes"                              |
| Expansion Board       | ESP32S3 Pro Expansion Board             | 1        | Expansion board with DRV8835 motor driver |
| DC Geared Motor       | TT Motor                                | 4        | With wheels                               |
| External Power Supply | 18650 battery or AA battery holder      | 1        | Provides power                            |
| Line-Tracking Map     | Black electrical tape + white paper     | 1        | Simple black track                        |

## 3.9.4 Course Principles

### 3.9.4.1 How do the "Eyes" of the Line-Tracking Sensor See?

 Remember the line-tracking sensor we learned in Lesson 7? It has a row of infrared transmitting and receiving tubes at the bottom. Simply put, it is like constantly asking the ground: "Are you white or black?"

*   **Encountering white ground**: Infrared light is reflected back, the sensor receives the signal, and outputs a high level (digital 1).
*   **Encountering a black line**: Infrared light is absorbed by black, very little is reflected, the sensor receives no signal, and outputs a low level (digital 0).

We have 5 such "eyes" arranged in a row. The middle eye is the most important because it is responsible for watching the road straight ahead.

### 3.9.4.2 How Does the "Brain" of the Car Think?

The ESP32S3 Pro development board is our commander. It checks the sensor status hundreds of times per second. Its thinking logic is very simple, just like keeping your balance when riding a bicycle:

*   **Situation A**: The middle sensor sees the black line -> **Go straight** (Great, the direction is correct!)
*   **Situation B**: The left sensor sees the black line -> **Turn left** (The line has slipped to the left of the car, steer back onto it)
*   **Situation C**: The right sensor sees the black line -> **Turn right** (The line has slipped to the right of the car, steer back onto it)

This is called "feedback control". We don't need complex mathematical formulas, just simple "if... then..." logic.

### 3.9.4.3 How Do Motors Cooperate to Turn?

To make the car turn, we don't need to turn the front wheels like a car. We rely on "differential steering": both wheels drive, and the turn comes purely from a speed difference between the two sides. Three levels are used, applied as the drift gets worse:

*   **Turn Left**: The left wheel runs slower than the right, stops completely, or reverses — depending on how far the car has drifted from the line. In the sharpest case the two wheels turn in opposite directions and the car spins left around its own centre.
*   **Turn Right**: The mirror image — the right wheel slows, stops, or reverses while the left wheel keeps driving.

## 3.9.5 Wiring Instructions

Wiring is the most critical step in the smart car experiment. Because there are many wires, it is easy to make mistakes. Please first disconnect the power from the ESP32S3 Pro development board (unplug the USB cable and battery), and then carefully connect according to the steps below.

**General Concept**:

1.  Connect the sensors to the input pins of the development board (via the I2C expansion board) to tell the development board what is detected.
2.  Connect the motor driver to the output pins of the development board to receive instructions from the development board.
3.  Connect the motors to the output terminals of the motor driver.
4.  **Important**: Motors require high current, so the battery supplies power directly to the motor driver. At the same time, you **must** connect the negative terminal of the battery and the GND of the development board together (common ground) so that they can "understand" each other.

**Detailed Pin Mapping Table**:

| 5-Channel Line Tracking Sensor | ESP32S3 Pro Development Board / Expansion Board Pin |      Description      |
| :----------------------------: | :-------------------------------------------------: | :-------------------: |
|              VCC               |                         5V                          | Sensor Power Positive |
|              GND               |                         GND                         | Sensor Power Negative |
|              SDA               |                         IO8                         |     I2C Data Line     |
|              SCL               |                         IO9                         |    I2C Clock Line     |

## 3.9.6 Sample Code

This code makes the smart car read all five probes in a single I2C transaction, pack them into a five-bit state code, and answer with one of three levels of correction — a gentle veer, a pivot on one wheel, or a spin in place. When the line disappears completely, the car remembers which side it last saw and spins back to look for it.

```cpp
#include <Wire.h>
#include <PCF8574.h>

PCF8574 pcf8574(0x20);

// ==================== Line Tracking Sensor Pin Definitions ====================
#define OUTA P4  // Far Left
#define OUTB P0  // Left
#define OUTC P1  // Middle
#define OUTD P2  // Right
#define OUTE P3  // Far Right

// ==================== Motor Pin Definitions ====================
#define MOTOR_AIN 40  // Left Motor Direction
#define MOTOR_AEN 41  // Left Motor PWM
#define MOTOR_BIN 38  // Right Motor Direction
#define MOTOR_BEN 21  // Right Motor PWM

// ==================== Speed Parameters (Fine-tune based on surface) ====================
#define BASE_SPEED 190  // Base speed for straight line (220 is slightly fast; 180-200 recommended for tuning)
#define SPIN_SPEED 210  // Pivot-turn speed for sharp turns

// Tracks previous deviation direction: 0-Straight, 1-Veering left (turn left), 2-Veering right (turn right)
uint8_t lastDir = 0;

// Unified motor control function: supports positive/negative speeds (positive for forward, negative for reverse)
// Automatically handles direction pins and clamping
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }

  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);
  }
}

void setup() {
  Serial.begin(115200);
  
  // Set I2C clock frequency to 400kHz (Fast Mode) to significantly improve sensor read speed
  Wire.begin();
  Wire.setClock(400000);

  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);

  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  driveMotors(0, 0);
  Serial.println("Line Tracking Start");
}

void loop() {
  // Read all PCF8574 pins in a single call to avoid the latency of 5 separate I2C transactions
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();
  
  int A = !val.p4; // OUTA
  int B = !val.p0; // OUTB
  int C = !val.p1; // OUTC
  int D = !val.p2; // OUTD
  int E = !val.p3; // OUTE

  // Pack into a 5-bit status code (ABCDE)
  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  switch (state) {
    // -------------------- 1. Centered / Straight Ahead --------------------
    case 0b00100: // Only center sensor on the line
    case 0b01110: // Middle 3 sensors on the line (wide line or approaching intersection)
    case 0b11111: // All sensors active (intersection or finish line, maintain straight momentum)
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;

    // -------------------- 2. Minor Left Correction (Line is slightly to the left) --------------------
    case 0b01100: // Sensors B and C active
      driveMotors(BASE_SPEED * 0.5, BASE_SPEED); // Reduce left wheel speed by 50%, right wheel full speed for a smooth left turn
      lastDir = 1;
      break;

    // -------------------- 3. Moderate Left Correction --------------------
    case 0b01000: // Only sensor B active
    case 0b11100: // Sensors A, B, and C active (entry to a 90-degree left turn)
      driveMotors(0, BASE_SPEED); // Stop left wheel, run right wheel at full speed
      lastDir = 1;
      break;

    // -------------------- 4. Extreme Left Correction (Sharp turn, spin in place) --------------------
    case 0b11000: // Sensors A and B active
    case 0b10000: // Only outermost left sensor A active
      driveMotors(-SPIN_SPEED, SPIN_SPEED); // Reverse left wheel, drive right wheel forward to recover aggressively
      lastDir = 1;
      break;

    // -------------------- 5. Minor Right Correction (Line is slightly to the right) --------------------
    case 0b00110: // Sensors C and D active
      driveMotors(BASE_SPEED, BASE_SPEED * 0.5); // Left wheel full speed, reduce right wheel speed by 50% for a smooth right turn
      lastDir = 2;
      break;

    // -------------------- 6. Moderate Right Correction --------------------
    case 0b00010: // Only sensor D active
    case 0b00111: // Sensors C, D, and E active (entry to a 90-degree right turn)
      driveMotors(BASE_SPEED, 0); // Left wheel full speed, stop right wheel
      lastDir = 2;
      break;

    // -------------------- 7. Extreme Right Correction (Sharp turn, spin in place) --------------------
    case 0b00011: // Sensors D and E active
    case 0b00001: // Only outermost right sensor E active
      driveMotors(SPIN_SPEED, -SPIN_SPEED); // Drive left wheel forward, reverse right wheel to recover aggressively
      lastDir = 2;
      break;

    // -------------------- 8. Lost Line Detection (Memory-based recovery) --------------------
    case 0b00000:
      if (lastDir == 1) {
        // Line was on the left before losing track; continue spinning left to search
        driveMotors(-SPIN_SPEED, SPIN_SPEED);
      } else if (lastDir == 2) {
        // Line was on the right before losing track; continue spinning right to search
        driveMotors(SPIN_SPEED, -SPIN_SPEED);
      } else {
        // Line lost while moving straight; stop motors
        driveMotors(0, 0);
      }
      break;

    // -------------------- 9. Other Rare / Noise States --------------------
    default:
      // Maintain previous momentum; avoid interrupting steering actions with a generic forward command
      break;
  }

  // Keep a minimal delay (2ms) and omit Serial.print in the main loop to boost sampling rate by over 10x
  delay(2);
}
```

## 3.9.7 Code Explanation

Let's break down this code to see how it commands the car.

**1. Defining Pins and Variables**
At the beginning of the code, we include the `Wire.h` and `PCF8574.h` libraries because the 5-channel line-following sensor is connected to the PCF8574 I/O expansion board via the I2C protocol, which saves precious GPIO pins on the ESP32S3. Next, we use `#define` to specify the sensor probes (OUTA~OUTE) and motor control pins (AIN, AEN, BIN, BEN). Two speed constants stay at the top so they are easy to tune: `BASE_SPEED` (190) for straight running and `SPIN_SPEED` (210) for pivot turns. One extra variable, `lastDir`, remembers which side the line was last seen on — it is only used when the line disappears.

**2. One Read Instead of Five**
A simpler approach is to call `digitalRead()` five times, which means five separate I2C transactions every loop. This version reads the whole expander in one shot:

```cpp
PCF8574::DigitalInput val = pcf8574.digitalReadAll();
int A = !val.p4;  // OUTA
int B = !val.p0;  // OUTB
int C = !val.p1;  // OUTC
int D = !val.p2;  // OUTD
int E = !val.p3;  // OUTE
```

`setup()` also asks for a faster bus with `Wire.setClock(400000)`. The bigger win, though, is reading the whole expander in a single transaction instead of five separate ones — and that matters, because the car keeps moving while it reads.

The infrared probe outputs a low level (0) on black and a high level (1) on white, so the logical NOT operator `!` is applied to make 1 mean "black line detected". The five results are then packed into one number with `(A << 4) | (B << 3) | (C << 2) | (D << 1) | E`, giving a state code somewhere between `0b00000` and `0b11111`.

**3. Three Levels of Correction**
The `switch-case` answers with a correction proportional to how far the line has drifted, instead of the single "turn left / turn right" reaction of the simpler version. Each command is a pair `(left, right)`:

| State | Line position | Command | What the car does |
| :---- | :------------ | :------ | :---------------- |
| `00100` `01110` `11111` | Centred or crossing | `BASE_SPEED, BASE_SPEED` | Straight ahead |
| `01100` | Slightly left | `BASE_SPEED/2, BASE_SPEED` | Gentle left veer |
| `01000` `11100` | More left | `0, BASE_SPEED` | Pivot on the right wheel |
| `11000` `10000` | Far left | `−SPIN_SPEED, SPIN_SPEED` | Spin left in place |
| `00110` | Slightly right | `BASE_SPEED, BASE_SPEED/2` | Gentle right veer |
| `00010` `00111` | More right | `BASE_SPEED, 0` | Pivot on the left wheel |
| `00011` `00001` | Far right | `SPIN_SPEED, −SPIN_SPEED` | Spin right in place |
| `00000` | Line lost | depends on `lastDir` | Spin back towards the last seen side |
| any other | Noise / ambiguous | none | Keeps the previous command |


**4. Recovering a Lost Line**
When all five probes read white (`0b00000`), the car does not simply stop. It looks at `lastDir`: if the line was last seen on the left, it spins left; if on the right, it spins right; if it was tracking straight when the line vanished, it stops. This "remember the last direction" trick is enough to survive gaps in the tape and sharp corners.

**5. One Motor Function Instead of Four**
Instead of `forward()`, `left()`, `right()` and `stopMotor()`, this version has a single `driveMotors(leftSpeed, rightSpeed)` that accepts signed values from −255 to +255:

*   a **positive** value sets the direction pin `HIGH` and writes the value as PWM;
*   a **negative** value sets the direction pin `LOW` and writes the absolute value as PWM.

So `driveMotors(190, 190)` is straight forward, `driveMotors(0, 190)` pivots left around the stopped wheel, and `driveMotors(-210, 210)` spins left in place. One function expresses every motion the car can make, and `constrain()` guarantees the values never leave the 0–255 PWM range.

## 3.9.8 Experimental Phenomena

When you upload the code to the ESP32S3 Pro development board and place the car on a piece of white paper with black tape drawn on it:

1.  **Initial State**: The car should remain stationary, or the motors should have a slight holding force.
2.  **Placed on the Line**: When you align the middle sensor of the car with the black line, the car should start **moving straight forward**.
3.  **Deviation Correction**:
    *   If you push the car slightly to the left, the black line ends up under the right-hand probes and the car immediately **steers right** to find it again.
    *   Conversely, push the car to the right and the line appears under the left-hand probes, so the car **steers left**.
    *   A small deviation only slows one wheel down; a large one makes the car spin in place. That difference is easy to see if you push gently first and then shove.
4.  **Success Indicator**: The car can continuously drive along the curved black tape track without running off the track. Even if the track has a slight curve, it can automatically adjust its direction.


## 3.9.9 Common Issues

**Issue: The car keeps spinning in place and doesn't move forward**

*   **Cause**: The wiring of the left and right motors might be reversed, so every correction command pushes the car away from the line instead of back onto it.
*   **Solution**: Put the car on the line, then push it slightly right: the car should steer left. If it steers right instead, either swap the two motor plugs on the driver board, or swap the `MOTOR_AIN` / `MOTOR_BIN` pin numbers at the top of the sketch.

**Issue: The car drives crookedly, like it's dancing**

*   **Cause**: The sensitivity is too high or the speed is too fast. The car turns violently when it deviates slightly, resulting in an oscillation back and forth.
*   **Solution**:
    1.  Lower the value of `BASE_SPEED` in the code, for example, from 190 to 150.
    2.  Increase the `delay(2)` at the end of `loop()` to `delay(5)` or `delay(10)`, so the car reacts a little more slowly and gives the mechanical structure time to settle.
    3.  If the rear of the car swings out on curves, lower `SPIN_SPEED` as well — it is currently 210, and 180 is often enough.

**Issue: The car doesn't move at all**

*   **Cause**: The battery is dead, or the enable pin of the motor driver is not connected properly, or the ground is not shared.
*   **Solution**:
    1.  Check the battery voltage.
    2.  **Key Check**: Is the battery negative terminal connected to both the motor driver GND and the ESP32S3 Pro GND? This is the easiest thing for beginners to miss.
    3.  Gently spin the wheels by hand to see if there is resistance, ruling out mechanical jamming.

**Issue: Sensor readings are all 1s or all 0s**

*   **Cause**: The ambient light is too strong and interferes with the infrared sensors, or the sensors are too high/too low from the ground.
*   **Solution**:
    1.  Adjust the potentiometer on the sensor module (if any) until the indicator light can switch sensitively at the boundary of black and white.
    2.  Make sure the sensors are about 1-2 centimeters away from the ground.
    3.  Avoid testing in direct sunlight; indoor lighting works best.

## 3.9.10 Safety and Precautions

*   **Entanglement Warning**: The wheels rotate at a high speed when the car is running. Please keep fingers, hair, and loose clothing away from the wheel axles and motor gears.
*   **Fall Prevention Warning**: Please conduct tests on an open and flat ground to prevent the car from rushing off the track and falling, which could damage the development board or sensors.
*   **Electrical Safety**: If you smell a burning odor or find the battery/motors abnormally hot, disconnect the battery power immediately!
*   **Power Management**: After the experiment, please be sure to turn off the power switch on the expansion board or unplug the battery box connector to prevent over-discharge damage to the battery.