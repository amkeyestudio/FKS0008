# 3.16 WiFi Controlled Smart Car

## 3.16.1 Lesson Introduction

Previously, we learned how to connect the ESP32S3 to WiFi and implemented a simple web page display. Next, we will comprehensively upgrade this functionality.

In this lesson the car becomes a four-in-one machine. The same web page still drives the wheels and the mechanical claw by hand, but it can also switch the car into three autonomous modes — **line tracking**, **obstacle avoidance** and **following**. To make that possible we add a five-channel line-tracking module, a 16×8 LED matrix, and split the single servo into two: one for the claw, one for the ultrasonic pan. You still need nothing but a phone browser — no app, no extra remote.

## 3.16.2 Lesson Objectives

*   **Implement Remote Control**: Be able to write code that receives commands from mobile web buttons and controls the motion state of the car (forward, backward, left turn, right turn, stop).
*   **Extended Peripheral Control**: Control two servos from the webpage — the mechanical claw (open / close) and the ultrasonic pan (turn left / right) — and read the distance measured by the ultrasonic sensor.
*   **Switch Working Modes**: Understand how one page can put the car into four different states (manual, line tracking, avoidance, following), and why the mode has to be stored in a variable that the main loop keeps checking.
*   **Read Five Sensors with Two Wires**: Learn how the PCF8574 I2C expander turns five line-tracking probes into a single byte, and how that byte is decoded into a five-bit state.
*   **Drive a Dot Matrix**: Understand the bit-banged "I2C-like" timing that pushes a 16×8 bitmap into the AiP1640 driver chip.
*   **Debug Network Issues**: Learn to read the Serial Monitor to resolve common WiFi connection failures or webpage access problems.

## 3.16.3 Lesson Equipment

| Component Name     | Specification/Model                 | Quantity | Remarks                                                      |
| :----------------- | :---------------------------------- | :------- | :----------------------------------------------------------- |
| Main Control Board | ESP32S3 Pro Development Board       | 1        | Core controller, with built-in WiFi and Bluetooth            |
| Expansion Board    | ESP32S3 Pro Expansion Board         | 1        | Integrated with DRV8835 motor drive and I2C interface        |
| Battery Case       | 6x AA battery case                  | 1        | Batteries provided by user, powers the motors and board      |
| Geared Motor       | TT Motor with wheels                | 2        | Drives the smart car movement                                |
| Ultrasonic Module  | HC-SR04 or compatible module        | 1        | Mounted on the pan servo to measure distance                 |
| Servo              | SG90 or MG90S                       | 2        | 1 ships with the kit; the front gripper (claw) servo is an optional extension |
| Line Tracking Module | Five-channel sensor with PCF8574  | 1        | Reports five probes at once over I2C (SDA / SCL)             |
| LED Matrix         | 8x16 AiP1640 Driver                 | 1        | Keyestudio 8x16 LED Matrix Board|

> **Note**: The packing list ships **one** servo. The **front gripper (claw) servo is an optional extension** and has to be purchased separately. This sketch nevertheless drives both servos, so nothing has to be changed after you add the second one. Running this program on a standard car without the gripper servo does no harm — the `Open` / `Close` buttons simply have no visible effect, while every other function (driving, `Pan-L` / `Pan-R`, Line Track, Avoidance, Follow) works exactly as described.

## 3.16.4 Lesson Principles

### 1. WiFi Connection Principle: Equipping the Brain with "Ears"

The ESP32S3 Pro development board has a built-in WiFi chip, which is like equipping the car's brain with a pair of sensitive "ears." When we tell it our home WiFi name (SSID) and password, it sends a request to the router: "Hello, I am ESP32, I want to join your network." After verifying that the password is correct, the router assigns it a unique "house number," which is the **IP address** (e.g., `192.168.1.105`). With this IP address, other devices on the same WiFi network (such as your phone) can find it.

### 2. Network Protocol Explanation: HTTP is the Universal "Language"

In this lesson, we use the **HTTP protocol**. You can think of HTTP as a standard "letter format." When you enter the IP address in your mobile browser, your phone acts like a postman, sending a "letter" (request) to the ESP32. Upon receiving the letter, the ESP32 replies with a "letter" (response) containing the webpage content. Because HTTP is the most fundamental language of the internet, any phone, tablet, or computer can understand it without installing special software.

### 3. Application Scenario: The Webpage is the Remote Control

Traditional remote controllers require infrared rays and dedicated receiving heads, which have short ranges and directional limitations. Through a Web Server, the ESP32S3 Pro becomes a miniature website host. We write the HTML page (including buttons) directly in the code; when the phone accesses it, the ESP32 sends this page to the phone. When you click a button on the webpage, the phone sends a specific URL back to the ESP32 (such as `/cmd?move=forward` or `/cmd?mode=line`), and upon detecting this URL, the ESP32 knows what you want, thereby controlling the motors.

### 4. Differential Steering: Why Two Wheels Can Turn a Car

A car with two driven wheels has no steering gear. It turns by making the two wheels travel at different speeds:

*   **Both wheels forward at the same speed** → straight line.
*   **Left wheel slower than the right** → the car curves to the left.
*   **Left wheel reversed, right wheel forward** → the car spins left around its own centre.

So "steering" is really just "who is faster". In the code this idea is expressed by a single function:

```cpp
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);
  ...
}
```

The sign of the number carries the direction: a positive value means "drive forward", a negative value means "drive backward", and the absolute value becomes the PWM duty cycle (0–255). One function therefore covers forward, backward, and every turning radius in between — you only have to choose two numbers.

### 5. Five-Channel Line Tracking: Five Sensors, Two Wires

A line-tracking probe is simply an infrared reflector: it emits light and measures how much comes back. Black tape absorbs the light, white paper reflects it. One probe therefore answers a single yes/no question — "is there black under me?" — and five probes together describe **where** the line is relative to the car.

Five probes would normally cost five GPIO pins. Here they are read through a **PCF8574** I2C expander instead, which costs only two pins (SDA / SCL) and returns all eight of its inputs in one byte. That byte is then compressed into a five-bit state:

```cpp
uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;
```

Reading `0b00100` means "only the middle probe sees black" — perfectly centred. `0b01100` means "the middle and the left probe see black" — the line has drifted to the left of the car. A single `switch` on that number is enough to decide the next motor command, which is exactly what the tracking mode does.

### 6. Ultrasonic Ranging and Two Judgement Rules

The HC-SR04 measures distance by timing an echo. The code sends a 10 µs pulse on TRIG, then waits for ECHO to go high and measures how long it stays high:

```cpp
duration = pulseIn(echoPin, HIGH, 25000); // 25 ms timeout
distance = duration * 0.034 / 2;          // sound travels ~0.034 cm per µs
```

The division by two is there because the sound has to travel to the obstacle **and back**.

The same distance number is reused by two different modes, with two different sets of thresholds:

| Mode | Constant | Value | Meaning |
| :--- | :------- | :---- | :------ |
| Following | `closeDistanceFollow` | 10 cm | Closer than this → back away |
| Following | `safeDistance` | 30 cm | 10–30 cm → hold position, do not move |
| Following | `maxDistance` | 50 cm | 30–50 cm → drive forward; beyond 50 cm → stop |
| Avoidance | `closeDistanceAvoid` | 15 cm | Closer than this → stop and scan left / right |

> **Important**: `getDistance()` returns **0** when the reading is invalid (no echo, or outside the 2–300 cm window). Treat 0 as "I do not know", not as "the road is clear".

### 7. AiP1640 Dot Matrix: An I2C-Like Timing

The 16×8 matrix is driven by an AiP1640 chip. It speaks a two-wire protocol that looks like I2C but carries no address — the chip simply accepts whatever arrives. Three commands are all we need:

| Command | Byte | Meaning |
| :------ | :--- | :------ |
| Data command | `0x40` | The following bytes are display data, addresses increment automatically |
| Address command | `0xC0` | Start writing at display address 0 |
| Display control | `0x8F` | Display on, maximum brightness |

Each transaction is framed by a START (DIN falls while CLK is high) and a STOP (DIN rises while CLK is high), and every byte is shifted out bit by bit: put the bit on DIN while CLK is low, latch it while CLK is high. That is precisely what `IIC_start()`, `IIC_send()` and `IIC_end()` do.

## 3.16.5 Wiring Instructions

Before starting the wiring, make sure all equipment is powered off. We will focus on connecting the motor driver module, the two servos, the ultrasonic module and the line-tracking module to the ESP32S3 Pro expansion board.

### Detailed Wiring Table

| Module Name                 | Module Pin              | ESP32S3 Pro Pin                       | Description                                                  |
| :-------------------------- | :---------------------- | :------------------------------------ | :----------------------------------------------------------- |
| **Left Motor (Channel A)**  | Direction Control (AIN) | GPIO 40                               | Controls left motor forward/reverse                          |
|                             | Speed Control (AEN)     | GPIO 41                               | PWM signal controls left motor speed                         |
| **Right Motor (Channel B)** | Direction Control (BIN) | GPIO 38                               | Controls right motor forward/reverse                         |
|                             | Speed Control (BEN)     | GPIO 21                               | PWM signal controls right motor speed                        |
| **Claw Servo**              | Signal (Signal)         | GPIO 11                               | Opens and closes the mechanical claw                         |
| **Pan Servo**               | Signal (Signal)         | GPIO 42                               | Rotates the ultrasonic module left / right                   |
| **Ultrasonic Module**       | Trigger Pin (TRIG)      | GPIO 13                               | Sends ultrasonic signal                                      |
|                             | Echo Pin (ECHO)         | GPIO 12                               | Receives reflected ultrasonic signal                         |
| **Line Tracking (PCF8574)** | SDA                     | GPIO 8                                | I2C data line, five probes read as one byte                  |
|                             | SCL                     | GPIO 9                                | I2C clock line                                               |
|                             | VCC / GND               | 3.3V / GND                            | Power for the expander board                                 |
| **LED Matrix**              | CLK                     | GPIO 9                                | Clock line, shares the I2C clock pin                         |
|                             | DIN                     | GPIO 8                                | Data line, shares the I2C data pin                           |
| **Power Supply**            | Positive (VCC/VM)       | Battery case positive                 | Provides power for the motor driver                          |
|                             | Negative (GND)          | Battery case negative / Dev board GND | **Must share common ground**, ensuring consistent signal reference levels |

## 3.16.6 Example Program

This code implements the following functions: connects to WiFi, starts a Web server, and serves a control page that offers four working modes. In **Manual Mode** the buttons drive the wheels, the claw and the ultrasonic pan; in **Line Track**, **Avoidance** and **Follow** mode the main loop runs the corresponding autonomous routine instead.

> **Note**: The web page is not written inside the `.ino` file. It lives in the accompanying header `webpage.h`, which must stay in the same folder as the `.ino` file. Its full content is listed in 3.16.7 (§8).

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <PCF8574.h>
#include "webpage.h" // Include webpage HTML code file

// ================= WiFi Configuration =================
const char* ssid = "your WiFi SSID";        // Modify to your WiFi SSID
const char* password = "your WiFi Password";   // Modify to your WiFi Password

// ================= Global Objects =================
WebServer server(80); // Web server listening on port 80
Servo myClaw;         // Claw servo (IO11)
Servo myPan;          // Ultrasonic pan servo (IO42)

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (Left wheel)
#define MOTOR_AEN 41  // Motor A PWM speed control (Left wheel)
#define MOTOR_BIN 38  // Motor B direction control (Right wheel)
#define MOTOR_BEN 21  // Motor B PWM speed control (Right wheel)

// ================= Ultrasonic Pin Definitions =================
const int trigPin = 13;  // Ultrasonic trigger pin (IO13)
const int echoPin = 12;  // Ultrasonic echo pin (IO12)

// ================= Claw Servo Configuration =================
const int SERVO_PIN = 11;          // Claw servo signal pin
const int CLAW_OPEN_ANGLE = 140;   // Claw open angle
const int CLAW_CLOSE_ANGLE = 90;   // Claw close angle
const int SERVO_STEP = 10;         // Servo adjustment step
int servoAngle = CLAW_CLOSE_ANGLE;  // Current claw angle, default closed
int panAngle = 90;                  // Current pan servo angle, default centered

// ================= 16*8 Dot Matrix Parameters (AiP1640) =================
#define CLK_Pin 9   // Clock pin (IO9)
#define DIN_Pin 8   // Data pin (IO8)

// Smiley face bitmap data (16 bytes)
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// ================= Line Tracking Sensor Definitions (PCF8574 I2C Extension) =================
PCF8574 pcf8574(0x20);             // I2C extension board at address 0x20
#define OUTA P4  // Far Left
#define OUTB P0  // Left
#define OUTC P1  // Middle
#define OUTD P2  // Right
#define OUTE P3  // Far Right

const int BASE_SPEED = 190;  // Line tracking base speed
const int SPIN_SPEED = 210;  // Line tracking differential spin speed
uint8_t lastDir = 0;         // Record deviation direction for off-track recovery

// ================= Ultrasonic Follow Parameters =================
const long safeDistance = 30;        // Upper limit of safe following distance
const long closeDistanceFollow = 10; // Lower limit of safe following distance
const long maxDistance = 50;         // Maximum following distance threshold

// ================= Ultrasonic Avoidance Parameters =================
const long closeDistanceAvoid = 15;  // Obstacle avoidance trigger distance threshold
long leftDistance = 0;               // Distance measured on the left
long rightDistance = 0;              // Distance measured on the right

// ================= Working Mode =================
String carMode = "manual"; // Working mode: manual / line / avoid / follow

// Function prototypes
void matrix_display(unsigned char matrix_value[]);
void IIC_start();
void IIC_send(unsigned char send_data);
void IIC_end();

// ================= Motor Control Functions =================
// Set motor PWM speeds
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);
  ledcWrite(MOTOR_BEN, rightSpeed);
}

// Drive motors with bidirectional differential speed control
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

// Move forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); 
  digitalWrite(MOTOR_BIN, HIGH); 
  setMotor(leftSpeed, rightSpeed);
}

// Move backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  
  digitalWrite(MOTOR_BIN, LOW);  
  setMotor(leftSpeed, rightSpeed);
}

// Turn left
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  
  digitalWrite(MOTOR_BIN, HIGH); 
  setMotor(leftSpeed, rightSpeed);
}

// Turn right
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); 
  digitalWrite(MOTOR_BIN, LOW);  
  setMotor(leftSpeed, rightSpeed);
}

// Stop motors
void stopMotor() {
  setMotor(0, 0);
}

// ================= Ultrasonic Distance Measurement Function =================
int getDistance() {
  long duration;  
  int distance;   

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2); 
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 25000); // 25ms timeout
  distance = duration * 0.034 / 2;

  // Filter out invalid readings beyond valid sensor range
  if (distance < 2 || distance > 300) {
    distance = 0; 
  }
  return distance;
}

// ================= 1. 5-Channel Line Tracking Mode Logic =================
void runLine() {
  // Read all sensor pins from PCF8574 simultaneously
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();
  
  // Invert input logic: 1 indicates black line detected
  int A = !val.p4; 
  int B = !val.p0; 
  int C = !val.p1; 
  int D = !val.p2; 
  int E = !val.p3; 

  // Combine 5 sensor values into a 5-bit binary state
  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  switch (state) {
    case 0b00100: 
    case 0b01110: 
    case 0b11111: 
      // Centered on track: move straight forward
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;
    case 0b01100: 
      // Slight left deviation: veer left
      driveMotors(BASE_SPEED * 0.5, BASE_SPEED);
      lastDir = 1;
      break;
    case 0b01000: 
    case 0b11100: 
      // Moderate left deviation: pivot left
      driveMotors(0, BASE_SPEED);
      lastDir = 1;
      break;
    case 0b11000: 
    case 0b10000: 
      // Severe left deviation: spin left in place
      driveMotors(-SPIN_SPEED, SPIN_SPEED);
      lastDir = 1;
      break;
    case 0b00110: 
      // Slight right deviation: veer right
      driveMotors(BASE_SPEED, BASE_SPEED * 0.5);
      lastDir = 2;
      break;
    case 0b00010: 
    case 0b00111: 
      // Moderate right deviation: pivot right
      driveMotors(BASE_SPEED, 0);
      lastDir = 2;
      break;
    case 0b00011: 
    case 0b00001: 
      // Severe right deviation: spin right in place
      driveMotors(SPIN_SPEED, -SPIN_SPEED);
      lastDir = 2;
      break;
    case 0b00000:
      // Off track: search for line based on last recorded direction
      if (lastDir == 1) {
        driveMotors(-SPIN_SPEED, SPIN_SPEED);
      } else if (lastDir == 2) {
        driveMotors(SPIN_SPEED, -SPIN_SPEED);
      } else {
        driveMotors(0, 0);
      }
      break;
    default:
      break;
  }
  delay(2);
}

// ================= 2. Ultrasonic Follow Mode Logic =================
void runFollow() {
  long distance = getDistance();

  if (distance > safeDistance && distance <= maxDistance) {  
    // Target is moving away: drive forward to catch up
    forward(150, 150);
  } else if ((distance >= closeDistanceFollow && distance <= safeDistance) || distance > maxDistance) {  
    // Target within safe zone or out of range: stop
    stopMotor();
  } else if (distance < closeDistanceFollow && distance > 0) {  
    // Target too close: back away
    back(105, 150);
  }
  delay(100);
}

// ================= 3. Ultrasonic Obstacle Avoidance Mode Logic =================
void runAvoidance() {
  long distance = getDistance();

  if (distance <= closeDistanceAvoid && distance > 0) {
    // Obstacle detected ahead: stop and scan surroundings
    stopMotor();
    myPan.write(180); // Rotate ultrasonic sensor to the left
    delay(300);                    
    leftDistance = getDistance(); // Measure left clearance distance
    delay(100);                    

    myPan.write(0);   // Rotate ultrasonic sensor to the right
    delay(300);                     
    rightDistance = getDistance(); // Measure right clearance distance
    delay(100);                    

    myPan.write(90);  // Center ultrasonic sensor back to forward
    panAngle = 90;    // Keep the tracking variable in sync with the servo

    // Turn toward the direction with more clearance
    if (leftDistance > rightDistance) {
      left(255, 255);
    } else {
      right(255, 255);
    }
    delay(500);
  } else {
    // Path is clear: drive forward
    forward(150, 150);
  }
  delay(100);
}

// ================= Mode Switch Function =================
void setMode(String m) {
  if (m == "manual" || m == "line" || m == "avoid" || m == "follow") {
    carMode = m;
    stopMotor(); // Stop motors when switching modes
    if (m == "manual") {
      myPan.write(90);  // Center pan servo in manual mode
      panAngle = 90;    // Keep the tracking variable in sync with the servo
    }
  }
}

// ================= Web Server Request Handling =================
void handleCmd() {
  // Handle working mode switch requests
  if (server.hasArg("mode")) {
    setMode(server.arg("mode"));
    server.send(200, "text/plain", "OK");
    return;
  }

  // Handle manual movement and servo commands
  String moveCommand = server.arg("move");

  if (moveCommand == "forward") forward(200, 200);
  else if (moveCommand == "backward") back(200, 200);
  else if (moveCommand == "left") left(200, 200);
  else if (moveCommand == "right") right(200, 200);
  else if (moveCommand == "stop") setMode("manual"); 
  else if (moveCommand == "servo_plus") {
    // Increase pan angle: turn the ultrasonic pan servo to the left
    panAngle = min(180, panAngle + SERVO_STEP);
    myPan.write(panAngle);
  }
  else if (moveCommand == "servo_minus") {
    // Decrease pan angle: turn the ultrasonic pan servo to the right
    panAngle = max(0, panAngle - SERVO_STEP);
    myPan.write(panAngle);
  }
  else if (moveCommand == "claw_open") {
    // Open claw fully
    servoAngle = CLAW_OPEN_ANGLE;
    myClaw.write(servoAngle);
  }
  else if (moveCommand == "claw_close") {
    // Close claw fully
    servoAngle = CLAW_CLOSE_ANGLE;
    myClaw.write(servoAngle);
  }

  server.send(200, "text/plain", "OK");
}

// ================= Initialization Setup =================
void setup() {
  Serial.begin(115200);

  // 1. Initialize 16*8 dot matrix pins and display smiley face
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  delay(10);
  matrix_display(smile);

  // 2. Initialize I2C bus at 400kHz
  Wire.begin();
  Wire.setClock(400000);

  // 3. Initialize ultrasonic sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // 4. Initialize motor direction and PWM pins
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);

  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  stopMotor();

  // 5. Initialize servo pins and positions
  myClaw.attach(SERVO_PIN);
  myClaw.write(servoAngle);

  myPan.setPeriodHertz(50);
  myPan.attach(42, 500, 2400);
  myPan.write(90);

  // 6. Initialize PCF8574 line tracking expansion board
  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  // 7. Initialize WiFi in Station mode and wait for connection
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // 8. Configure web server routing endpoints
  server.on("/", []() {
    server.send_P(200, "text/html; charset=UTF-8", index_html);
  });
  server.on("/cmd", handleCmd);
  server.on("/distance", []() {
    server.send(200, "text/plain", String(getDistance())); 
  });

  server.begin();
  Serial.println("Web Server Started! Current Mode: manual");
}

// ================= Main Loop =================
void loop() {
  server.handleClient(); // Handle incoming HTTP requests

  // Execute selected autonomous mode logic
  if (carMode == "line") {
    runLine();
  }
  else if (carMode == "avoid") {
    runAvoidance();
  }
  else if (carMode == "follow") {
    runFollow();
  }
}

// ================= AiP1640 Dot Matrix Communication Timing =================

// I2C start condition: pull DIN low while CLK is high
void IIC_start() {
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
}

// Send one byte: change DIN on CLK low, latch on CLK high
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);
    delayMicroseconds(5);
    
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(5);
    
    digitalWrite(CLK_Pin, HIGH);
    delayMicroseconds(5);
    
    send_data = send_data >> 1;
  }
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
}

// I2C stop condition: pull DIN high while CLK is high
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(5);
}

// Write display buffer and turn on screen
void matrix_display(unsigned char matrix_value[]) {
  // Set data command: automatic address increment mode
  IIC_start();
  IIC_send(0x40);
  IIC_end();
  
  // Set address command: start at display address 0xC0 and send 16 bytes
  IIC_start();
  IIC_send(0xC0);
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  // Display control command: turn on display with maximum brightness (0x8F)
  IIC_start();
  IIC_send(0x8F);
  IIC_end();
}
```

## 3.16.7 Code Explanation

To help you better understand the running mechanism of the code, we have divided it into the following core parts for detailed explanation:

### 1. Header Files and Global Objects

*   `WiFi.h` and `WebServer.h`: Official network libraries provided by ESP32, used for connecting to WiFi and handling HTTP requests.
*   `ESP32Servo.h`: A servo control library optimized for ESP32. Two servo objects are created: `myClaw` on GPIO11 and `myPan` on GPIO42.
*   `Wire.h` and `PCF8574.h`: The I2C bus and the expander chip driver, used to read the five line-tracking probes.
*   `webpage.h`: A custom header file holding the `index_html` string, which contains the HTML, CSS and JavaScript of the front end.

Three state variables keep the whole program coherent:

```cpp
String  carMode    = "manual"; // manual / line / avoid / follow
int     servoAngle = CLAW_CLOSE_ANGLE; // current claw angle
int     panAngle   = 90;               // current pan angle
```

`carMode` is the "gear" of the car: the main loop reads it every cycle and decides which routine to run. The two angle variables mirror the physical position of the two servos, so an incremental command (`+10°`) always starts from where the servo actually is.

### 2. Motor and Motion Control Logic

*   **PWM Speed Control**: `ledcAttach()` binds a GPIO to a PWM channel (1 kHz, 8-bit), and `ledcWrite()` sets the duty cycle from 0 to 255.
*   **Signed Speed**: `driveMotors()` accepts −255…255. A negative value flips the direction pin and uses the absolute value as the duty cycle, so a single call can express "left wheel backwards, right wheel forwards".
*   **Differential Steering**: `left()` drives the left wheel in reverse while the right wheel goes forward, so the car spins left around its own centre.

### 3. Ultrasonic Ranging

`getDistance()` triggers a measurement and converts the echo time into centimetres. Two details matter:

*   The `pulseIn()` timeout is 25 ms, which caps the measurable range at roughly 4 m.
*   Readings below 2 cm or above 300 cm are forced to **0**, which means "invalid" rather than "zero distance". Every mode must decide for itself what to do with a 0 — see the FAQ in 3.16.9.

### 4. Dot Matrix Driver

`IIC_start()` / `IIC_send()` / `IIC_end()` reproduce the AiP1640 timing with plain `digitalWrite()` and `delayMicroseconds(5)`. `matrix_display()` then sends the three commands in order: `0x40` (next bytes are data), `0xC0` (start at address 0) plus sixteen bytes of bitmap, and finally `0x8F` (display on, full brightness).

The bitmap is stored as sixteen bytes, one byte per column — `smile[]` draws a smiling face at boot, which doubles as a "the board is alive" indicator.

### 5. Five-Channel Line Tracking

`runLine()` reads the expander once, inverts the logic (the probes output 0 on black), and packs the five results into one number. The `switch` then turns that number into a motor command:

| State (A B C D E) | Line position | Motor command (left, right) | Result |
| :---------------- | :------------ | :-------------------------- | :----- |
| `00100` `01110` `11111` | Centred / crossing | `BASE_SPEED, BASE_SPEED` | Straight ahead |
| `01100` | Drifted left | `BASE_SPEED/2, BASE_SPEED` | Veer left |
| `01000` `11100` | Further left | `0, BASE_SPEED` | Pivot left |
| `11000` `10000` | Far left | `−SPIN_SPEED, SPIN_SPEED` | Spin left in place |
| `00110` | Drifted right | `BASE_SPEED, BASE_SPEED/2` | Veer right |
| `00010` `00111` | Further right | `BASE_SPEED, 0` | Pivot right |
| `00011` `00001` | Far right | `SPIN_SPEED, −SPIN_SPEED` | Spin right in place |
| `00000` | Line lost | depends on `lastDir` | Spin back towards the last seen side |
| any other pattern | Ambiguous | none | Keeps the previous command |

`lastDir` remembers which side the line disappeared on, so the car searches in the direction it last saw the line instead of guessing.

### 6. Avoidance and Following

Both modes reuse `getDistance()`, but their strategies differ:

*   `runAvoidance()` fires whenever an obstacle is closer than 15 cm. It stops, swings the pan servo to 180° and then to 0° to measure the clearance on both sides, returns the pan to 90°, and finally turns towards the roomier side.
*   `runFollow()` keeps the car at a comfortable distance: 30–50 cm drive forward, 10–30 cm hold still, closer than 10 cm back away.

Both routines contain `delay()` calls, which means the web server is briefly unresponsive while they run — pressing a button during avoidance may take up to about a second to react. That is normal for this project.

### 7. Mode Switching and Command Dispatch

`handleCmd()` is the single entry point for every request. It first checks whether a **mode** was requested, then falls back to **move** commands:

```cpp
if (server.hasArg("mode")) { setMode(server.arg("mode")); ... return; }
String moveCommand = server.arg("move");
```

`setMode()` only accepts the four legal names, stops the motors on every switch, and re-centres the pan servo when returning to manual mode. Note that pressing `■` also goes through `setMode("manual")` — that is deliberate, so the stop button always brings the car back under manual control.

| Button | Request sent | Branch | Action |
| :----- | :----------- | :----- | :----- |
| `↑` | `/cmd?move=forward` | `forward(200,200)` | Both wheels forward |
| `↓` | `/cmd?move=backward` | `back(200,200)` | Both wheels reverse |
| `←` | `/cmd?move=left` | `left(200,200)` | Spin left |
| `→` | `/cmd?move=right` | `right(200,200)` | Spin right |
| `■` | `/cmd?move=stop` | `setMode("manual")` | Stop and return to manual |
| `Pan-L` | `/cmd?move=servo_plus` | `panAngle += 10` | Pan servo turns left |
| `Pan-R` | `/cmd?move=servo_minus` | `panAngle -= 10` | Pan servo turns right |
| `Open` | `/cmd?move=claw_open` | `servoAngle = 140` | Claw opens |
| `Close` | `/cmd?move=claw_close` | `servoAngle = 90` | Claw closes |
| `Line Track` | `/cmd?mode=line` | `carMode = "line"` | Enter tracking mode |
| `Avoidance` | `/cmd?mode=avoid` | `carMode = "avoid"` | Enter avoidance mode |
| `Follow` | `/cmd?mode=follow` | `carMode = "follow"` | Enter following mode |
| `Manual Mode` | `/cmd?mode=manual` | `carMode = "manual"` | Back to manual |

![image-20260920095951063](./media/image-20260920095951063.png)

### 8. Front-end Page (`webpage.h`)

The complete page source is listed below. Keep the file in the same folder as the `.ino` sketch.

```cpp
#ifndef WEBPAGE_H
#define WEBPAGE_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
body{font-family:Arial;text-align:center;background:#f4f4f4;margin:10px}
.card{background:#fff;border-radius:12px;padding:10px;max-width:500px;margin:auto}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.mode-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-bottom:10px}
button{height:70px;font-size:20px;border:none;border-radius:12px;color:#fff;cursor:pointer}
.mode-btn{height:45px;font-size:16px;background:#3F51B5}
.f{background:#4CAF50}.b{background:#F44336}.l{background:#FF9800}
.r{background:#2196F3}.s{background:#666}.x{background:#009688}.v{background:#9C27B0}
</style></head><body>
<div class="card">
<h2>ESP32 Smart Car</h2>
<p>Ultrasonic: <span id="d">0</span> cm</p>
<p id="st">Status: Manual</p>

<div class="mode-grid">
<button class="mode-btn" onclick="setMode('line')">Line Track</button>
<button class="mode-btn" onclick="setMode('avoid')">Avoidance</button>
<button class="mode-btn" onclick="setMode('follow')">Follow</button>
<button class="mode-btn" onclick="setMode('manual')">Manual Mode</button>
</div>

<div class="grid">
<!-- Pan-L and Pan-R turn the pan servo left / right -->
<button class="v" onclick="cmd('servo_plus')">Pan-L</button>
<button class="f" onmousedown="cmd('forward')" onmouseup="cmd('stop')" ontouchstart="cmd('forward')" ontouchend="cmd('stop')">↑</button>
<button class="v" onclick="cmd('servo_minus')">Pan-R</button>

<button class="l" onmousedown="cmd('left')" onmouseup="cmd('stop')" ontouchstart="cmd('left')" ontouchend="cmd('stop')">←</button>
<button class="s" onclick="cmd('stop')">■</button>
<button class="r" onmousedown="cmd('right')" onmouseup="cmd('stop')" ontouchstart="cmd('right')" ontouchend="cmd('stop')">→</button>

<!-- These two buttons fully open and close the claw -->
<button class="x" onclick="cmd('claw_open')">Open</button>
<button class="b" onmousedown="cmd('backward')" onmouseup="cmd('stop')" ontouchstart="cmd('backward')" ontouchend="cmd('stop')">↓</button>
<button class="x" onclick="cmd('claw_close')">Close</button>
</div></div>
<script>
function cmd(c){document.getElementById('st').innerText='Command: '+c;fetch('/cmd?move='+c);}
function setMode(m){document.getElementById('st').innerText='Mode: '+m;fetch('/cmd?mode='+m);}
setInterval(()=>{fetch('/distance').then(r=>r.text()).then(t=>document.getElementById('d').innerText=t);},500);
</script></body></html>
)rawliteral";

#endif
```

## 3.16.8 Experimental Results

1.  **Power-on Self-test**: As soon as the board is powered, the 16×8 matrix should light up with a smiling face. If it stays dark, check the matrix pins before going any further.
2.  **Serial Monitor**: Open the Serial Monitor at 115200 baud. You will see a string of dots `.....`, then `WiFi Connected!` and a line similar to `IP Address: 192.168.1.105`. **Write this address down.**
3.  **Mobile Access**: Make sure the phone is on the **same WiFi network**. Open the browser and enter the IP address.
4.  **Webpage Layout**: You should see a white card titled **ESP32 Smart Car**, an `Ultrasonic: 0 cm` line, a status line reading `Status: Manual`, four blue mode buttons (`Line Track`, `Avoidance`, `Follow`, `Manual Mode`), and below them the 3×3 control grid with `Pan-L` / `Pan-R` in purple and `Open` / `Close` in teal.
5.  **Manual Test**:
    *   Press and hold `↑` and both wheels rotate forward; release and the car stops. The status line shows `Command: forward` then `Command: stop`.
    *   Press `Pan-L` / `Pan-R` and the pan servo (with the ultrasonic module on it) swings left / right in 10° steps.
    *   Press `Open` / `Close` and the claw opens to 140° / closes to 90°. This needs the optional gripper servo; on a standard car without it the two buttons simply do nothing (see the note in 3.16.3).
    *   Wave your hand in front of the ultrasonic module and watch the `Ultrasonic: xx cm` figure change about twice a second.
6.  **Line Track**: Place the car on a black line and press `Line Track`. The status line shows `Mode: line` and the car starts following the tape. If it turns the wrong way, swap the two motor wires (or the AIN / BIN definitions).
7.  **Avoidance**: Press `Avoidance` and put your hand 10 cm in front of the sensor. The car should stop, swing the pan left and right, and then turn towards the free side.
8.  **Follow**: Press `Follow` and move your hand slowly in front of the sensor between 30 and 50 cm — the car follows; move closer than 10 cm and it backs away.



## 3.16.9 FAQ

**Issue: The Serial Monitor keeps printing dots and cannot connect to WiFi**

*   **Cause**: The WiFi name or password is incorrect, or the WiFi signal is too weak.
*   **Solution**: Check whether `ssid` and `password` in the code are completely correct (pay attention to case sensitivity and spaces). **Note: ESP32 only supports 2.4 GHz WiFi and does not support 5 GHz WiFi.**

**Issue: Mobile browser displays "Cannot reach this site" or "Connection timed out"**

*   **Cause**: The phone and the board are not on the same WiFi network, or AP isolation is enabled on the router, or mobile data is enabled on the phone.
*   **Solution**: Confirm both devices join the same SSID. Turn off mobile data. Disable "AP Isolation" in the router settings.

**Issue: Webpage displays garbled text or weird button styles**

*   **Cause**: The `webpage.h` file is missing or was saved with a different encoding, or after editing it the HTML tags no longer pair up.
*   **Solution**: In this project the encoding is declared in the HTTP response header rather than in the HTML — `server.send_P(200, "text/html; charset=UTF-8", index_html)`. Note that `webpage.h` itself contains no `<meta charset="UTF-8">` line and does not need one, because every character on the page is plain ASCII. If you translate the page into Chinese, save `webpage.h` as UTF-8 and optionally add `<meta charset="UTF-8">` inside `<head>` as a second safeguard.

**Issue: Compilation fails with `PCF8574.h: No such file or directory`**

*   **Cause**: The I2C expander library is not installed.
*   **Solution**: In the Arduino IDE open *Tools → Manage Libraries*, search for **PCF8574** (author: Renzo Del Fabbro / xreef) and install it. `ESP32Servo` must be installed the same way.

**Issue: Line tracking reads nothing — the car just spins or stands still**

*   **Cause**: The I2C wiring or the expander address is wrong.
*   **Solution**: Check that SDA is on **GPIO8** and SCL on **GPIO9** (reversing them will not damage anything, but no data will arrive), and that VCC / GND reach the module. The sketch assumes address `0x20`; if your module is strapped differently, change `PCF8574 pcf8574(0x20);` accordingly. An I2C scanner sketch is the quickest way to confirm the address.

**Issue: After switching to Line Track, the smiling face on the matrix turns into garbage**

*   **Cause**: GPIO8 / GPIO9 are used twice — as the matrix CLK / DIN lines and as the I2C SDA / SCL lines. Using the bus does not damage anything, but the AiP1640 sees the I2C traffic as display data and overwrites part of the picture.
*   **Solution**: This does not affect driving. If the corrupted picture bothers you, either call `matrix_display(smile)` once when you leave the tracking mode, or move the matrix to two free GPIOs and update `CLK_Pin` / `DIN_Pin`.

**Issue: A mode button is pressed but the car does not move**

*   **Cause**: Any `stop` command returns the car to manual mode, so a previously selected autonomous mode is no longer active. Weak batteries are the second most common cause — the motors draw far more current than the logic.
*   **Solution**: Press the mode button again and watch the status line; it should read `Mode: line` (or `avoid` / `follow`). If it does, but the wheels stay still, measure the battery voltage under load.

**Issue: The board reboots or the servos jitter when the claw moves**

*   **Cause**: A stalled servo draws a current spike that browns out the 3.3 V rail.
*   **Solution**: Power the servos from the 5 V pin (or a separate supply with a common ground), avoid driving the claw against its mechanical stop, and keep `CLAW_OPEN_ANGLE` / `CLAW_CLOSE_ANGLE` inside the range your claw can actually reach.

## 3.16.10 Safety Tips

*   **Avoid Short Circuits**: Be extremely careful when wiring. Do not let the positive and negative power terminals touch directly, or you may burn out the board or the motor driver.
*   **Power Supply Safety**: Do not use a supply exceeding 12 V for the motor driver, and never connect high voltages to the GPIO pins.
*   **Battery Safety**: When using 18650 cells, make sure they have a protection board. Remove the batteries when the car is stored for a long time.
*   **Servo Safety**: The claw servo stalls silently. If you hear a continuous buzz after pressing `Open` or `Close`, the mechanism has hit its limit — power off and adjust `CLAW_OPEN_ANGLE` / `CLAW_CLOSE_ANGLE` instead of forcing it.
*   **Autonomous Mode Safety**: Line Track, Avoidance and Follow all drive the car without your hands on the controls. Always test with the wheels off the ground first, and keep hair, cables and fingers away from the wheels and the claw.
