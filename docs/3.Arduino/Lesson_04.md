### Lesson 4: Line Tracking

#### **4.1 Introduction:**

![Line tracking car](./media/lesson_04.jpg)

A black line on a white floor becomes a road the car can follow on its own. The 5-channel sensor reads the line through an I2C expander; the first experiment reads the probes, the second drives the car along the track.

#### **4.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| 5-Channel Line Tracking Sensor ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/wps7.jpg) | ![](../media/wps20.jpg) |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **4.3 Experiment 1: 5-Channel Line Tracking Sensor**

##### **4.3.1 Expected Behavior:**

Open the Serial Monitor at **115200** and hold the sensor over a black line: the corresponding probe reads as detected (LOW on black, inverted to 1 in the code), while probes over white read the opposite. Move the sensor across the line and watch all five readings change. The values are read over I2C at address 0x20.

![Serial output of the five line-tracking probes](./media/4-1.jpg)

##### **4.3.2 Test Code:**

Code file: `Arduino_Resource/Codes/Lesson_04_Line_Tracking/1_5_Channel_Line_Tracking_Sensor/1_5_Channel_Line_Tracking_Sensor.ino`.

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

- **I2C expander**: the 5-channel sensor uses a PCF8574 at address `0x20`, so `Wire.h` + `PCF8574.h` read five probes over two pins (SDA GPIO8 / SCL GPIO9). `#define OUTA P4` … maps chip pins to readable names.
- **One read per loop**: `digitalReadAll()` reads all five probes in a single I2C transaction instead of five separate reads. `Wire.setClock(400000)` uses fast mode.
- **Inverted logic**: the probes read LOW when they see the black line, so the code inverts each value into `A`–`E`.

#### **4.4 Experiment 2: Line-Tracking Car**

##### **4.4.1 Expected Behavior:**

Place the car on a black line on white paper:

1. The motors stay stopped for about two seconds (`START_DELAY_MS`) — time to place the car.
2. With the middle probe on the line, the car drives straight forward.
3. Push it slightly left: the line falls under the right probes and the car steers right; push it right and it steers left. A small deviation slows one wheel; a large one spins it in place.
4. The car follows a curved line without running off.

![Line-tracking car demo](./media/4-2.gif)

##### **4.4.2 Test Code:**

Code file: `Arduino_Resource/Codes/Lesson_04_Line_Tracking/2_Line_Tracking_Car/2_Line_Tracking_Car.ino`.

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

- **Tunable speeds**: `BASE_SPEED` (190) drives straight; `SPIN_SPEED` (210) pivots. `lastDir` remembers the last side the line was on, used only when the line vanishes; `START_DELAY_MS` pauses before the first move so you can place the car.
- **State code**: the five probes combine into a 5-bit value (`state = (A<<4)|(B<<3)|...`). A `switch` maps each pattern to an action — centre/straight, gentle or sharp correction, full spin. The ranging and I2C setup repeat Experiment 1, so they are not re-explained here.
- **Off-line recovery**: pattern `00000` uses `lastDir` to keep turning toward where the line was last seen instead of stopping dead.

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

##### **4.7.1 Experiment: 5-Channel Line Tracking Sensor**

(1) All probes read the same value, or nothing changes: SDA/SCL are swapped or the I2C address is wrong. SDA = GPIO8, SCL = GPIO9, address 0x20.

(2) The readings are inverted (black reads 0): expected — the sensor outputs LOW on black, and the code inverts it.

For library installation (`PCF8574.h` missing), see Section 3.5.

##### **4.7.2 Experiment: Line-Tracking Car**

(1) The car does not follow the line: place the probes over the black line at power-on and check the sensor readings from Experiment 1.

(2) It overshoots or wobbles on curves: `BASE_SPEED` is too high or `SPIN_SPEED` too low. Lower the base speed first.

(3) It stops when the line disappears: `lastDir` should keep it turning toward the last seen side. Check that the `00000` case is present in `switch`.

(4) The car jerks or drives backwards: motor AIN/BIN wires are reversed. See Section 1.6.
