### Lesson 2: Gripper & Soccer Car

#### **2.1 Introduction:**

<!-- FIGURE TODO: intro_l2.jpg — 本课场景图（夹爪抓取与足球） -->

The car has a second servo on the front: the mechanical gripper. Lesson 1 used it from a web page; here you drive it directly — open, close, grab, and shoot. The second experiment mounts a 3D-printed soccer ball and turns the car into a simple soccer robot that pushes the ball into a goal.

#### **2.2 Parts List:**

Parts used in this lesson:

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Mechanical Gripper ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps32.png) |
| Gripper Servo ×1 | Geared Motor with wheel ×4 | Battery case ×1 |
| ![](../media/wps10.jpg) | ![](../media/wps20.jpg) | ![](../media/wps30.jpg) |
| 3D-printed soccer ball ×1 |  |  |
| ![](../media/wps34.jpg) |  |  |

**⚠️Everything above except the soccer ball is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**


#### **2.3 Experiment 1: Gripper Control and Grabbing**

##### **2.3.1 Expected Behavior:**

After uploading the sketch, watch the gripper go through one full cycle:

1.  **Power-on**: the fingers close to 70° and hold for one second — this is `write(70)` in `setup()` taking effect.
2.  **Opening**: the fingers move to 160° in about 1.37 s, one degree at a time.
3.  **Full open**: the gripper pauses for half a second at 160°.
4.  **Closing**: the fingers return to 70° in about 1.37 s.
5.  **Full close**: the gripper pauses for half a second at 70°, then starts the next round.

![A9](./media/A-17.gif)

**How to judge success**: the fingers open and close smoothly and repeatedly. If they only buzz, or move once and then stop, go through the FAQ below.

##### **2.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

  // Initial 70°
  clawServo.write(70);
  Serial.println("Gripper servo started, opening and closing repeatedly between 70° and 160°...");
  delay(1000);
}

void loop() {
  // 70° → 160°
  for (int pos = 70; pos <= 160; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 160° → 70°
  for (int pos = 160; pos >= 70; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```

##### **2.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l2_e1_flow.svg)

##### **2.3.4 Code Explanation:**

To see how the sketch works, we break it into the following parts.




The first line borrows the ESP32 servo library, which hides the low-level timer and pulse code. The second line creates an object named `clawServo` — the software handle for the physical servo. You can rename it, as long as the name is used consistently afterwards.




`CLAW_SERVO_PIN` is 11 because the gripper servo sits on GPIO11 on this car. (The pan servo in Lesson 6 uses GPIO42.) `STEP_DELAY` controls how fast the fingers sweep: a smaller value means a faster movement.




These four lines sit at the top of `setup()`. They reserve the chip's four hardware timers for the servo library before anything else can take them. Without this step the motor PWM may win the race and the servo will jitter or stay still.




`setPeriodHertz(50)` selects a 20 ms frame. `attach()` binds the servo to GPIO11 and sets the pulse range to 500–2500 µs. `write(70)` parks the fingers at the closed position on power-on, keeping well clear of the 0° dead point where the gears would be under load. After a one-second pause, `loop()` takes over.




This is the classic one-degree-at-a-time loop: `pos` starts at 70, each round adds 1, and the loop stops after 160. Each `write()` is followed by a 15 ms delay, so the sweep takes roughly 1.37 s — slow enough for a ball to roll into the fingers. Set `STEP_DELAY` to 0 and the jaws snap open before the ball arrives.




The return sweep is the mirror image: `pos` runs from 160 down to 70 with the same `write()` and `delay(STEP_DELAY)` each round. Closing slowly lets the object settle instead of flicking it away. Gripping force comes from the servo's stall torque, not from a "tighter" angle — writing 65° instead of 70° does not grip harder, it only drives the gears into their limit.




Half a second at full open and another at full close make the movement easy to follow. One full cycle is 1365 + 500 + 1365 + 500 = **3730 ms**, roughly 16 open-close cycles per minute.

This lesson only checks the mechanism. Its real use comes in Lesson 1 (WiFi Car) and Lesson 2 (Soccer Smart Car), where the gripper grabs an object or shoots a ball and then moves on to the next step instead of swinging back and forth.

#### **2.4 Experiment 2: Soccer Smart Car**

##### **2.4.1 Expected Behavior:**

1.  **Check the WiFi settings first.** At the top of the code you will find `const char* ssid = "your_SSID";` and `const char* password = "your_PASSWORD";`. Replace them with your own router's WiFi name and password — otherwise the car cannot join the network.
2.  **Compile and upload** the code to the ESP32S3 car, making sure `webpage.h` sits in the same folder as `18_Soccer_Car.ino`.
3.  **Power on** the car and open the Serial Monitor at **115200** baud. It first prints `Connecting to WiFi: <your SSID>`, then a row of dots while connecting.
4.  **Wait for** `WiFi connected successfully!` followed by `IP address: 192.168.1.105` (your number may differ). **Write this address down** — it is what you type into the browser, and it may change after every restart.
5.  **Connect your phone to the same WiFi network** as the car, open a browser and enter that IP address; the control page will load.
6.  **Test the movement buttons**: press and hold `↑` and the car drives forward; release and it stops. Try `↓`, `←`, `→` the same way, and `■` to stop.
7.  **Test the shot**: place a ball in the clamp, press `Open` to confirm the clamp is in the open state, then press `Close` — the clamp should squeeze the ball and launch it. Press `Open` again to reset for the next shot.

![](./media/PRO18.png)

##### **2.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **2.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l2_e2_flow.svg)

##### **2.4.4 Code Explanation:**

*   `WiFi.h` and `WebServer.h`: the ESP32 libraries for joining a WiFi network and handling HTTP requests.
*   `ESP32Servo.h`: the servo library, used here for the single soccer-clamp servo `myServo` on GPIO11.
*   `webpage.h`: a custom header holding the `index_html` string with the HTML, CSS and JavaScript of the page.



`server(80)` opens a Web server on port 80 — the default HTTP port, so the browser needs only the IP address with no port number appended.


`setMotor()` writes the two PWM duty cycles; `forward()`, `back()`, `left()` and `right()` set the two direction pins and then call it:



In `left()` the left wheel reverses while the right wheel goes forward, so the car pivots left on the spot — the same differential-steering idea used by the earlier car projects. `stop_Motor()` simply sets both speeds to 0.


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



The servo angle is the whole shooting mechanism. In `setup()` the servo is attached and moved to 160° so the clamp is open at power-on. Pressing `Close` writes 70°, which squeezes the ball and launches it; pressing `Open` returns to 160° for the next ball.




`setup()` initialises the serial monitor, motor pins, PWM channels and servo, then joins WiFi in a loop that prints a dot every 500 ms until connected:



After connecting it prints the IP address from `WiFi.localIP()` — this is the address you type into the browser. Three routes are registered: `/` serves the page, `/cmd` calls `handleCmd()`, and `/distance` returns a fixed `0` (a reserved interface, since this car has no ultrasonic sensor). Finally `server.begin()` starts listening, and `loop()` only calls `server.handleClient()` to keep answering requests.


The page uses a 3-column CSS grid. The four movement buttons use `onmousedown` / `onmouseup` (and the touch equivalents) so holding a button drives the car and releasing it sends `stop` — the car cannot run away if a finger slips. The `Open` / `Close` buttons use a simple `onclick`, because a shot is a single action. The `cmd()` function sends the request with `fetch('/cmd?move=' + c)`, and a 500 ms timer polls `/distance` to refresh the readout.

#### **2.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Gripper servo | GPIO11; closed 70°, open 160° |
| Servo signal | 50 Hz, pulse 500–2500 µs |
| Sweep step | 1° per write, 15 ms delay |
| Motor channels | A (left) IO40 / IO41, B (right) IO38 / IO21 |

#### **2.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Gripper servo | Signal | GPIO 11 | 5 V supply, common ground |
| Pan servo | Signal | GPIO 42 | Carries the ultrasonic |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **2.7 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **2.7.1 Experiment: Gripper Control and Grabbing**

(1) The fingers do not move at all after power-on

*   **Cause**: The signal wire is not on GPIO11, or the servo has no timer because the motor PWM claimed them.
*   **Solution**: Check that the orange / yellow wire goes to GPIO11. If the Serial Monitor also keeps restarting, add the four `allocateTimer()` lines before `attach()`.

(2) The fingers open so wide that they cannot hold anything

*   **Cause**: 160° is the widest open position of the linkage; for a small object the jaws close too late.
*   **Solution**: Reduce the open angle from 160 to about 150 — a smaller opening often grips more securely. Do not push the closing angle below 65°, where the servo strains and heats up.

(3) The jaws snap shut with a "pop" and the ball flies away

*   **Cause**: The degree-by-degree sweep was replaced by a direct `write(70)`, or `STEP_DELAY` was set to 0.
*   **Solution**: Keep the `for` loop and a non-zero `STEP_DELAY`. The 1.37 s interval is what gives the ball time to roll into the fingers.

(4) The fingers buzz at a certain angle

*   **Cause**: The servo is stalled against a mechanical limit.
*   **Solution**: Cut the power, move the fingers by hand to find the free travel, then pull 70° or 160° back a few degrees in the code.

(5) Compilation fails with `ESP32Servo.h: No such file or directory`

*   **Cause**: The servo library is not installed.
*   **Solution**: In the Arduino IDE open Tools → Manage Libraries, search for `ESP32Servo` and install it. The same library is used by Lesson 6.

##### **2.7.2 Experiment: Soccer Smart Car**

(1) Compilation fails with `webpage.h: No such file or directory`

*   **Cause**: The header file holding the web page is missing from the sketch folder.
*   **Solution**: Put `webpage.h` in the same folder as `18_Soccer_Car.ino` before compiling. It ships with the course code package — do not upload the `.ino` on its own.

(2) The Serial Monitor keeps printing dots and never connects

*   **Cause**: Wrong WiFi name or password, or a weak signal.
*   **Solution**: Check `ssid` and `password` for correct spelling and case. **ESP32 only supports 2.4 GHz WiFi — a 5 GHz network will not work.

(3) The browser says "Cannot reach this site"

*   **Cause**: The phone and the car are on different networks, mobile data is on, or the router has AP isolation enabled.
*   **Solution**: Make sure both devices join the same SSID, turn off mobile data, and disable "AP Isolation" in the router settings. Confirm the IP address is the one currently printed in the Serial Monitor.

(4) Pressing `Close` does not launch the ball

*   **Cause**: The servo cannot reach 70°, the ball is the wrong size, or the linkage is obstructed.
*   **Solution**: Press `Open` first and check that the clamp opens fully. Use a ball that fits the clamp, make sure nothing blocks the linkage, and verify the servo horn is not slipping on its shaft.

(5) The `+` / `-` buttons and the `ultrasonic: 0 cm` readout do nothing

*   **Cause**: These are leftovers from the WiFi-car page. This project has no pan servo or ultrasonic module, so `/distance` returns a fixed `0` and there is no `servo_plus` / `servo_minus` branch in the code.
*   **Solution**: This is expected — ignore them. Use `Open` / `Close` for the clamp and the four arrows for driving.

