### Lesson 5: Ultrasonic Sensing

#### **5.1 Introduction:**

![Ultrasonic sensing car](./media/lesson_05.jpg)


*Note: the 8×16 LED matrix shown lit in the photo is fitted on the car, but this lesson's code does not drive it — the image is illustrative only.*
The car gets eyes. An HC-SR04 module measures distance by timing an echo, and a servo turns it into a scanning "neck". Three experiments build up: read a distance, follow a moving object, and dodge obstacles.

#### **5.2 Principle:**


![HC-SR04 echo time-of-flight](./media/pr5_ultrasonic.png)
- **Echo time-of-flight**: pulling `Trig` HIGH for 10 µs makes the HC-SR04 emit an ultrasonic burst. The `Echo` pin then stays HIGH for the time the sound takes to travel out, reflect off an object, and return. `pulseIn()` measures that round-trip duration.
- **Distance formula**: `distance = duration × 0.034 / 2` cm. The factor 0.034 cm/µs is the speed of sound (~340 m/s), and dividing by 2 removes the outbound-and-return round trip. Readings outside 2–300 cm are unreliable (echo too weak or timed out) and are discarded.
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

Open the Serial Monitor at **115200** and move your hand in front of the sensor: the printed distance changes with the hand's position, in centimetres. No object (or one beyond 3 m) reads `0 cm` — the code treats an out-of-range or timed-out echo as invalid and returns 0. Values are only valid between 2 and 300 cm.

![Serial output of measured distance](./media/5-1.jpg)

##### **5.4.2 Test Code:**

```cpp
// Define pins
const int trigPin = 13;   // Trigger pin connected to io13
const int echoPin = 12;  // Echo pin connected to io12

// Define variables to store time and distance
long duration;   // Round-trip time of sound wave (microseconds)
int distance;    // Calculated distance (centimeters)

void setup() {
  // Initialize serial communication with baud rate set to 115200 for faster and smoother data display
  Serial.begin(115200);
  
  // Set pin modes
  pinMode(trigPin, OUTPUT); // Trig pin as output to send signals
  pinMode(echoPin, INPUT);  // Echo pin as input to receive signals
}

void loop() {
  // Step 1: Ensure Trig pin is LOW, preparing for transmission
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2); // Wait for 2 microseconds to ensure stable signal

  // Step 2: Send a 10-microsecond HIGH pulse to the Trig pin to trigger the sensor to emit ultrasonic waves
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Step 3: Read the high-level duration of the Echo pin
  // The pulseIn function waits for the pin to go high, then times until the pin goes low
  duration = pulseIn(echoPin, HIGH);

  // Step 4: Calculate the distance
  // The speed of sound in air is approximately 0.034 cm/microsecond
  // Distance = (time × speed) / 2, because the sound makes a round trip
  distance = duration * 0.034 / 2;
    
  // Limit the ultrasonic ranging range, as values beyond 3m or below 2cm are inaccurate
  if(distance < 2 || distance > 300){
    distance = 0;
  }

  // Step 5: Print the result via serial
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Wait for 1 second before the next measurement to avoid data refreshing too fast to read
  delay(1000);
}
```

##### **5.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l5_e1_flow.png)

##### **5.4.4 Code Explanation:**

- **Trigger pulse**: Trig is OUTPUT (send), Echo is INPUT (listen). The standard HC-SR04 sequence — pull low, hold high 10 µs, pull low — starts one measurement.
- **Reading the echo**: `pulseIn()` times how long Echo stays high. Distance = `duration * 0.034 / 2`, where 0.034 cm/µs is the speed of sound and /2 removes the round trip.
- **Valid range**: readings outside 2–300 cm are discarded as inaccurate. `Serial.println()` prints one value per line.

#### **5.5 Experiment 2: Ultrasonic Following Car**

##### **5.5.1 Expected Behavior:**

Open the Serial Monitor at **115200**: scrolling numbers show the current distance, e.g. `Current Distance: 45 cm`. Then test the follow behaviour:

1. Block the sensor at about 40 cm — the wheels turn forward to approach you.
2. Move your hand closer; below about 30 cm the car stops. Move beyond 50 cm and it also stops (so it does not run away).
3. Bring your hand under 10 cm — the car backs up to increase the distance.

If the car moves smoothly without shaking, the following car works.

![Ultrasonic following car demo](./media/5-2.gif)

##### **5.5.2 Test Code:**

```cpp
// ================= Ultrasonic Pin Definitions =================
const int trigPin = 13;  // Trigger pin connected to IO13
const int echoPin = 12;  // Echo pin connected to IO12

// ================= Distance Threshold Settings =================
// Set the "boundary lines" for distances (Unit: cm)
const long safeDistance = 30;   // Define the upper limit of safe distance as 30 cm. Stop or reverse below this distance.
const long closeDistance = 10;  // Define the lower limit of danger distance as 10 cm. Reverse below this distance.
const long maxDistance = 50;    // Define the maximum following distance as 50 cm. Stop the car if it exceeds this distance to prevent it from running away.

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Path A direction control (Left wheel)
#define MOTOR_AEN 41  // Path A PWM control (Left wheel speed)
#define MOTOR_BIN 38  // Path B direction control (Right wheel)
#define MOTOR_BEN 21  // Path B PWM control (Right wheel speed)

// ================= Initialization Function =================
void setup() {
  // Initialize serial communication with a baud rate of 115200 for faster and smoother data display
  Serial.begin(115200);
  Serial.println("System initialization complete, ultrasonic following car started!");

  // Set ultrasonic pin modes
  pinMode(trigPin, OUTPUT);  // Trig pin as output to send trigger signals
  pinMode(echoPin, INPUT);   // Echo pin as input to receive echo signals

  // Set motor direction pins to output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);
  
  // Ensure motors are stopped in the initial state
  stopMotor();
}

// ================= Main Loop Function =================
void loop() {
  // 1. Get the front distance
  long distance = getDistance();  // Call the ranging function and store the calculated distance in the distance variable.

  // 2. Print the distance in the Serial Monitor for debugging and observation.
  Serial.print("Current Distance: ");  // Print prompt text.
  Serial.print(distance);              // Print specific distance number.
  Serial.println(" cm");               // Print unit " cm" (centimeters) and newline.

  // 3. Control car actions based on distance (core logic judgment)
  if (distance > safeDistance && distance <= maxDistance) {  
    // If the measured distance is greater than 30 cm AND less than or equal to 50 cm
    // Distance is appropriate, chase after it!
    forward(150, 150);  // Call the "forward" function, set left and right wheel speeds to 150.
    
  } else if ((distance >= closeDistance && distance <= safeDistance) || distance > maxDistance) {  
    // Otherwise, if the distance is between 10 cm and 30 cm, OR the distance is greater than 50 cm
    // Maintain a proper following distance, or exceed the max range to prevent losing track
    stopMotor();  // Call the "stop" function.
    
  } else if (distance < closeDistance && distance > 0) {  
    // Otherwise, if the distance is less than 10 cm AND greater than 0 (excluding 0 or negative values caused by sensor failures)
    // Distance is too close, back up quickly!
    back(105, 150);  // Call the "back" function, left wheel 105, right wheel 150 (can be fine-tuned to prevent veering off course).
  }

  // Slight delay (pause) of 100 milliseconds (0.1 seconds).
  // Makes movements smoother, prevents spamming commands, and gives the sensor some "breathing room" to receive echoes.
  delay(100);
}

// ================= Ultrasonic Ranging Function =================
/*
 * Function Purpose: Encapsulate ultrasonic ranging code into a function to simplify the main loop code
 * Function Name: getDistance
 * Function Feature: Returns an integer distance value (Unit: cm)
*/
int getDistance() {
  // Define variables to store time and distance
  long duration;  // Round-trip time of sound waves (microseconds)
  int distance;   // Calculated distance (centimeters)

  // Step 1: Ensure Trig pin is LOW, preparing to transmit
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);  // Wait for 2 microseconds to ensure signal stability

  // Step 2: Give the Trig pin a 10-microsecond HIGH pulse to trigger the sensor to emit ultrasonic waves
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Step 3: Read the duration of the HIGH level on the Echo pin
  // The pulseIn function waits for the pin to go HIGH, then starts timing until the pin goes LOW
  duration = pulseIn(echoPin, HIGH);

  // Step 4: Calculate distance
  // The speed of sound in air is approximately 0.034 cm/microsecond
  // Distance = (Time × Speed) / 2, because the sound makes a round trip
  distance = duration * 0.034 / 2;

  // Limit the ultrasonic ranging range because values beyond 3 meters or below 2 cm are inaccurate
  if (distance < 2 || distance > 300) {
    distance = 0; // Out-of-range values are treated as invalid data, returning 0
  }
  
  return distance;
}

// ================= Motor Control Functions =================

// Set PWM speeds for left and right motors (0-255)
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);  // Write left wheel PWM value
  ledcWrite(MOTOR_BEN, rightSpeed); // Write right wheel PWM value
}

// Move Forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward rotation
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward rotation
  setMotor(leftSpeed, rightSpeed);
}

// Move Backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverse rotation
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverse rotation
  setMotor(leftSpeed, rightSpeed);
}

// Stop Motors
void stopMotor() {
  setMotor(0, 0); // Set speeds to 0
}
```

##### **5.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l5_e2_flow.png)

##### **5.5.4 Code Explanation:**

- **Thresholds**: `safeDistance` (30), `closeDistance` (10), `maxDistance` (50) set the follow bands. Change these to retune following; the ranging code from Experiment 1 is reused unchanged.
- **Three bands**: 30–50 cm → forward; 10–30 cm (or beyond 50) → stop; under 10 cm → back. The `if/else if/else if` chain covers each band exactly once.
- **Motor output**: `forward()`/`back()` set the direction pins (AIN/BIN) and `ledcWrite()` sets PWM speed (0–255). `delay(100)` at the loop end limits how often the car reacts.

#### **5.6 Experiment 3: Ultrasonic Obstacle-Avoidance Car**

##### **5.6.1 Expected Behavior:**

Place the car in an open area and power on. It drives forward until something is within about 15 cm, then stops and turns the ultrasonic "head" left and right to measure both sides. It steers toward the side with more room and resumes forward driving. Keep your hands clear while it runs — the car moves on its own.

![Ultrasonic obstacle-avoidance car demo](./media/5-3.gif)

##### **5.6.2 Test Code:**

```cpp
#include <ESP32Servo.h>  // Include the ESP32 servo control library

Servo myServo;  // Create a servo object named myServo

// ================= Ultrasonic Pin Definitions =================
const int trigPin = 13;  // Trigger pin connected to IO13
const int echoPin = 12;  // Echo pin connected to IO12

// Define the pin connected to the servo signal line as GPIO42
const int servoPin = 42;

// ================= Distance Threshold Setting =================
// Define the danger distance lower limit as 15 cm. Below this distance, the servo rotates 0-180 degrees to measure left and right distances.
const long closeDistance = 15;

long leftDistance = 0;   // Left distance measurement value
long rightDistance = 0;  // Right distance measurement value

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (left wheel)
#define MOTOR_AEN 41  // Motor A PWM control (left wheel speed)
#define MOTOR_BIN 38  // Motor B direction control (right wheel)
#define MOTOR_BEN 21  // Motor B PWM control (right wheel speed)

// ================= Initialization Function =================
void setup() {
  // Initialize serial communication with a baud rate of 115200 for faster and smoother data display
  Serial.begin(115200);
  Serial.println("System initialization complete, ultrasonic obstacle avoidance car started!");

  // Set ultrasonic pin modes
  pinMode(trigPin, OUTPUT);  // Trig pin as output to send trigger signals
  pinMode(echoPin, INPUT);   // Echo pin as input to receive echo signals

  // Set motor direction pins as output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Ensure motors are stopped initially
  stopMotor();

  // Allocate a PWM timer for ESP32 (ESP32 specific operation to avoid conflicts with motor PWM)
  ESP32PWM::allocateTimer(0);
  // Set the standard frequency for servo control signals to 50Hz
  myServo.setPeriodHertz(50);
  // Attach the servo to the specified pin and set the minimum pulse width to 500 microseconds and maximum to 2400 microseconds
  // Note: SG90 micro servos typically use 500us and 2400us;
  // For larger servos like MG995 which default to 1000us and 2000us, you can write myServo.attach(servoPin); directly
  myServo.attach(servoPin, 500, 2400);

  // During initialization, return the servo to the center position of 90 degrees to prevent sudden violent movements
  myServo.write(90);
  delay(1000);  // Wait for 1000 milliseconds (1 second) for the servo to stabilize
}

// ================= Main Loop Function =================
void loop() {
  // 1. Get the front distance
  long distance = getDistance();  // Call the ranging function and store the calculated distance in the distance variable

  // 2. Print the distance in the serial monitor for debugging and observation
  Serial.print("Current front distance: ");  // Print prompt text
  Serial.print(distance);          // Print the specific distance number
  Serial.println(" cm");           // Print unit " cm" (centimeters) and newline

  // 3. Control car actions based on distance (core logic decision)
  if (distance <= closeDistance) {
    // If the measured distance is less than or equal to 15 cm, it means there is an obstacle ahead
    stopMotor();  // Stop moving forward if distance is less than 15 cm
    // Servo rotates the ultrasonic sensor to 180 degrees (left side)
    myServo.write(180);
    delay(300);                    // Delay 300ms for the servo to rotate into place
    leftDistance = getDistance();  // Measure left distance
    delay(100);                    // Delay 100ms to eliminate signal jitter

    // Servo rotates the ultrasonic sensor to 0 degrees (right side)
    myServo.write(0);
    delay(300);                     // Delay 300ms for the servo to rotate into place
    rightDistance = getDistance();  // Measure right distance
    delay(100);                     // Delay 100ms to eliminate signal jitter

    // Return the servo to 90 degrees (straight ahead) after ranging
    myServo.write(90);

    // Compare left and right distances to decide steering direction
    if (leftDistance > rightDistance) {
      // Left distance is further, turn left
      left(255, 255);
    } else {
      // Right distance is further (or equal), turn right
      right(255, 255);
    }
    delay(500);

  } else {
    // Front distance is greater than 15 cm, safe, continue moving straight
    forward(150, 150);
  }

  delay(100);  // Brief delay in main loop to prevent executing too fast
}

// ================= Ultrasonic Ranging Function =================
/*
 * Function Purpose: Encapsulate ultrasonic ranging code into a function to simplify the main loop code
 * Function Name: getDistance
 * Function Feature: Returns an integer distance value (unit: centimeters)
*/
int getDistance() {
  // Define variables to store time and distance
  long duration;  // Round-trip time of the sound wave (microseconds)
  int distance;   // Calculated distance (centimeters)

  // Step 1: Ensure Trig pin is low, preparing for transmission
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);  // Wait 2 microseconds to ensure signal stability

  // Step 2: Give the Trig pin a 10 microsecond high pulse to trigger the sensor to emit ultrasonic waves
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Step 3: Read the high-level duration of the Echo pin
  // The pulseIn function waits for the pin to go high, then times until the pin goes low
  duration = pulseIn(echoPin, HIGH);

  // Step 4: Calculate distance
  // The speed of sound in air is approximately 0.034 cm/microsecond
  // Distance = (Time × Speed) / 2, because the sound makes a round trip
  distance = duration * 0.034 / 2;

  // Limit the ultrasonic ranging range because values beyond 3 meters or below 2 centimeters are inaccurate
  if (distance < 2 || distance > 300) {
    distance = 0;  // Out of range data is treated as invalid, returning 0
  }

  return distance;
}

// ================= Motor Control Functions =================

// Set PWM speed for left and right motors (0-255)
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);  // Write left wheel PWM value
  ledcWrite(MOTOR_BEN, rightSpeed); // Write right wheel PWM value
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
```

##### **5.6.3 Flowchart:**

![Experiment 3 flowchart](./media/l5_e3_flow.png)

##### **5.6.4 Code Explanation:**

- **Trigger**: `closeDistance` is 15 cm here — when something is within 15 cm the car brakes and scans. Unlike following, there is no upper band; beyond 15 cm it just drives forward. Note that `distance <= closeDistance` does not exclude `0`, so an invalid (timed-out) reading of 0 also triggers the brake-and-scan branch.
- **Scan and choose**: the servo sweeps to 180° (measure left), then 0° (measure right), then back to 90°. Each turn waits 300 ms so the servo settles before measuring. The car turns toward the side with the larger distance (more room).
- **Safe start**: `setup()` calls `stopMotor()` and centres the servo at 90° so the car does not lurch on power-on. Ranging uses the same `getDistance()` helper introduced in Experiment 2.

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

(1) The serial value is always 0 or a huge number: an invalid reading is filtered to 0, or the sensor is out of the 2–300 cm range. Check the wiring and point the sensor at a flat surface.

(2) The distance jumps around: the sensor is interfered with or the object is angled. Keep the sensor still and face a hard, flat object.

(3) The value never changes: Trig/Echo are swapped or disconnected. Trig = GPIO13, Echo = GPIO12.

For baud-rate or upload problems, see Chapter 4, Section 4.5 (`00_Introduction.md`).

##### **5.9.2 Experiment: Ultrasonic Following Car**

(4) The car does not follow: check the three bands — 30–50 cm forward, 10–30 cm stop, under 10 cm back. The thresholds must match the ones in the code. The back-up branch uses `distance > 0`, so a timed-out reading of 0 is excluded and does not make the car reverse.

##### **5.9.3 Experiment: Ultrasonic Avoidance Car**

(5) The car stops or turns when there is no obstacle: an invalid reading returns 0, and this experiment's condition `distance <= closeDistance` (15 cm) does not exclude 0, so a timed-out reading is treated as a near obstacle and makes the car brake and scan left and right. Check the wiring and aim the sensor at a flat surface; prop the car up while testing.

(6) The car crashes instead of avoiding: the reading never drops below `closeDistance` (15 cm), or the servo does not sweep. Check the sensor and the servo on GPIO42.

(7) It turns the wrong way: the code turns toward the side with the *larger* distance (more room). Swap the left/right comparison if your layout differs.

(8) The servo jitters: it is stalled at a limit or the measure happens before it settles. Keep the 300 ms waits after each turn.
