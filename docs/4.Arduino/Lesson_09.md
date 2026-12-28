### Lesson 9: WiFi Remote Control

![WiFi remote control car](./media/lesson_09.jpg)

#### **9.1 Introduction:**

Turn your phone into a remote control and drive the car from a web browser — no app, no pairing. In this lesson the ESP32S3 Pro becomes a tiny web server: open its IP address, and a control page lets you drive forward/backward/left/right, pan the ultrasonic sensor, open the mechanical gripper, and switch into three self-driving modes (Line Track, Avoidance, Follow). This is the moment the car becomes genuinely fun.

A second, shorter part at the end covers the WiFi basics behind the scenes (how the board joins your network and prints its IP). It is reference material — you do not need to read it to drive the car, so come back to it whenever you want to understand what `WiFi.begin()` is doing.

#### **9.2 Principle:**


![WiFi STA and HTTP request/response](./media/pr9_http.svg)
- **WiFi STA mode**: in station mode the ESP32S3 joins an existing 2.4 GHz router as a client and receives an IP address on the same local network as your phone. ESP32 does not support 5 GHz networks, so the router must be 2.4 GHz.
- **HTTP request/response on port 80**: the board runs an HTTP server on the default port 80. Opening its IP sends a `GET /` request, and the server replies with the control page stored in `webpage.h`. Pressing a button sends `GET /cmd?move=...`, which the server maps to a handler that drives the motors or servos and returns "OK".
- **State between requests**: HTTP is request-driven, so the page does not continuously stream commands. `loop()` keeps applying the current `carMode` (`manual`, `line`, `avoid`, `follow`) and motor state between requests; each button press or mode switch updates that state.

#### **9.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | 8×16 LED Matrix ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps9.jpg) |
| 5-Channel Line Tracking Sensor ×1 | HC-SR04 Ultrasonic Sensor ×1 | Mechanical Gripper ×1 |
| ![](../media/wps7.jpg) | ![](../media/wps4.jpg) | ![](../media/wps32.png) |
| Geared Motor with wheel ×4 |  |  |
| ![](../media/wps20.jpg) |  |  |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Experiment 2 also needs a 2.4 GHz WiFi hotspot. Batteries are supplied by the user.**

- **WiFi band**: the ESP32S3 only supports **2.4 GHz**. A 5 GHz-only router will not work.

#### **9.4 Experiment 1: WiFi Controlled Smart Car:**

##### **9.4.1 Expected Behavior:**

1. Power the car — the 8×16 matrix shows a smiling face.
2. Open the Serial Monitor at **115200**: dots appear, then `WiFi Connected!` and `IP Address: 192.168.x.x`. Note the IP.
3. On a phone on the **same WiFi**, open a browser and enter the IP — the **ESP32 Smart Car** control page appears.
4. Press and hold `↑` — both wheels run; release — the car stops. `Open`/`Close` moves the mechanical gripper.
5. Put the car on a black line and press `Line Track` — it drives itself. No USB cable is attached.

In `Line Track`, `Avoidance` or `Follow` mode, the direction buttons only act for the moment of the press and are immediately overridden by the active mode on the next `loop()`; press `Manual Mode` (or `■`) before driving manually. In `Follow` mode, an invalid ultrasonic reading (`0 cm`) leaves the previous motor state unchanged, so a car that was moving forward keeps going — keep it propped up while testing.

![WiFi controlled smart car demo](./media/9-1.gif)

![The web control page on a phone](./media/image-20260920095951063.png)

##### **9.4.2 Test Code:**

- **Wiring check first**: this experiment uses the whole car — motors, two servos, ultrasonic and line sensor are all pre-wired during assembly. Confirm the battery is connected and the motor-driver GND shares the board GND before powering on; see the wiring table in Section 2.6.

:::{admonition} Note
:class: note
**Before uploading, change one thing**: replace `ssid` and `password` at the top of the code with your own WiFi name and password — otherwise it won't connect.

Two more conditions must hold at the same time: the WiFi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

**This project has two files**: `1_WiFi_Controlled_Smart_Car.ino` and `webpage.h`. All the page HTML lives in `webpage.h`; the `.ino` keeps only the Arduino logic. Put both files in the same folder — if one is missing, compilation fails with `webpage.h: No such file or directory`.
:::

`1_WiFi_Controlled_Smart_Car.ino`:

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
Servo myClaw;         // Gripper servo (IO11)
Servo myPan;          // Ultrasonic pan servo (IO42)

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (Left wheel)
#define MOTOR_AEN 41  // Motor A PWM speed control (Left wheel)
#define MOTOR_BIN 38  // Motor B direction control (Right wheel)
#define MOTOR_BEN 21  // Motor B PWM speed control (Right wheel)

// ================= Ultrasonic Pin Definitions =================
const int trigPin = 13;  // Ultrasonic trigger pin (IO13)
const int echoPin = 12;  // Ultrasonic echo pin (IO12)

// ================= Gripper Servo Configuration =================
const int SERVO_PIN = 11;          // Gripper servo signal pin
const int CLAW_OPEN_ANGLE = 110;   // Gripper open angle
const int CLAW_CLOSE_ANGLE = 60;   // Gripper close angle
const int SERVO_STEP = 10;         // Servo adjustment step
int servoAngle = CLAW_CLOSE_ANGLE;  // Current gripper angle, default closed
int panAngle = 90;                  // Current pan servo angle, default centered

// ================= 8×16 Dot Matrix Parameters (AiP1640) =================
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
    // Open gripper fully
    servoAngle = CLAW_OPEN_ANGLE;
    myClaw.write(servoAngle);
  }
  else if (moveCommand == "claw_close") {
    // Close gripper fully
    servoAngle = CLAW_CLOSE_ANGLE;
    myClaw.write(servoAngle);
  }

  server.send(200, "text/plain", "OK");
}

// ================= Initialization Setup =================
void setup() {
  Serial.begin(115200);

  // 1. Initialize 8×16 dot matrix pins and display smiley face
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

##### **9.4.3 Flowchart:**

![WiFi controlled car flowchart](./media/wifi_car_flow.svg)

##### **9.4.4 Code Explanation:**

Four points matter here:

- **Web server**: `WiFi.mode(WIFI_STA)` + `WiFi.begin()` join your router; `server.on()` maps `/`, `/cmd` and `/distance` to handlers. The page itself is `index_html` in `webpage.h`, sent by `server.send_P()`.
- **One "gear" variable**: `carMode` (`manual`/`line`/`avoid`/`follow`) is checked every `loop()`. A mode button changes it; `setMode()` only accepts the four legal values and stops the motors on every switch. `■` also goes through `setMode("manual")`, so stop always returns control to you. A direction button does not change `carMode`, so in an automatic mode the next `loop()` immediately overwrites that one-shot motor command.
- **Signed motor speeds**: `driveMotors(left, right)` takes −255…255; a negative value flips the direction pin and uses the absolute value as PWM duty. That single function covers forward, backward and both spins.
- **Reusing one distance number**: `getDistance()` returns **0 for an invalid reading** (no echo, or outside 2–300 cm). `runAvoidance()` treats 0 as "clear" and drives forward — keep the car propped up while testing. `runFollow()` uses 10/30/50 cm thresholds; `distance == 0` matches none of its three branches, so it holds the previous motor state and a forward-moving car keeps going on a timeout.

#### **9.5 Experiment 2: ESP32S3 WiFi Basics (reference):**

##### **9.5.1 Expected Behavior:**

A small program connects to your router and prints `Connected to WiFi` plus the assigned IP address in the Serial Monitor at **115200**.

![Serial Monitor showing the assigned IP address](./media/a69.png)

##### **9.5.2 Test Code:**

- **Wiring check first**: this experiment needs no extra wiring — just the WiFi antenna snapped on and a USB cable to the computer. See the wiring table in Section 2.6.

Replace `ssid`/`password` with your own 2.4 GHz credentials.

```cpp
/*
  Project Name: Print WiFi IP Address
  Author: Keyestudio
  Description: Introduces how to use ESP32S3 to connect to WiFi and print the IP address of the ESP32S3
*/

// Import the WiFi library file
#include <WiFi.h>

// Please modify "your_SSID" to your WiFi name
const char* ssid = "your_SSID";
// Please modify "your_PASSWORD" to your WiFi password
const char* password = "your_PASSWORD";

void setup() {
  // Initialize serial communication and set baud rate to 115200
  Serial.begin(115200);
  
  // Initialize WiFi connection, passing in SSID and password
  WiFi.begin(ssid, password);
  
  // Periodically check the WiFi connection status
  // If not connected successfully (status is not WL_CONNECTED), keep looping in the connecting state
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000); // Delay for 1 second
    Serial.println("Connecting to WiFi..."); // Print connection prompt message
  }
  
  // Connection successful, exit the while loop
  Serial.println("Connected to WiFi"); // Print connection success message
  // Print the obtained local IP address
  Serial.println(WiFi.localIP()); 
}

void loop() {
  // The main loop is empty because the connection operation only needs to be executed once in setup
}
```

##### **9.5.3 Flowchart:**

![WiFi basics flowchart](./media/wifi_basic_flow.svg)

##### **9.5.4 Code Explanation:**

- `WiFi.begin(ssid, password)` starts the connection request; the `while` loop waits until `WiFi.status() == WL_CONNECTED`.
- `WiFi.localIP()` returns the address the router assigned — the same address you type into the phone in Experiment 1.
- `loop()` is empty because connecting only needs to happen once at startup.

![ESP32S3 WiFi functional architecture](./media/a68.png)

#### **9.6 Experiment 3: Web Page Display:**

##### **9.6.1 Expected Behavior:**

After uploading, the Serial Monitor at **115200** prints dots while connecting, then `WiFi connected`, `IP Address: 192.168.x.x` and `HTTP server started`. Open that IP in a browser on the same LAN — the page shows a **Hello World** heading plus a line saying it is served by ESP32S3 Pro. The page reloads on every refresh.

![Browser displaying Hello World web page](./media/a70.png)

##### **9.6.2 Test Code:**

- **Wiring check first**: this experiment needs no extra wiring — just the WiFi antenna snapped on and a USB cable to the computer. See the wiring table in Section 2.6.

Replace `ssid`/`password` with your own 2.4 GHz credentials.

```cpp
/*
  Project Name: Web Page Display
  Author: Keyestudio
  Description: Introduces how to use ESP32S3 to connect to WiFi and set up a web page displaying "Hello World"
*/

#include <WiFi.h>
#include <esp_http_server.h> // Include the ESP32 HTTP server library

// Please replace the following information with your network credentials
const char *ssid = "your_SSID";          // Change to your WiFi name
const char *password = "your_PASSWORD";  // Change to your WiFi password

httpd_handle_t web_httpd = NULL;  // HTTP server handle for starting and managing the server

// Simplified HTML page containing only the title content
// Using R"rawliteral(...)rawliteral" preserves multi-line strings as-is without escaping quotes
static const char INDEX_HTML[] = R"rawliteral(
<html>
  <head>
    <meta charset="UTF-8">
    <title>ESP32 Web Server</title>
  </head>
  <body>
    <h1>Hello World</h1>  <!-- Title text in the page body -->
    <p>This web page is provided by ESP32S3 Pro.</p>
  </body>
</html>
)rawliteral";

// Callback function to handle requests for the root URL ("/")
static esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");  // Set response content type to HTML
  // Send the HTML response containing the title
  return httpd_resp_send(req, INDEX_HTML, strlen(INDEX_HTML));  
}

// Start the HTTP server and register the request handler for the root path ("/")
void startWebServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();  // Use default HTTP configuration
  config.server_port = 80;  // Set the HTTP server listening port to 80 (default HTTP port)

  // Configure request handling rules for the root path ("/")
  httpd_uri_t index_uri = {
    .uri = "/",               // Set the request URI path to "/"
    .method = HTTP_GET,       // Set the request method to GET
    .handler = index_handler, // Set the callback function for handling requests
    .user_ctx = NULL          // No extra context data
  };

  // Start the HTTP server
  if (httpd_start(&web_httpd, &config) == ESP_OK) {
    // Register the URI handler, binding the root path to the callback function
    httpd_register_uri_handler(web_httpd, &index_uri);  
  }
}

void setup() {
  Serial.begin(115200);  // Start the serial monitor and set the baud rate to 115200

  // Connect to the WiFi network
  WiFi.begin(ssid, password);  // Start WiFi connection
  // Wait continuously if WiFi is not connected
  while (WiFi.status() != WL_CONNECTED) {  
    delay(500);  // Delay for 500ms each time
    Serial.print(".");  // Print a dot on the serial monitor to indicate connection attempt
  }
  Serial.println("");  // New line
  Serial.println("WiFi connected");  // Print message when WiFi is successfully connected
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());   // Print the assigned IP address
  
  // Start the HTTP server
  startWebServer();  // Start the web server and register handlers
  Serial.println("HTTP server started");
}

void loop() {
  // The main loop is empty because the HTTP server handles requests in the background via interrupts/tasks
}
```

##### **9.6.3 Flowchart:**

![Web page display flowchart](./media/l9_e3_flow.svg)

##### **9.6.4 Code Explanation:**

- **HTTP server library**: `#include <esp_http_server.h>` pulls in the lightweight HTTP server from ESP-IDF; `httpd_start()` launches it on port 80.
- **HTML page**: `INDEX_HTML` uses a C++11 raw string (`R"rawliteral(...)rawliteral"`) so the multi-line HTML needs no quote escaping.
- **Root handler**: `index_handler()` sets the response type to `text/html` with `httpd_resp_set_type()` and sends the page with `httpd_resp_send()`; `httpd_register_uri_handler()` binds it to `GET /`.
- **`setup` and `loop`**: WiFi connection and server startup happen once in `setup`; `loop` stays empty because the HTTP server runs in ESP32 background tasks.

#### **9.7 Parameters:**

| Item | Parameter |
| --- | --- |
| Speed range | −255 to +255 (negative reverses, 0 stops) |
| Gripper Servo | opens 110°, closes 60° |
| Pan servo | centered at 90°, 10° per tap |
| Ultrasonic thresholds | follow 10/30/50 cm, avoid 15 cm |
| WiFi | 2.4 GHz only; set the network name and password in the code |

#### **9.8 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Gripper Servo | Signal | GPIO 11 | `myClaw` |
| Pan servo | Signal | GPIO 42 | `myPan`, carries the ultrasonic |
| Ultrasonic | TRIG / ECHO | GPIO 13 / 12 | Range finding |
| Line tracking (PCF8574) | SDA / SCL | GPIO 8 / 9 | I2C address 0x20 |
| 8×16 LED matrix | DIN / CLK | GPIO 8 / 9 | Initialised in `setup()` to show a smile; shares pins with I2C |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

- GPIO8/GPIO9 are shared by the line sensor (I2C) and the matrix (CLK/DIN). `setup()` calls `matrix_display(smile)` once and `loop()` does not refresh the matrix, so driving does not conflict; do not run the matrix example at the same time.

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/J3.png)

![](./media/7201.png)

![](./media/19e2b0fb-87c2-4747-a2e0-70aecfac057e-1789865026866-16.png)

![](./media/PRO9.png)

![](./media/19e2b0fb-87c2-4747-a2e0-70aecfac057e-1789868448953-24.png)

![](./media/f0fa2181-9ec7-44bb-9a3a-2e99c1deae40.png)

#### **9.9 Troubleshooting:**

##### **9.9.1 Experiment: WiFi Controlled Smart Car**

(1) The car does not respond to the phone: check the chain — a wrong password or a 5 GHz network keeps it from connecting (endless dots in Serial). Use **2.4 GHz**, snap the antenna on, and move closer. If an IP appears but the page will not open, enter it with `http://` on a phone on the same WiFi, turn off mobile data, and disable AP isolation.

(2) `webpage.h: No such file or directory` when compiling: put `webpage.h` beside `1_WiFi_Controlled_Smart_Car.ino`.

(3) The page loads but buttons are unstyled: `index_html` was truncated while editing. Re-copy `webpage.h` from the code package.

(4) Avoidance drives forward with no obstacle: an invalid reading returns 0, which the code treats as "clear". Prop the car up while testing.

(5) The mechanical gripper buzzes or the board reboots: the servo stalled at its limit. Power off, lower the open angle, and power the servos separately with a common ground.

For general upload, driver, or library problems, see Section 4.5. Experiment 2 uses the same WiFi checks as (1).
