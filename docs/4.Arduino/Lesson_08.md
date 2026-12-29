### Lesson 8: Gripper & Soccer Car

#### **8.1 Introduction:**

![Gripper and soccer car](./media/lesson_08.jpg)


*Note: the 8×16 LED matrix shown lit in the photo is fitted on the car, but this lesson's code does not drive it — the image is illustrative only.*
The car has a second servo on the front: the mechanical gripper. Lesson 9 will show it from a web page; here you drive it directly — open, close, grab, and shoot. The second experiment mounts a 3D-printed soccer ball and turns the car into a simple soccer robot that pushes the ball into a goal.

#### **8.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Mechanical Gripper ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps32.png) |
| Gripper Servo ×1 | Geared Motor with wheel ×4 | Battery holder ×1 |
| ![](../media/wps10.jpg) | ![](../media/wps20.jpg) | ![](../media/wps30.jpg) |
| 3D-printed soccer ball ×1 | Car Track ×1 |  |
| ![](../media/wps34.jpg) | ![](../media/wps31.jpg) |  |

**⚠️The parts list above is for reference only — everything except the soccer ball was already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

**⚠️Keep fingers clear of the gripper while it moves — the jaws can pinch. Power off before adjusting the linkage by hand.**

#### **8.3 Experiment 1: Gripper Control and Grabbing**

##### **8.3.1 Expected Behavior:**

Watch the gripper run one full cycle after power-on:

1. The fingers close to 60° and hold for one second.
2. They open to 110° over about 0.75 s, one degree at a time.
3. They pause at full open, then close back to 60° over the same interval.
4. After a half-second pause at full close, the cycle repeats.

![A9](./media/A-17.gif)

Success: the fingers open and close smoothly and repeatedly. If they only buzz or move once, see Troubleshooting.

##### **8.3.2 Test Code:**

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

  // Initial 60°
  clawServo.write(60);
  Serial.println("Gripper servo started, opening and closing repeatedly between 60° and 110°...");
  delay(1000);
}

void loop() {
  // 60° → 110°
  for (int pos = 60; pos <= 110; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 110° → 60°
  for (int pos = 110; pos >= 60; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```

##### **8.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l8_e1_flow.svg)

##### **8.3.4 Code Explanation:**

- **Servo setup**: `ESP32Servo.h` drives the gripper on GPIO11 (`CLAW_SERVO_PIN`). The four `allocateTimer()` calls in `setup()` reserve hardware timers before the motor PWM takes them — skip this and the servo jitters.
- **Power-on park**: `write(60)` closes the fingers at startup, clear of the 0° dead point where the gears would stall. One second later `loop()` takes over.
- **One-degree sweep**: `pos` walks 60→110 a degree at a time with `STEP_DELAY` (15 ms) between writes — about 0.75 s per sweep. The slow return (110→60) lets the object settle; gripping force comes from stall torque, not a smaller angle.

The gripper mechanism is reused in the soccer car experiment of this lesson and in Lesson 9 (WiFi Car) to grab or shoot, not just swing back and forth.

#### **8.4 Experiment 2: Soccer Smart Car**

##### **8.4.1 Expected Behavior:**

Set `ssid` and `password` at the top of the sketch to your own **2.4 GHz** WiFi credentials, keep `webpage.h` beside `2_Soccer_Smart_Car.ino`, and upload. Power on and open the Serial Monitor at **115200**: dots print while it connects, then an `IP address:` — write it down.

On a phone on the **same WiFi**, open a browser and enter that IP. The movement buttons (`↑`/`↓`/`←`/`→`/`■`) drive forward, backward, left, right and stop. To shoot, place a ball in the gripper, press `Open` then `Close` to squeeze and launch it, and `Open` again to reload.

![Soccer smart car demo](./media/8-2.gif)

![](./media/PRO18.png)

##### **8.4.2 Test Code:**

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include "webpage.h" // Include external webpage HTML code file

// ================= WiFi Configuration =================
// Please modify "your_SSID" to your WiFi name (be sure to keep the English double quotes)
const char* ssid = "your_SSID";
// Please modify "your_PASSWORD" to your WiFi password (be sure to keep the English double quotes)
const char* password = "your_PASSWORD";

// ================= Global Objects =================
WebServer server(80); // Create Web server instance, listening on port 80
Servo myServo;        // Create servo object

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (left wheel)
#define MOTOR_AEN 41  // Motor A PWM control (left wheel speed)
#define MOTOR_BIN 38  // Motor B direction control (right wheel)
#define MOTOR_BEN 21  // Motor B PWM control (right wheel speed)

// ================= Servo Pin and State =================
const int SERVO_PIN = 11; // Servo signal pin
int servoAngle = 110;      // Initial servo angle (open state)

// ================= Motor Control Functions =================

// Set PWM speed for left and right motors (0-255)
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);  // Write left wheel PWM value
  ledcWrite(MOTOR_BEN, rightSpeed); // Write right wheel PWM value
}

// Move forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Move backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverse
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverse
  setMotor(leftSpeed, rightSpeed);
}

// Turn left (left wheel reverses, right wheel moves forward: spins left in place)
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Turn right (left wheel moves forward, right wheel reverses: spins right in place)
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop motors
void stop_Motor() {
  setMotor(0, 0); // Set speed to 0
}


// ================= Web Server Request Handling =================

// Handle control commands
void handleCmd() {
  // Get the "move" value from URL parameters
  String moveCommand = server.arg("move");

  // Execute corresponding actions based on commands
  if (moveCommand == "forward") {
    forward(200, 200);
  } 
  else if (moveCommand == "backward") {
    back(200, 200);
  } 
  else if (moveCommand == "left") {
    left(200, 200);
  } 
  else if (moveCommand == "right") {
    right(200, 200);
  } 
  else if (moveCommand == "stop") {
    stop_Motor();
  } 
  else if (moveCommand == "claw_open") {
    myServo.write(110);   // Mechanical Gripper opens (prepare to catch ball or reset)
  } 
  else if (moveCommand == "claw_close") {
    myServo.write(60);    // Mechanical Gripper closes (squeeze soccer ball, trigger shooting action)
  }

  // Return success response to client
  server.send(200, "text/plain", "OK");
}

// ================= Initialization Setup =================
void setup() {
  // Initialize serial monitor with baud rate 115200
  Serial.begin(115200);

  // Set motor direction pins as output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Initialize servo
  myServo.attach(SERVO_PIN);
  myServo.write(servoAngle); // Set initial angle to ensure gripper is open upon power-on

  // Start connecting to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  // Wait for WiFi connection to succeed
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected successfully!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); // Print assigned IP address for webpage access

  // Configure Web server routes
  // When accessing root path "/", send webpage HTML content
  server.on("/", []() {
    server.send_P(200, "text/html; charset=UTF-8", index_html);
  });
  
  // When accessing "/cmd" path, call handleCmd function to process commands
  server.on("/cmd", handleCmd);
  
  // When accessing "/distance" path, return ultrasonic ranging data (reserved interface here, returns 0 by default)
  server.on("/distance", []() {
    server.send(200, "text/plain", String(0));
  });

  // Start Web server
  server.begin();
  Serial.println("Web server started!");
}

// ================= Main Loop =================
void loop() {
  // Continuously handle client requests
  server.handleClient();
}
```

##### **8.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l8_e2_flow.svg)

##### **8.4.4 Code Explanation:**

- **Libraries**: `WiFi.h` + `WebServer.h` join the router and serve HTTP; `ESP32Servo.h` drives the Gripper Servo on GPIO11; `webpage.h` holds the page HTML as `index_html`.
- **Web server**: `server(80)` opens port 80. `handleCmd()` reads the `move` parameter from `/cmd?move=...` and runs the matching action — four directions, `stop`, and `myServo.write(110)` / `write(60)` for `Open` / `Close`. Every branch ends with `server.send(200, ..., "OK")` to acknowledge the click.
- **Shooting**: the servo parks at 110° (open) on power-on; `Close` writes 60° to squeeze and launch the ball. `/distance` returns a fixed `0` because this sketch does not read the ultrasonic sensor fitted on the car, so the `+`/`-` buttons and distance readout on the page are inactive.
- **Loop**: `loop()` only calls `server.handleClient()` to keep answering requests.

#### **8.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Gripper servo | GPIO11; closed 60°, open 110° |
| Servo signal | 50 Hz; Experiment 1: 500–2500 µs; Experiment 2: ESP32Servo default 544–2400 µs |
| Sweep step | 1° per write, 15 ms delay |
| Motor channels | A (left) IO40 / IO41, B (right) IO38 / IO21 |

#### **8.6 Wiring:**


**⚠️Do not force a servo past its mechanical limit: stalling overheats the gears and drains the battery. Power off immediately if you hear buzzing.**
All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Gripper servo | Signal | GPIO 11 | 5 V supply, common ground |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

- **GPIO 11 is shared**: reconnect the gripper servo to GPIO 11 for this lesson after removing the Red LED module used in Lesson 1.

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/7201.png)

![](./media/PRO9.png)

![](./media/f0fa2181-9ec7-44bb-9a3a-2e99c1deae40.png)


#### **8.7 Troubleshooting:**

##### **8.7.1 Experiment: Gripper Control and Grabbing**

(1) The fingers do not move, or only buzz: the signal is not on GPIO11, or the motor PWM claimed the servo timers. Check the orange/yellow wire on GPIO11; if Serial keeps restarting, add the four `allocateTimer()` lines before `attach()`.

(2) The jaws snap shut and flick the ball away: `STEP_DELAY` was set to 0 or the `for` loop was replaced by a direct `write(60)`. Keep the 15 ms delay — the 0.75 s sweep gives the ball time to roll in.

(3) The fingers buzz at one angle: the servo is stalled against a mechanical limit. Power off, find the free travel by hand, and pull 60° or 110° back a few degrees in the code.

For library installation (`ESP32Servo.h` missing), see Section 4.4.

##### **8.7.2 Experiment: Soccer Smart Car**

(4) `webpage.h: No such file or directory` when compiling: put `webpage.h` beside `2_Soccer_Smart_Car.ino` before compiling — do not upload the `.ino` alone.

(5) The Serial Monitor prints dots forever: wrong WiFi credentials, or a 5 GHz network. Check spelling and case; ESP32 only supports **2.4 GHz**. If the browser still cannot open the IP, check that the phone is on the same network and AP isolation is off (see Section 4.5).

(6) The browser says "Cannot reach this site": phone and car are on different networks, mobile data is on, or the router has AP isolation enabled. Join the same SSID, turn off mobile data, and disable AP isolation.

(7) Pressing `Close` does not launch the ball: the gripper does not open fully, the ball is the wrong size, or the linkage is blocked. Press `Open` first, use a fitting ball, and check the servo horn is not slipping.

(8) The `+`/`-` buttons and the `ultrasonic: 0 cm` readout do nothing: expected — the car has the ultrasonic sensor fitted, but this sketch does not read it and `/distance` returns a fixed `0`. Use `Open`/`Close` and the four arrows.
