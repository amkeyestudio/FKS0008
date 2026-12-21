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

```cpp
#include <Wire.h>       // Include Arduino's built-in I2C (Wire) communication library
#include <PCF8574.h>    // Include the driver library for the PCF8574 I2C expansion chip

// Instantiate the PCF8574 object and set its I2C address to 0x20 (the default address for this module)
PCF8574 pcf8574(0x20);

// Define the output pins for the 5-channel line-tracking sensor, corresponding to P0-P4 of the PCF8574
#define OUTA P4  // Probe A (far left)
#define OUTB P0  // Probe B (left)
#define OUTC P1  // Probe C (middle)
#define OUTD P2  // Probe D (right)
#define OUTE P3  // Probe E (far right)

void setup()
{
    // Initialize serial communication and set the baud rate to 115200
    Serial.begin(115200);
    Serial.println("5-channel line-tracking sensor initialization complete!");

    // Configure the 5 pins of the PCF8574 as input mode to read sensor states
    pcf8574.pinMode(OUTA, INPUT);
    pcf8574.pinMode(OUTB, INPUT);
    pcf8574.pinMode(OUTC, INPUT);
    pcf8574.pinMode(OUTD, INPUT);
    pcf8574.pinMode(OUTE, INPUT);

    // Start I2C communication
    pcf8574.begin();
}

void loop()
{
    // Read the states of the 5 probes sequentially and print them via serial, separated by spaces
    Serial.print(pcf8574.digitalRead(OUTA));
    Serial.print(" ");
    Serial.print(pcf8574.digitalRead(OUTB));
    Serial.print(" ");
    Serial.print(pcf8574.digitalRead(OUTC));
    Serial.print(" ");
    Serial.print(pcf8574.digitalRead(OUTD));
    Serial.print(" ");
    Serial.println(pcf8574.digitalRead(OUTE)); // Print the last probe with println and wrap to a new line

    // Delay for 500 milliseconds to control the data refresh frequency for easy visual observation
    delay(500);
}
```

##### **4.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l4_e1_flow.svg)

##### **4.3.4 Code Explanation:**

To help everyone better understand how the code works, we will break it down into the following core parts for a detailed explanation:

1.  **Include Dependency Libraries**:
    *   `#include <Wire.h>`: This is the official underlying I2C communication library provided by Arduino, responsible for handling SDA and SCL timings.
    *   `#include <PCF8574.h>`: This is a third-party driver library for the PCF8574 chip. Because the 5-channel line-tracking sensor uses the PCF8574 chip internally to convert I2C signals into 5 independent GPIO pins, we need this library to operate it.

2.  **Object Instantiation and Pin Definition**:
    *   `PCF8574 pcf8574(0x20);`: Creates an object named `pcf8574` and specifies its I2C address as `0x20`. This is the factory default address of the module.
    *   Macro definitions like `#define OUTA P4`: Map the physical pins (P0~P4) on the PCF8574 chip to easy-to-understand probe names (`OUTA`~`OUTE`) in our code, improving code readability.

3.  **Initialization Settings (`setup` Function)**:
    *   `Serial.begin(115200);`: Starts serial communication, sets the baud rate to 115200, and ensures consistency with the serial monitor settings.

    *   `pcf8574.pinMode(..., INPUT);`: Sets the pins corresponding to the 5 probes to input mode, preparing to receive high and low level signals from the sensors.
    *   `pcf8574.begin();`: Formally starts I2C communication, establishing a connection between the ESP32 and the sensors.

4.  **Main Loop Reading (`loop` function)**:
    *   `pcf8574.digitalRead(OUTx)`: Sends a read command to the sensor via the I2C bus to obtain the level status of the specified pin (1 represents high level/white, 0 represents low level/black, depending on the module design).
    *   `Serial.print` and `Serial.println`: Prints the 5 read status values separated by spaces, with the last value using `println` to start a new line, making it easy to view row by row in the Serial Monitor.
    *   `delay(500);`: Pauses for 500 milliseconds after each read. Without this delay, the serial monitor would refresh instantly, making it impossible to see data changes clearly.


#### **4.4 Experiment 2: Line-Tracking Car**

##### **4.4.1 Expected Behavior:**

When you upload the code to the ESP32S3 Pro development board and place the car on a piece of white paper with black tape drawn on it:

1.  **Initial State**: The motors stay stopped for two seconds (`START_DELAY_MS`), giving you time to place the car on the tape.
2.  **Placed on the Line**: When you align the middle sensor of the car with the black line, the car should start **moving straight forward**.
3.  **Deviation Correction**:
    *   If you push the car slightly to the left, the black line ends up under the right-hand probes and the car immediately **steers right** to find it again.
    *   Conversely, push the car to the right and the line appears under the left-hand probes, so the car **steers left**.
    *   A small deviation only slows one wheel down; a large one makes the car spin in place. That difference is easy to see if you push gently first and then shove.
4.  **Success Indicator**: The car can continuously drive along the curved black tape track without running off the track. Even if the track has a slight curve, it can automatically adjust its direction.

##### **4.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```cpp
#include <Wire.h>
#include <PCF8574.h>

PCF8574 pcf8574(0x20);

// Probes on the PCF8574, from far left (A) to far right (E)
#define OUTA P4
#define OUTB P0
#define OUTC P1
#define OUTD P2
#define OUTE P3

// Motor driver pins: channel A drives the left wheel, channel B the right wheel
#define MOTOR_AIN 40
#define MOTOR_AEN 41
#define MOTOR_BIN 38
#define MOTOR_BEN 21

const int BASE_SPEED = 190;  // straight-line speed
const int SPIN_SPEED = 210;  // differential speed for the sharpest turns
uint8_t lastDir = 0;         // last deviation: 0 straight, 1 line on the left, 2 line on the right

#define START_DELAY_MS 2000  // time left to place the car on the track before it moves

// Signed speed: positive drives the wheel forward, negative reverses it.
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

void runLine() {
  // One transaction returns all eight expander pins at once
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();

  // A probe pulls low on black, so invert to make 1 mean "line detected"
  int A = !val.p4;
  int B = !val.p0;
  int C = !val.p1;
  int D = !val.p2;
  int E = !val.p3;

  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  switch (state) {
    case 0b00100:  // centred
    case 0b01110:  // wide line
    case 0b11111:  // crossing or finish line
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;

    case 0b01100:  // slightly left: only the inner wheel slows down
      driveMotors(BASE_SPEED * 0.5, BASE_SPEED);
      lastDir = 1;
      break;

    case 0b01000:  // left: pivot around the stopped left wheel
    case 0b11100:
      driveMotors(0, BASE_SPEED);
      lastDir = 1;
      break;

    case 0b11000:  // far left: spin in place
    case 0b10000:
      driveMotors(-SPIN_SPEED, SPIN_SPEED);
      lastDir = 1;
      break;

    case 0b00110:  // slightly right: only the inner wheel slows down
      driveMotors(BASE_SPEED, BASE_SPEED * 0.5);
      lastDir = 2;
      break;

    case 0b00010:  // right: pivot around the stopped right wheel
    case 0b00111:
      driveMotors(BASE_SPEED, 0);
      lastDir = 2;
      break;

    case 0b00011:  // far right: spin in place
    case 0b00001:
      driveMotors(SPIN_SPEED, -SPIN_SPEED);
      lastDir = 2;
      break;

    case 0b00000:  // line lost: search towards the side it was last seen on
      if (lastDir == 1) {
        driveMotors(-SPIN_SPEED, SPIN_SPEED);
      } else if (lastDir == 2) {
        driveMotors(SPIN_SPEED, -SPIN_SPEED);
      } else {
        driveMotors(0, 0);
      }
      break;

    default:  // rare combinations: hold the previous command for one cycle
      break;
  }

  delay(2);  // control period
}

void setup() {
  Serial.begin(115200);

  Wire.begin();
  Wire.setClock(400000);  // fast mode, every sensor read costs less time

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
  delay(START_DELAY_MS);
}

void loop() {
  runLine();
}
```

##### **4.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l4_e2_flow.svg)

##### **4.4.4 Code Explanation:**

Let's break down this code to see how it commands the car.

**1. Defining Pins and Variables**
At the beginning of the code, we include the `Wire.h` and `PCF8574.h` libraries because the 5-channel line-following sensor is connected to the PCF8574 I/O expansion board via the I2C protocol, which saves precious GPIO pins on the ESP32S3. Next, we use `#define` to specify the sensor probes (OUTA~OUTE) and motor control pins (AIN, AEN, BIN, BEN). Two speed constants stay at the top so they are easy to tune: `BASE_SPEED` (190) for straight running and `SPIN_SPEED` (210) for pivot turns. One extra variable, `lastDir`, remembers which side the line was last seen on — it is only used when the line disappears. `START_DELAY_MS` is the pause before the first move, which gives you time to place the car on the track.

**2. One Read Instead of Five**
A simpler approach is to call `digitalRead()` five times, which means five separate I2C transactions every loop. This version reads the whole expander in one shot:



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

(1) Serial monitor shows "Error: Sensor not detected" or data is all abnormal values

*   **Cause**: Incorrect wiring, or incorrect sensor I2C address.
*   **Solution**:
    1.  Check whether SDA is connected to io8 and SCL is connected to io9.
    2.  Check whether VCC and GND are reversed.
    3.  Use the `I2C_Scanner` example code from the Arduino IDE's `Wire` library to scan the I2C bus and confirm whether the actual address of the sensor is `0x20`.

(2) Data remains all 0s or all 1s, and does not change with black and white

*   **Cause**: The sensor is too far or too close to the ground, or ambient light is too strong causing interference.
*   **Solution**:
    1.  Adjust the sensor height; usually, 1-2 centimeters away from the ground works best.
    2.  Avoid testing under direct sunlight. Strong sunlight contains a lot of infrared rays, which will severely interfere with the sensor.
    3.  Check if the black tape is black enough. Black printed with ordinary printers may have a higher reflectivity. It is recommended to use electrical tape with good light absorption.

(3) Binary data display is messy and no pattern can be seen

*   **Cause**: The sensor is moving too fast, or the serial port refreshes too quickly causing visual persistence.
*   **Solution**:
    1.  Move the sensor slowly and steadily.
    2.  If you only want the numbers to be easier to read by eye, you can increase the `delay(500)` in the code, such as `delay(1000)`. Note that this lowers the sampling rate further (from 2 Hz to 1 Hz), so it slows down the display for visual reading only — it does not make the sensor more responsive, and a fast swipe will be missed even more easily.

(4) Compilation error "Wire.h: No such file or directory"

*   **Cause**: Arduino IDE version is too old or the ESP32 board support package is not correctly installed.
*   **Solution**: Make sure you are using a newer version of the Arduino IDE and that the ESP32 board support package has been correctly installed in the "Board Manager". `Wire.h` is a built-in library and usually does not require additional installation.

##### **4.7.2 Experiment: Line-Tracking Car**

No common issues reported.

