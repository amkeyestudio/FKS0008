### Lesson 6: Ultrasonic Sensing

#### **3.1 Introduction:**

<!-- FIGURE TODO: intro_l3.jpg — 本课场景图 -->

The car gets eyes. An HC-SR04 module measures distance by timing an echo, and a servo turns it into a scanning "neck". Three experiments build up: read a distance, follow a moving object, and dodge obstacles.

#### **3.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| HC-SR04 Ultrasonic Sensor ×1 | Servo ×1 |  |
| ![](../media/wps4.jpg) | ![](../media/wps10.jpg) |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **3.3 Experiment 1: Ultrasonic Sensor**

##### **3.3.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **3.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **3.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l3_e1_flow.svg)

##### **3.3.4 Code Explanation:**

**1. Pin Definitions and Variable Declaration**



We store the pin numbers in variables to make wiring modifications easier later. `duration` uses the `long` type because the time may be long; `distance` uses `int` to store whole centimeters.

**2. Setup Initialization**



Here, the serial communication speed and pin directions are set. Remember that Trig is used to "send commands", so it is an OUTPUT; Echo is used to "listen for commands", so it is an INPUT.

**3. Triggering the Ultrasonic Wave**



This is the standard startup sequence for the HC-SR04: pull low first, then pull high and hold for 10 microseconds, then pull low again. This is like pressing a doorbell to tell the sensor: "Hey, time to work!"

**4. Reading Time and Calculating**



`pulseIn` is the core function that automatically handles the "stopwatch timing" work for us.
In the calculation formula, `0.034` is the speed of sound (340 m/s = 0.034 cm/microsecond). Dividing by 2 is because the measured time is the total round-trip time of the sound ("there and back"), and we only need the one-way distance.

**5. Range Limitation**



Limit the ranging distance to within 2–300 cm, because ranging data becomes inaccurate if it exceeds 300 cm or falls below 2 cm.

**6. Serial Output**



Print the results to make it easy for us to view them on the computer. `println` adds a newline at the end so that each piece of data occupies its own line, making it look neater.


#### **3.4 Experiment 2: Ultrasonic Following Car**

##### **3.4.1 Expected Behavior:**

After uploading the code, we need to see if the car actually "sees" things.

**How to view data?** 
At the top of the programming software, find and open the **Serial Monitor**. The **Baud rate** (the "speaking speed" for the car and computer to chat) must be set to **115200** (matching `Serial.begin(115200)` in the code, otherwise you will see garbled text).

You should see lines of scrolling numbers displaying the current distance value, such as `Current distance: 45 cm`.

**Observe the car's actions:**

1.  **Away Test**: Block the front of the ultrasonic sensor with your hand or a book at a distance of 40 centimeters. You will find the car's two wheels rotating forward to approach you.
2.  **Following Test**: Slowly move your hand closer. When the distance is around 15-20 centimeters, the car should suddenly stop and stay quietly there. If you move your hand away beyond 50 centimeters, the car will also stop (preventing it from running away).
3.  **Avoidance Test**: Continue to bring your hand closer until the distance is less than 10 centimeters. The car should immediately back up, trying to increase the distance between itself and you.

If the car moves smoothly without strange shaking, congratulations! You have successfully built a following car with preliminary artificial intelligence! Give yourself a round of applause!

##### **3.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **3.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l3_e2_flow.svg)

##### **3.4.4 Code Explanation:**

To help you not only know *what* the code does, but *why* it does it, let's break down the code piece by piece:

1.  **Pin and Threshold Definitions**:
    *   The beginning of the code defines the ultrasonic sensor's `trigPin` and `echoPin`, as well as the four motor control pins.
    *   Three distance thresholds are defined: `safeDistance` (30cm), `closeDistance` (10cm), and `maxDistance` (50cm). These constants make subsequent logic checks clearer and make it easy for you to adjust the following distance at any time.
2.  **`setup()` Initialization**:
    *   `Serial.begin(115200)` starts serial communication for printing debug information on the computer.
    *   The `pinMode()` function sets Trig as an output, Echo as an input, and all motor control pins as outputs.
3.  **`loop()` Main Loop**:
    *   Each loop first calls `getDistance()` to obtain the distance.
    *   It uses an `if...else if...else` structure for conditional judgment. Pay special attention here to the combined use of the logical operators `&&` (AND) and `||` (OR) to ensure every distance range is accurately covered.
    *   The `delay(100)` at the end is very important; it controls the car's "reaction frequency", preventing frequent motor starts and stops that cause lagging.
4.  **`getDistance()` Ranging Function**:
    *   Strictly follows the timing requirements of the HC-SR04: pulls Trig low first, then gives a 10-microsecond high pulse, and finally pulls it low.
    *   Uses `pulseIn()` to read the high-level duration of the Echo pin.
    *   Calculates the distance using physics formulas, and includes abnormal value filtering for values `< 2` or `> 300` to prevent the car from making wrong moves when the sensor is interfered with.
5.  **Motion Control Functions**:
    *   `forward()` and `back()` switch motor directions by changing the high/low states of the direction pins (AIN/BIN).
    *   Outputs a PWM (Pulse Width Modulation) signal via `ledcWrite()` to control the motor speed. The parameter range is 0-255, with larger values corresponding to faster speeds.


#### **3.5 Experiment 3: Ultrasonic Obstacle-Avoidance Car**

##### **3.5.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **3.5.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **3.5.3 Flowchart:**

![Experiment 3 flowchart](./media/l3_e3_flow.svg)

##### **3.5.4 Code Explanation:**

To help everyone better understand how the code controls the smart car, we have divided the code into several core modules for detailed explanation:

**1. Library Import and Object Creation**



Imports the ESP32-specific servo control library and creates a servo object named `myServo`. Subsequently, the servo's rotation is controlled by calling the methods of this object.

**2. Pin and Parameter Definition**
The beginning of the code centrally defines the pin numbers for the ultrasonic sensor, servo, and motors, as well as the obstacle avoidance safety distance threshold `closeDistance`. Centrally defining pins and parameters makes it convenient for us to modify hardware wiring by simply changing the numbers here, without having to search everywhere in the code.

**3. `setup()` Initialization Function**
Executed once when the program starts up. It mainly completes the following tasks:

*   Initializes the serial port for outputting debugging information.
*   Sets the input and output modes for the ultrasonic Trig and Echo pins.
*   Sets the motor control pins to output mode, and calls `stopMotor()` to ensure the car is stationary in its initial state.
*   Configures the ESP32 PWM timer, initializes the servo object, and returns the servo to 90 degrees (straight ahead) to prevent erratic movement upon powering on.

**4. `loop()` Main Loop and Obstacle Avoidance Logic**
This is the "brain" of the smart car, continuously looping through the following logic:

*   **Front Ranging**: Calls `getDistance()` to obtain the distance directly ahead.
*   **Safety Judgment**: If the distance is greater than 15 cm, calls `forward()` to move straight.
*   **Obstacle Handling**: If the distance is less than or equal to 15 cm, enters the obstacle avoidance process:
    *   Controls the servo to turn to 180 degrees, measures the left distance, and stores it in `leftDistance`.
    *   Controls the servo to turn to 0 degrees, measures the right distance, and stores it in `rightDistance`.
    *   Returns the servo to the center at 90 degrees.
    *   Compares `leftDistance` and `rightDistance`; whichever side has a greater distance, calls `left()` or `right()` to turn in that direction.
    *   Turns for 500 milliseconds and then stops, waiting for the next loop detection.

**5. `getDistance()` Ranging Function**
Encapsulates the standard timing for ultrasonic ranging: first pulls Trig low, then gives a 10-microsecond high level trigger, and finally uses `pulseIn()` to read the Echo high level duration. The actual distance is calculated using the formula `time * 0.034 / 2`, and an effective range filter of 2~300 cm is added to weed out abnormal data.

**6. Motion Control Functions**
`forward()`, `back()`, `left()`, `right()`, and `stopMotor()` respectively encapsulate the five basic motion states of the smart car. Direction is determined by combining high and low levels on the direction pins (`AIN/BIN`), and car speed is controlled by outputting PWM waves via `ledcWrite()` to the speed pins (`AEN/BEN`).

#### **3.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Ultrasonic | Trig IO13, Echo IO12; valid range 2–300 cm |
| Follow thresholds | 10 / 30 / 50 cm (close / safe / max) |
| Avoid threshold | 15 cm |
| Pan servo | IO42; scans 0°–180° |

#### **3.7 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Ultrasonic | TRIG / ECHO | GPIO 13 / 12 | Range finding |
| Pan servo | Signal | GPIO 42 | Carries the ultrasonic |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **3.8 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **3.8.1 Experiment: Ultrasonic Sensor**

(1) The Serial Monitor shows all 0s or garbled text.
Cause: The baud rate setting might be incorrect, or the wiring is loose.
Solution: First check whether 115200 is selected in the lower right corner of the Serial Monitor. If it still doesn't work, check if VCC is connected to 5V and GND is properly connected.

(2) The distance values jump around significantly and are unstable.
Cause: Ultrasonic waves are easily affected by absorption from soft objects (such as clothes, curtains), or there is other ultrasonic interference in the environment.
Solution: Try testing facing hard, flat surfaces (such as walls,    w books). You can also add a simple filtering algorithm in the code (such as taking the average of 5 measurements), but this is advanced content and beginners can ignore it for now.

(3) No matter how you move your hand, the distance shows the same fixed value.
Cause: The Trig or Echo pins might be swapped, or the pin numbers were written incorrectly in the code.
Solution: Check the wiring table to confirm that Trig is connected to io5 and Echo is connected to io18. Check whether the `trigPin` and `echoPin` definitions in the code match the wiring.

(4) The sensor heats up severely.
Cause: VCC and GND were reversed, causing a short circuit.
Solution: **Immediately disconnect the USB connection!** Check if the red wire is connected to VCC and the black wire is connected to GND. Reconnect power only after confirming everything is correct.

##### **3.8.2 Experiment: Ultrasonic Following Car**

As a beginner, you are bound to fall into a few pitfalls. Don't be discouraged; these are the necessary "trials" to becoming a master. If you encounter issues, check them against the "Pitfall Guide" below to troubleshoot:

**Pitfall 1: The distance displayed on the serial monitor is always 0 or a very large number (like 3000+)**

*   **Cause**: It might be a loose connection, meaning the signal didn't get through; or Trig/Echo are swapped; or there might be strong acoustic interference around, or something blocking the front of the sensor.
*   **Solution**: Check if pins 13 and 12 are connected correctly and plugged in tightly. Make sure there are no obstructions on the front of the sensor (the two metal cylinder "eyes"). Try unplugging the USB cable and plugging it back in to restart the development board.

**Pitfall 2: The car only turns to one side, or spins in place**

*   **Cause**: The wiring polarity of one of the motors is reversed, or the control logic of the left and right motors is inconsistent (e.g., the left goes forward, but the right goes backward).
*   **Solution**: Check the `forward` function in the code to ensure the direction pin voltage states of the left and right motors are consistent (both HIGH or both LOW). If a motor on one side still spins backward, the simplest physical fix is: power off, and swap the two wires connecting that motor to the driver module.

**Pitfall 3: The car's reactions are sluggish, or it stutters**

*   **Cause**: The `delay(100)` pause time in the code is too long, making the car "slow to react"; or the battery power is insufficient, making the motor "weak" (insufficient torque).
*   **Solution**: Try changing `delay(100)` in the code to `delay(50)` to make it react faster. If the battery voltage is low (the car runs weakly), please charge the battery or replace it with a new one.

**Pitfall 4: The ultrasonic sensor gets very hot, even burning to the touch**

*   **Cause**: VCC (positive) and GND (negative) are reversed, or connected to the wrong voltage pin, causing a short circuit.
*   **Solution**: **Cut off the power immediately!** Check if VCC is connected to 5V and GND is connected to GND. Confirm they are not reversed. Wait for the sensor to cool down before checking the circuit again.

**Pitfall 5: Code upload fails, prompting "Connection timeout" or "Board not found"**

*   **Cause**: The USB cable can only charge and cannot transmit data; or the wrong development board model or serial port (COM port) was selected in the software.
*   **Solution**: Switch to a USB cable that is confirmed to transmit data. In the software's "Tools" menu, reselect the correct board (ESP32S3) and the corresponding port number.

##### **3.8.3 Experiment: Ultrasonic Obstacle-Avoidance Car**

(1) The Serial Monitor displays Distance: 0 cm, but there is clearly something in front.

*   **Cause**: The wiring may be loose, or Trig and Echo are swapped. Alternatively, there might be environmental noise interference, or the obstacle surface is sound-absorbing (such as soft sponge).
*   **Solution**: Check whether IO13 and IO12 are connected correctly. Ensure that the ultrasonic module is facing a hard, flat obstacle. Try testing at a different angle or against a different background (such as cardboard).

(2) The smart car keeps spinning in circles and won't go straight.

*   **Cause**: The wiring logic of the left and right motors is inconsistent, or one of the motor wires is reversed.
*   **Solution**: Observe the `forward` function in the code to ensure that the `HIGH/LOW` combination for both wheels makes them spin forward. If you are not sure, you can test each motor individually and adjust the jumper wire positions until both wheels spin forward.

(3) The smart car does not stop when encountering an obstacle, but crashes directly into it.

*   **Cause**: The `closeDistance` threshold is set too small, or the `delay` time is too short, causing it to react too slowly.
*   **Solution**: Change `closeDistance` in the code to 20 or 30 to increase reaction space. Check the battery level; insufficient battery power will lead to decreased motor torque and delayed braking.

(4) The servo jitters instead of rotating, or the rotation angle is incorrect.

*   **Cause**: Insufficient power supply for the servo, or mismatched pulse width parameter settings.
*   **Solution**: Ensure that the red wire of the servo is connected to 5V or VIN, not the 3.3V pin. If you are using a non-SG90 model servo, please modify the pulse width parameters in `myServo.attach(servoPin, 500, 2400);` (e.g., change them to 1000, 2000).

(5) Error "Connection Error" when uploading code.

*   **Cause**: The ESP32S3 Pro may need to enter download mode, or the USB cable can only charge and cannot transfer data.
*   **Solution**: Press and hold the `BOOT` button on the board, click upload, and release it after seeing the prompt. Make sure you are using a high-quality data cable.


* **Strictly Prohibit Short Circuits**: Never let the positive and negative terminals of the battery touch each other directly, nor let the output ends of the motor driver short-circuit. This will instantly burn out components or cause the battery to overheat.

* **Lift Testing**: When debugging motor directions and servo angles, it is recommended to prop up the smart car so the wheels are suspended in the air, preventing it from running around randomly and damaging items or injuring people.

