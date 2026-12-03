# 3.18 Soccer Smart Car

## 3.18.1 Lesson Introduction

![asfas4fdas1f564](./media/asfas4fdas1f564.jpg)

This project turns the 4WD car into an intelligent soccer player with a goal-shooting function. By fitting the car's soccer-clamp expansion kit with a special launching component, a single servo stroke squeezes the ball against the linkage; the energy stored in the compressed mechanism is released instantly and the ball is fired forward — a compact simulation of scoring a goal.

Unlike the line-tracking and infrared projects before it, this car is driven entirely from a **phone browser**. The ESP32S3 hosts a small website on the local network; you open it with a phone or computer, steer the car around the field in real time, and press the shoot button at the right moment. The project brings together several core embedded techniques — motor driving, servo control, WiFi communication and Web front-end interaction — making it an excellent practical build for learning robot control and IoT applications.

## 3.18.2 Lesson Objectives

*   **Assemble the Launching Mechanism**: Fit the soccer clamp to the front of the car and understand how compressing the ball stores the energy used for the shot.
*   **Control the Servo from a Web Button**: Map the `Open` / `Close` buttons to servo angles 160° / 70°, so one press squeezes the ball and triggers the launch.
*   **Drive the Car Remotely**: Use the on-screen directional buttons to move forward, backward, left and right from a phone browser.
*   **Host a Web Server on the ESP32S3**: Learn how `WebServer` serves an HTML page and how a URL such as `/cmd?move=forward` carries a command from the browser to the car.
*   **Find the Car on the Network**: Read the Serial Monitor to obtain the assigned IP address and use it to reach the control page.

## 3.18.3 Lesson Equipment

Before starting assembly and programming, make sure you have prepared the following hardware and materials:

| Component Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Smart Car | ESP32S3 4WD Smart Car | 1 | Core control platform, comes with the ESP32-S3 main control board |
| Soccer Clamp | 4WD Smart Car Soccer Clamp | 1 | Launches soccer balls or grips objects; includes the servo and linkage |
| Soccer Ball | Mini Soccer Ball | 1 | Included in the soccer clamp expansion kit; size must fit the clamp opening |

## 3.18.4 Lesson Principles

### 1. WiFi Connection: Giving the Car an Address

The ESP32S3 has a built-in WiFi chip. Once it is told your router's name (SSID) and password, it asks the router to join the network, and the router answers with an **IP address** — a unique "house number" such as `192.168.1.105`. Any other device on the same WiFi network (your phone, for example) can then find the car by typing that address into a browser. The number is assigned by the router and may change each time the car restarts, so you should always read it from the Serial Monitor.

### 2. HTTP and the Web Server: The Page Is the Remote

The car runs a tiny **Web server** on port 80. When your browser requests the root path `/`, the ESP32 replies with an HTML page — the button panel. When you press a button, the page sends a request such as `/cmd?move=forward`; the ESP32 reads the `move` parameter and runs the matching action. Because HTTP is the universal language of the web, any phone, tablet or computer can act as the remote control without installing an app.

### 3. Differential Steering: Two Wheels, No Steering Gear

The two driven wheels have no steering gear. The car turns by making the two wheels travel at different speeds:

*   **Both wheels forward at the same speed** → straight line.
*   **Left wheel reversed, right wheel forward** → the car spins left around its own centre.
*   **Left wheel forward, right wheel reversed** → the car spins right around its own centre.

Each direction button therefore maps to one pair of speed values; the direction pins decide forward or reverse, and the PWM duty cycle (0–255) decides speed.

### 4. Servo Launch: Storing Energy in the Clamp

The soccer clamp is driven by a single servo on GPIO11. At 160° the clamp is open and ready to hold a ball; at 70° it closes hard, squeezing the ball against the elastic linkage. The ball is ejected by the energy released from that compressed structure — the servo does not need to spin fast, it only needs to close. This is why the `Close` button is the "shoot" button, and why the servo must be allowed to reach its mechanical limit for the shot to work.

## 3.18.5 Wiring Instructions

Before wiring, make sure all equipment is powered off. The soccer clamp comes pre-wired to the car; the connections below show where its signals land on the ESP32S3 Pro expansion board.

| Module Name | Module Pin | ESP32S3 Pro Pin | Description |
| :--- | :--- | :--- | :--- |
| **Left Motor (Channel A)** | Direction Control (AIN) | GPIO 40 | Controls left motor forward/reverse |
| | Speed Control (AEN) | GPIO 41 | PWM signal controls left motor speed |
| **Right Motor (Channel B)** | Direction Control (BIN) | GPIO 38 | Controls right motor forward/reverse |
| | Speed Control (BEN) | GPIO 21 | PWM signal controls right motor speed |
| **Claw Servo** | Signal (Signal) | GPIO 11 | Opens / closes the soccer clamp (shoot action) |
| **Power Supply** | Positive (VCC/VM) | Battery case positive | Provides power for the motor driver and servo |
| | Negative (GND) | Battery case negative / Dev board GND | **Must share a common ground** so all signals use the same reference level |

> **Note**: The webpage shows an `ultrasonic: 0 cm` readout and `+` / `-` buttons, but this project has no ultrasonic module or pan servo. The `/distance` route simply returns `0`, and the `+` / `-` buttons have no matching branch in the code — they are reserved items shared with the WiFi-car page and can be ignored.

## 3.18.6 Example Program

The sketch connects to WiFi, starts a Web server and serves the control page. The four direction buttons drive the wheels, `Open` / `Close` operate the soccer clamp, and `■` stops the motors.

> **Important**: The web page is not written inside the `.ino` file. It lives in the accompanying header `webpage.h`, which must stay in the same folder as the `.ino` file. **Do NOT copy and upload this code on its own** — without `webpage.h` the compiler will report that `webpage.h` does not exist.

`18_Soccer_Car.ino`:

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include "webpage.h" // Include external webpage HTML code file

// ================= WiFi Configuration =================
// Please modify "your_SSID" to your Wi-Fi name (be sure to keep the English double quotes)
const char* ssid = "your_SSID";
// Please modify "your_PASSWORD" to your Wi-Fi password (be sure to keep the English double quotes)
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
int servoAngle = 160;      // Initial servo angle (open state)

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
    myServo.write(160);   // Mechanical claw opens (prepare to catch ball or reset)
  } 
  else if (moveCommand == "claw_close") {
    myServo.write(70);    // Mechanical claw closes (squeeze soccer ball, trigger shooting action)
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
  myServo.write(servoAngle); // Set initial angle to ensure claw is open upon power-on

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

`webpage.h` (keep in the same folder as the `.ino` file):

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
button{height:80px;font-size:22px;border:none;border-radius:12px;color:#fff}
.f{background:#4CAF50}.b{background:#F44336}.l{background:#FF9800}
.r{background:#2196F3}.s{background:#666}.x{background:#009688}.v{background:#9C27B0}
</style></head><body>
<div class="card">
<h2>ESP32S3</h2>
<p>ultrasonic:<span id="d">0</span> cm</p>
<p id="st">Awaiting instructions</p>
<div class="grid">
<button class="v" onclick="cmd('servo_plus')">+</button>
<button class="f" onmousedown="cmd('forward')" onmouseup="cmd('stop')" ontouchstart="cmd('forward')" ontouchend="cmd('stop')">↑</button>
<button class="v" onclick="cmd('servo_minus')">-</button>

<button class="l" onmousedown="cmd('left')" onmouseup="cmd('stop')" ontouchstart="cmd('left')" ontouchend="cmd('stop')">←</button>
<button class="s" onclick="cmd('stop')">■</button>
<button class="r" onmousedown="cmd('right')" onmouseup="cmd('stop')" ontouchstart="cmd('right')" ontouchend="cmd('stop')">→</button>

<button class="x" onclick="cmd('claw_open')">Open</button>
<button class="b" onmousedown="cmd('backward')" onmouseup="cmd('stop')" ontouchstart="cmd('backward')" ontouchend="cmd('stop')">↓</button>
<button class="x" onclick="cmd('claw_close')">Close</button>
</div></div>
<script>
function cmd(c){document.getElementById('st').innerText=c;fetch('/cmd?move='+c);}
setInterval(()=>{fetch('/distance').then(r=>r.text()).then(t=>d.innerText=t);},500);
</script></body></html>
)rawliteral";

#endif
```

## 3.18.7 Code Explanation

### 1. Header Files and Global Objects

*   `WiFi.h` and `WebServer.h`: the ESP32 libraries for joining a WiFi network and handling HTTP requests.
*   `ESP32Servo.h`: the servo library, used here for the single soccer-clamp servo `myServo` on GPIO11.
*   `webpage.h`: a custom header holding the `index_html` string with the HTML, CSS and JavaScript of the page.

```cpp
WebServer server(80); // Create Web server instance, listening on port 80
Servo myServo;        // Create servo object
```

`server(80)` opens a Web server on port 80 — the default HTTP port, so the browser needs only the IP address with no port number appended.

### 2. Motor Control Functions

`setMotor()` writes the two PWM duty cycles; `forward()`, `back()`, `left()` and `right()` set the two direction pins and then call it:

```cpp
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}
```

In `left()` the left wheel reverses while the right wheel goes forward, so the car pivots left on the spot — the same differential-steering idea used by the earlier car projects. `stop_Motor()` simply sets both speeds to 0.

### 3. Web Command Dispatch

`handleCmd()` is the single entry point for every button. It reads the `move` parameter from the URL and runs the matching action:

| Button | URL sent | Branch in code | Action |
| :--- | :--- | :--- | :--- |
| `↑` | `/cmd?move=forward` | `forward(200, 200)` | Both wheels forward |
| `↓` | `/cmd?move=backward` | `back(200, 200)` | Both wheels reverse |
| `←` | `/cmd?move=left` | `left(200, 200)` | Spin left in place |
| `→` | `/cmd?move=right` | `right(200, 200)` | Spin right in place |
| `■` | `/cmd?move=stop` | `stop_Motor()` | Stop the motors |
| `Open` | `/cmd?move=claw_open` | `myServo.write(160)` | Open the clamp |
| `Close` | `/cmd?move=claw_close` | `myServo.write(70)` | Close the clamp — shoot |
| `+` / `-` | `/cmd?move=servo_plus` / `servo_minus` | none | Reserved, no effect in this project |

Every branch ends with `server.send(200, "text/plain", "OK")`, which acknowledges the request so the browser knows the command arrived.


### 4. Servo Shooting Action

The servo angle is the whole shooting mechanism. In `setup()` the servo is attached and moved to 160° so the clamp is open at power-on. Pressing `Close` writes 70°, which squeezes the ball and launches it; pressing `Open` returns to 160° for the next ball.

```cpp
else if (moveCommand == "claw_close") {
  myServo.write(70);    // Mechanical claw closes (squeeze soccer ball, trigger shooting action)
}
```

### 5. WiFi Setup and Server Routes

`setup()` initialises the serial monitor, motor pins, PWM channels and servo, then joins WiFi in a loop that prints a dot every 500 ms until connected:

```cpp
while (WiFi.status() != WL_CONNECTED) {
  delay(500);
  Serial.print(".");
}
```

After connecting it prints the IP address from `WiFi.localIP()` — this is the address you type into the browser. Three routes are registered: `/` serves the page, `/cmd` calls `handleCmd()`, and `/distance` returns a fixed `0` (a reserved interface, since this car has no ultrasonic sensor). Finally `server.begin()` starts listening, and `loop()` only calls `server.handleClient()` to keep answering requests.

### 6. Front-end Page (`webpage.h`)

The page uses a 3-column CSS grid. The four movement buttons use `onmousedown` / `onmouseup` (and the touch equivalents) so holding a button drives the car and releasing it sends `stop` — the car cannot run away if a finger slips. The `Open` / `Close` buttons use a simple `onclick`, because a shot is a single action. The `cmd()` function sends the request with `fetch('/cmd?move=' + c)`, and a 500 ms timer polls `/distance` to refresh the readout.

## 3.18.8 Experimental Results

1.  **Check the WiFi settings first.** At the top of the code you will find `const char* ssid = "your_SSID";` and `const char* password = "your_PASSWORD";`. Replace them with your own router's WiFi name and password — otherwise the car cannot join the network.
2.  **Compile and upload** the code to the ESP32S3 car, making sure `webpage.h` sits in the same folder as `18_Soccer_Car.ino`.
3.  **Power on** the car and open the Serial Monitor at **115200** baud. It first prints `Connecting to WiFi: <your SSID>`, then a row of dots while connecting.
4.  **Wait for** `WiFi connected successfully!` followed by `IP address: 192.168.1.105` (your number may differ). **Write this address down** — it is what you type into the browser, and it may change after every restart.
5.  **Connect your phone to the same WiFi network** as the car, open a browser and enter that IP address; the control page will load.
6.  **Test the movement buttons**: press and hold `↑` and the car drives forward; release and it stops. Try `↓`, `←`, `→` the same way, and `■` to stop.
7.  **Test the shot**: place a ball in the clamp, press `Open` to confirm the clamp is in the open state, then press `Close` — the clamp should squeeze the ball and launch it. Press `Open` again to reset for the next shot.

![](./media/PRO18.png)

## 3.18.9 FAQ

**Issue: Compilation fails with `webpage.h: No such file or directory`**

*   **Cause**: The header file holding the web page is missing from the sketch folder.
*   **Solution**: Put `webpage.h` in the same folder as `18_Soccer_Car.ino` before compiling. It ships with the course code package — do not upload the `.ino` on its own.

**Issue: The Serial Monitor keeps printing dots and never connects**

*   **Cause**: Wrong WiFi name or password, or a weak signal.
*   **Solution**: Check `ssid` and `password` for correct spelling and case. **ESP32 only supports 2.4 GHz WiFi — a 5 GHz network will not work.**

**Issue: The browser says "Cannot reach this site"**

*   **Cause**: The phone and the car are on different networks, mobile data is on, or the router has AP isolation enabled.
*   **Solution**: Make sure both devices join the same SSID, turn off mobile data, and disable "AP Isolation" in the router settings. Confirm the IP address is the one currently printed in the Serial Monitor.

**Issue: Pressing `Close` does not launch the ball**

*   **Cause**: The servo cannot reach 70°, the ball is the wrong size, or the linkage is obstructed.
*   **Solution**: Press `Open` first and check that the clamp opens fully. Use a ball that fits the clamp, make sure nothing blocks the linkage, and verify the servo horn is not slipping on its shaft.

**Issue: The `+` / `-` buttons and the `ultrasonic: 0 cm` readout do nothing**

*   **Cause**: These are leftovers from the WiFi-car page. This project has no pan servo or ultrasonic module, so `/distance` returns a fixed `0` and there is no `servo_plus` / `servo_minus` branch in the code.
*   **Solution**: This is expected — ignore them. Use `Open` / `Close` for the clamp and the four arrows for driving.

## 3.18.10 Safety Tips

*   **Avoid Short Circuits**: Be careful when wiring. Never let the positive and negative power terminals touch, or the board and motor driver may be damaged.
*   **Power Supply Safety**: Do not exceed 12 V on the motor driver, and never connect high voltages to the GPIO pins.
*   **Battery Safety**: If you use 18650 cells, make sure they have a protection board, and remove them when the car is stored for a long time.
*   **Servo Safety**: A blocked clamp makes the servo stall and buzz. If you hear a continuous buzz after pressing `Open` or `Close`, switch off and clear the obstruction rather than forcing the mechanism. The tuned angles here are 160° (open) and 70° (close) — do not widen them further, or the servo will press against its mechanical stop.
*   **Launch Safety**: Always point the car away from people, pets and fragile objects before pressing `Close`. Test the shot with the car held steady and the wheels off the ground first.
