### Lesson 9: WiFi Remote Control

![WiFi remote control car](./media/lesson_09.jpg)


*Note: the 8×16 LED matrix shown lit in the photo is fitted on the car, but this lesson's code does not drive it — the image is illustrative only.*
#### **9.1 Introduction:**

Turn your phone into a remote control and drive the car from a web browser — no app, no pairing. In this lesson the ESP32S3 Pro becomes a tiny web server: open its IP address, and a control page lets you drive forward/backward/left/right, pan the ultrasonic sensor, open the mechanical gripper, and switch into three self-driving modes (Line Track, Avoidance, Follow). This is the moment the car becomes genuinely fun.

The last two shorter experiments cover WiFi basics and a minimal Hello World web page as reference material — you do not need them to drive the car, so come back to them whenever you want to understand `wlan.connect()`.

#### **9.2 Principle:**


![WiFi STA and HTTP request/response](./media/pr9_http.svg)
- **WiFi STA mode**: in station mode the ESP32S3 joins an existing 2.4 GHz router as a client and receives an IP address on the same local network as your phone. ESP32 does not support 5 GHz networks, so the router must be 2.4 GHz.
- **HTTP request/response on port 80**: the board runs an HTTP server on the default port 80. Opening its IP sends a `GET /` request, and the server replies with the control page stored in `INDEX_HTML`. Pressing a button sends `GET /cmd?move=...`, which the server maps to a handler that drives the motors or servos and returns "OK".
- **State between requests**: HTTP is request-driven, so the page does not continuously stream commands. The `while True` loop keeps applying the current `carMode` (`manual`, `line`, `avoid`, `follow`) and motor state between requests; each button press or mode switch updates that state.

#### **9.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | 8×16 LED Matrix ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps9.jpg) |
| 5-Channel Line Tracking Sensor ×1 | HC-SR04 Ultrasonic Sensor ×1 | Mechanical Gripper ×1 |
| ![](../media/wps7.jpg) | ![](../media/wps4.jpg) | ![](../media/wps32.png) |
| Geared Motor with wheel ×4 |  |  |
| ![](../media/wps20.jpg) |  |  |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. This lesson needs a 2.4 GHz WiFi hotspot (Experiments 1–3). Batteries are supplied by the user.**

- **WiFi band**: the ESP32S3 only supports **2.4 GHz**. A 5 GHz-only router will not work.

#### **9.4 Experiment 1: WiFi Controlled Smart Car:**

##### **9.4.1 Expected Behavior:**

1. Open Thonny's REPL: dots appear, then `WiFi Connected Successfully!` and `IP Address: 192.168.x.x`. Note the IP.
2. On a phone on the **same WiFi**, open a browser and enter the IP — the **ESP32 Smart Car** control page appears.
3. Press and hold `↑` — both wheels run; release — the car stops. `Open`/`Close` moves the mechanical gripper.
4. Put the car on a black line and press `Line Track` — it drives itself. No USB cable is attached.

In `Line Track`, `Avoidance` or `Follow` mode, the direction buttons only act for the moment of the press and are immediately overridden by the active mode on the next loop; press `Manual Mode` (or `■`) before driving manually. In `Follow` mode, an invalid ultrasonic reading (`0 cm`) leaves the previous motor state unchanged, so a car that was moving forward keeps going — keep it propped up while testing.

![WiFi controlled smart car demo](./media/9-1.gif)

![The web control page on a phone](./media/image-20260920095951063.png)

##### **9.4.2 Test Code:**

- **Wiring check first**: this experiment uses the whole car — motors, two servos, ultrasonic and line sensor are all pre-wired during assembly. Confirm the battery is connected and the motor-driver GND shares the board GND before powering on; see the wiring table in Section 2.6.

:::{admonition} Note
:class: note
**Before running, change one thing**: replace `SSID` and `PASSWORD` at the top of the code with your own WiFi name and password — otherwise it won't connect.

Two more conditions must hold at the same time: the WiFi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

**This project has two files**: `1_WiFi_Controlled_Smart_Car.py` and `ESP32S3_4WD_Car.py`. The web page is embedded in the main program as `INDEX_HTML`, so there is no third file. Upload the library to `/lib` or the board root; use this version, since an older copy changes line-tracking and ranging behaviour.
:::

The library is in `MicroPython_Resource/lib/`.

`1_WiFi_Controlled_Smart_Car.py`:

```python
# ==================== 1. Import Modules ====================
import network
import socket
import time
from machine import Pin, PWM
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD

# Create the car control object
car = Keyes_ESP32S3_4WD()

# ==================== 2. WiFi Configuration ====================
# Change the SSID and password to match your own network
SSID = "your_SSID"
PASSWORD = "your_PASSWORD"

# ==================== 3. Hardware Pin Setup ====================
# Motor pins
MOTOR_AIN = 40
MOTOR_AEN = 41
MOTOR_BIN = 38
MOTOR_BEN = 21
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)

# Ultrasonic sensor pins
TRIG_PIN = 13
ECHO_PIN = 12
car.Ultrasonic_init(TRIG_PIN, ECHO_PIN)

# Line-tracking sensor pins (same pins as Lesson 6: SCL=9, SDA=8)
I2C_SCL = 9
I2C_SDA = 8
car.Line_init(I2C_SCL, I2C_SDA)

# 1) Pan servo (IO42): points the ultrasonic sensor
PAN_SERVO_PIN = 42
car.Servo_init(PAN_SERVO_PIN)
panAngle = 90
SERVO_STEP = 10
car.Servo_set_angle(panAngle)

# 2) Gripper servo (IO11): driven with plain PWM so no extra library method is needed
CLAW_SERVO_PIN = 11
claw_pwm = PWM(Pin(CLAW_SERVO_PIN), freq=50)

def set_claw_angle(angle):
    """Set the gripper servo angle (0-180 degrees)"""
    angle = max(0, min(180, angle))
    pulse_us = 500 + (angle / 180) * 2000
    duty = int(pulse_us / 20000 * 65535)
    claw_pwm.duty_u16(duty)

CLAW_OPEN_ANGLE = 110
CLAW_CLOSE_ANGLE = 60
servoAngle = CLAW_CLOSE_ANGLE
set_claw_angle(servoAngle)

# ==================== 4. Working Mode and Motion Parameters ====================
carMode = "manual"  # Current mode: manual / line / avoid / follow

# Base speed for line tracking (as in Lesson 6)
LINE_BASE_SPEED = 220

# Distance thresholds for avoidance and following
safeDistance = 30
closeDistanceFollow = 10
maxDistance = 50
closeDistanceAvoid = 15

def set_mode(m):
    """Switch the car to a different working mode"""
    global carMode, panAngle
    if m in ["manual", "line", "avoid", "follow"]:
        carMode = m
        car.stop_motor()
        if m == "manual":
            panAngle = 90
            car.Servo_set_angle(90)

# ==================== 5. Autonomous Mode Algorithms ====================
def run_line():
    """Five-channel infrared line tracking (Lesson 6 logic)"""
    A, B, C, D, E = car.Line_get_data()
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    if state == 0b01110:
        # Line under the middle probes: drive straight ahead
        car.forward(LINE_BASE_SPEED, LINE_BASE_SPEED)
    elif state in (0b11100, 0b11000, 0b10000):
        # Line drifted left: steer left to correct
        car.left(LINE_BASE_SPEED, LINE_BASE_SPEED)
    elif state in (0b00111, 0b00011, 0b00001):
        # Line drifted right: steer right to correct
        car.right(LINE_BASE_SPEED, LINE_BASE_SPEED)
    elif state == 0b00000:
        # Line lost completely: stop at once
        car.stop_motor()
    else:
        # Other slight offsets: creep forward slowly
        car.forward(150, 150)
        
    time.sleep_ms(20)

def run_follow():
    """Ultrasonic following mode"""
    dist = car.Ultrasonic_measure_distance()
    if safeDistance < dist <= maxDistance:
        car.forward(150, 150)
    elif (closeDistanceFollow <= dist <= safeDistance) or dist > maxDistance:
        car.stop_motor()
    elif 0 < dist < closeDistanceFollow:
        car.back(105, 150)
    time.sleep_ms(50)

def run_avoidance():
    """Ultrasonic obstacle avoidance mode"""
    global panAngle
    dist = car.Ultrasonic_measure_distance()
    if 0 < dist <= closeDistanceAvoid:
        car.stop_motor()
        # Scan left (180 degrees)
        car.Servo_set_angle(180)
        time.sleep_ms(300)
        left_dist = car.Ultrasonic_measure_distance()
        time.sleep_ms(50)

        # Scan right (0 degrees)
        car.Servo_set_angle(0)
        time.sleep_ms(300)
        right_dist = car.Ultrasonic_measure_distance()
        time.sleep_ms(50)

        # Return the sensor to centre (90 degrees)
        car.Servo_set_angle(90)
        panAngle = 90

        # Turn towards the side with more clearance
        if left_dist > right_dist:
            car.left(255, 255)
        else:
            car.right(255, 255)
        time.sleep_ms(400)
    else:
        car.forward(150, 150)
        time.sleep_ms(50)

# ==================== 6. Connect to WiFi ====================
wlan = network.WLAN(network.STA_IF)
if wlan.active():
    try:
        wlan.disconnect()
    except Exception:
        pass
    wlan.active(False)
    time.sleep(0.2)

wlan.active(True)
time.sleep(0.5)

print("Connecting to WiFi:", SSID)
wlan.connect(SSID, PASSWORD)

retry_count = 30
while not wlan.isconnected() and retry_count > 0:
    time.sleep(0.5)
    print(".", end="")
    retry_count -= 1
print()

if wlan.isconnected():
    print("WiFi Connected Successfully!")
    print("IP Address:", wlan.ifconfig()[0])
else:
    print("WiFi Connection Failed! Running in offline mode.")

# ==================== 7. Web Server Setup ====================
INDEX_HTML = """<!DOCTYPE html><html><head>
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
<button class="v" onclick="cmd('servo_plus')">Pan-L</button>
<button class="f" onmousedown="cmd('forward')" onmouseup="cmd('stop')" ontouchstart="cmd('forward')" ontouchend="cmd('stop')">↑</button>
<button class="v" onclick="cmd('servo_minus')">Pan-R</button>
<button class="l" onmousedown="cmd('left')" onmouseup="cmd('stop')" ontouchstart="cmd('left')" ontouchend="cmd('stop')">←</button>
<button class="s" onclick="cmd('stop')">■</button>
<button class="r" onmousedown="cmd('right')" onmouseup="cmd('stop')" ontouchstart="cmd('right')" ontouchend="cmd('stop')">→</button>
<button class="x" onclick="cmd('claw_open')">Open</button>
<button class="b" onmousedown="cmd('backward')" onmouseup="cmd('stop')" ontouchstart="cmd('backward')" ontouchend="cmd('stop')">↓</button>
<button class="x" onclick="cmd('claw_close')">Close</button>
</div></div>
<script>
function cmd(c){document.getElementById('st').innerText='Command: '+c;fetch('/cmd?move='+c);}
function setMode(m){document.getElementById('st').innerText='Mode: '+m;fetch('/cmd?mode='+m);}
setInterval(()=>{fetch('/distance').then(r=>r.text()).then(t=>document.getElementById('d').innerText=t);},500);
</script></body></html>"""

s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(('', 80))
s.listen(5)
s.setblocking(False)  # Keep accept() non-blocking so the loop can also drive the car
print("Web Server Started! Current Mode: manual")

# ==================== 8. Main Scheduling Loop ====================
while True:
    # 8.1 Handle one HTTP request without blocking
    conn = None
    try:
        conn, addr = s.accept()
        conn.settimeout(0.1)
        request = conn.recv(1024).decode('utf-8')
        
        first_line = request.split('\r\n')[0]
        parts = first_line.split(' ')
        path = parts[1] if len(parts) >= 2 else "/"

        # Serve the home page
        if path in ("/", "/index.html"):
            response = 'HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nConnection: close\r\n\r\n' + INDEX_HTML
            conn.send(response.encode('utf-8'))

        # Handle control commands
        elif path.startswith("/cmd"):
            params = {}
            if "?" in path:
                query = path.split("?", 1)[1]
                for p in query.split("&"):
                    if "=" in p:
                        k, v = p.split("=", 1)
                        params[k] = v

            # Mode switch
            if "mode" in params:
                set_mode(params["mode"])
            # Movement and servo commands
            elif "move" in params:
                move = params["move"]
                if move == "forward": car.forward(200, 200)
                elif move == "backward": car.back(200, 200)
                elif move == "left": car.left(200, 200)
                elif move == "right": car.right(200, 200)
                elif move == "stop": set_mode("manual")
                elif move == "servo_plus":
                    panAngle = min(180, panAngle + SERVO_STEP)
                    car.Servo_set_angle(panAngle)
                elif move == "servo_minus":
                    panAngle = max(0, panAngle - SERVO_STEP)
                    car.Servo_set_angle(panAngle)
                elif move == "claw_open":
                    servoAngle = CLAW_OPEN_ANGLE
                    set_claw_angle(servoAngle)
                elif move == "claw_close":
                    servoAngle = CLAW_CLOSE_ANGLE
                    set_claw_angle(servoAngle)

            response = 'HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nOK'
            conn.send(response.encode('utf-8'))

        # Ultrasonic distance query
        elif path == "/distance":
            dist = car.Ultrasonic_measure_distance()
            response = 'HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n' + str(dist)
            conn.send(response.encode('utf-8'))

    except OSError:
        # No client waiting: fall through and keep the main loop running
        pass
    except Exception as e:
        print("HTTP Error:", e)
    finally:
        if conn:
            try:
                conn.close()
            except Exception:
                pass

    # 8.2 Run the state machine for the current mode
    if carMode == "line":
        run_line()
    elif carMode == "avoid":
        run_avoidance()
    elif carMode == "follow":
        run_follow()
```

##### **9.4.3 Flowchart:**

![WiFi controlled car flowchart](./media/wifi_car_flow.svg)

##### **9.4.4 Code Explanation:**

Four points matter here:

- **Non-blocking server**: `s.setblocking(False)` makes `accept()` return immediately. Each loop serves at most one request (`except OSError: pass` means "nobody called"), then runs one step of the active mode. That is how the car can drive itself while the page stays responsive.
- **One "gear" variable**: `carMode` (`manual`/`line`/`avoid`/`follow`) is the state machine. A `/cmd?mode=` request changes it; `set_mode()` stops the motors on every switch. `■` also calls `set_mode("manual")`, so stop always returns control to you. A direction button does not change `carMode`, so in an automatic mode the next loop immediately overwrites that one-shot motor command.
- **Two servos, two methods**: the pan servo uses the library (`car.Servo_init(42)` / `Servo_set_angle()`); the gripper uses a small local PWM helper `set_claw_angle()` with the same 50 Hz / 500–2500 µs timing.
- **Reusing one distance number**: `Ultrasonic_measure_distance()` returns 0 on an invalid reading. `run_avoidance()` treats non-positive as "clear" and drives forward — keep the car propped up while testing. `run_follow()` uses 10/30/50 cm thresholds; `dist == 0` matches none of its three branches, so it holds the previous motor state and a forward-moving car keeps going on a timeout.

This MicroPython version uses five state groups with fixed `left()`/`right()` calls, keeping the line-tracking logic compact.

#### **9.5 Experiment 2: ESP32S3 WiFi Basics (reference):**

##### **9.5.1 Expected Behavior:**

A small program connects to your router and prints `Connecting to WiFi...`, then `Connected to WiFi` and `IP Address: 192.168.x.x` in Thonny's REPL.

![Serial monitor showing successful connection and IP address](./media/image-20260915094029964.png)

##### **9.5.2 Test Code:**

- **Wiring check first**: this experiment needs no extra wiring — just the WiFi antenna snapped on and a USB cable to the computer. See the wiring table in Section 2.6.

Replace `SSID`/`PASSWORD` with your own 2.4 GHz credentials.

```python
# Import the network module, akin to taking out the "WiFi settings" toolbox from a phone, used to manage WiFi connections
import network
# Import the time module, used to pause/wait (delay) execution, much like counting seconds
import time

# Please modify "your_SSID" to your WiFi name (be sure to keep the English double quotes)
SSID = "your_SSID"
# Please modify "your_PASSWORD" to your WiFi password (be sure to keep the English double quotes)
PASSWORD = "your_PASSWORD"

# Create a WLAN (Wireless Local Area Network) object with interface type STA (Station mode, which connects to a router)
wlan = network.WLAN(network.STA_IF)

# Activate the WLAN interface, equivalent to turning on the phone's WiFi switch
wlan.active(True)

# Print a connection prompt message, which will be displayed in the computer's serial monitor
print("Connecting to WiFi...")

# Connect to the specified WiFi network, providing the previously set name and password to the development board
wlan.connect(SSID, PASSWORD)

# Loop to check the WiFi connection status
# If not connected successfully (isconnected() returns False), it will stay in this loop waiting
while not wlan.isconnected():
    # Delay for 1 second, giving the development board a moment to "handshake" with the router
    time.sleep(1)
    # Print a connecting prompt message so you know it is still trying to connect
    print("Connecting to WiFi...")

# Connection successful, exit the waiting loop above, and the program proceeds downwards
print("Connected to WiFi")

# Retrieve network configuration information; ifconfig() returns a tuple containing 4 items: (IP address, subnet mask, gateway, DNS server)
# We only need the first element (index 0), which is the IP address, and store it in the ip_address variable
ip_address = wlan.ifconfig()[0]

# Print the obtained IP address so you can see the development board's "network house number" on your computer
print("IP Address:", ip_address)
```

##### **9.5.3 Flowchart:**

![WiFi basics flowchart](./media/wifi_basic_flow.svg)

##### **9.5.4 Code Explanation:**

- `network.WLAN(network.STA_IF)` puts the board in station mode (like a phone joining a router).
- `wlan.connect(SSID, PASSWORD)` starts the request; the `while` loop waits until `wlan.isconnected()` is true.
- `wlan.ifconfig()[0]` is the assigned IP — the same address you type into the phone in Experiment 1.

![ESP32S3 WiFi functional architecture](./media/a68.png)

#### **9.6 Experiment 3: Web Page Display:**

##### **9.6.1 Expected Behavior:**

After running, Thonny's REPL prints dots while connecting, then `WiFi connected`, `IP Address: 192.168.x.x` and `HTTP server started`. Open that IP in a browser on the same LAN — the page shows a **Hello World** heading plus a line saying it is served by ESP32S3 Pro. Each refresh prints `Client connected from ...` in the REPL.

![Effect diagram of a mobile phone or computer browser displaying the Hello World webpage](./media/a70.png)

##### **9.6.2 Test Code:**

- **Wiring check first**: this experiment needs no extra wiring — just the WiFi antenna snapped on and a USB cable to the computer. See the wiring table in Section 2.6.

Replace `SSID`/`PASSWORD` with your own 2.4 GHz credentials.

```python
# Import the network module to manage WiFi connections
import network
# Import the socket module to create a TCP server (equivalent to establishing a communication channel)
import socket
# Import the time module for delays
import time

# Please replace the following information with your network credentials (your WiFi name and password)
SSID = "your_SSID"          # Change to your WiFi name
PASSWORD = "your_PASSWORD"  # Change to your WiFi password

# Define the HTML page content to be displayed, using triple quotes to preserve multi-line formatting; this is akin to the "letter content" we want to send to the browser
HTML = """<!DOCTYPE html>
<html>
  <head>
    <meta charset="UTF-8">
    <title>ESP32 Web Server</title>
  </head>
  <body>
    <h1>Hello World</h1>
    <p>This is a web page provided by ESP32S3 Pro.</p>
  </body>
</html>
"""

# ==================== Connect to WiFi ====================
# Create a WLAN object with interface type STA (Station mode, i.e., connecting to a router)
wlan = network.WLAN(network.STA_IF)
# Activate the WLAN interface, turning on the WiFi switch
wlan.active(True)
# Connect to the specified WiFi network
wlan.connect(SSID, PASSWORD)

# Print connection prompt
print("Connecting to WiFi...")
# Loop to check connection status until successfully connected
while not wlan.isconnected():
    # Delay for 500 milliseconds (0.5 seconds) to allow faster feedback during the connection process
    time.sleep(0.5)
    # Print a dot to indicate an ongoing connection attempt, without a newline
    print(".", end="")

# Connection successful, print a newline and message
print()
print("WiFi connected")
# Get and print the IP address; ifconfig()[0] extracts the IP address
print("IP Address:", wlan.ifconfig()[0])

# ==================== Start HTTP Server ====================
# Create a TCP socket using IPv4 and TCP protocols, akin to getting a telephone
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
# Set address reuse to avoid port occupation after restart, akin to allowing a phone to be called right after hanging up
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
# Bind to port 80 (the default HTTP port) across all network interfaces. Port 80 is the "default front door" for web access
s.bind(('', 80))
# Start listening with a maximum backlog of 5 connections, akin to waiting by the phone with a maximum queue of 5 people
s.listen(5)

# Print server startup information
print("HTTP server started")

# Main loop to continuously handle client requests. This is an infinite loop that keeps the server running without resting
while True:
    # Wait for a client connection, returning the connection object (conn) and client address (addr), akin to answering a phone call
    conn, addr = s.accept()
    # Print the client address to see who is visiting us
    print("Client connected from", addr)
    try:
        # Receive client request data (up to 1024 bytes), listening to what the other party said over the phone
        request = conn.recv(1024)
        # Construct the HTTP response header, specifying the content type as HTML, encoding as UTF-8, and appending our HTML web content
        response = 'HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nConnection: close\r\n\r\n' + HTML
        # Send the response content encoded in UTF-8, "speaking" the web content to the browser
        conn.send(response.encode('utf-8'))
    except Exception as e:
        # If an exception occurs (e.g., a sudden network drop), print the error message
        print("Error:", e)
    finally:
        # Close the client connection, akin to hanging up the phone and getting ready for the next call
        conn.close()
```

##### **9.6.3 Flowchart:**

![Web page display flowchart](./media/l9_e3_flow.svg)

##### **9.6.4 Code Explanation:**

- **Socket server**: `socket.socket()` creates a TCP socket, `bind(('', 80))` listens on the default HTTP port, and `listen(5)` queues incoming browsers.
- **HTML page**: `HTML` is a triple-quoted string holding the page sent to the browser; no escaping is needed.
- **Request loop**: `accept()` waits for a client, `recv()` reads its request, and the response is built from an HTTP 200 header plus the `HTML` body before `send()` and `close()`.
- **Connection print**: `print("Client connected from", addr)` shows who opened the page, so you can confirm a request arrived.

#### **9.7 Parameters:**

| Item | Parameter |
| --- | --- |
| Speed range | 0–255 command range (mapped to 16-bit `duty_u16`; direction is set by the AIN/BIN pins) |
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
| Gripper Servo | Signal | GPIO 11 | local `set_claw_angle()` |
| Pan servo | Signal | GPIO 42 | `car.Servo_set_angle()`, carries the ultrasonic |
| Ultrasonic | TRIG / ECHO | GPIO 13 / 12 | Range finding |
| Line tracking (PCF8574) | SDA / SCL | GPIO 8 / 9 | I2C address 0x20 |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

- GPIO8/GPIO9 are shared by the line sensor (I2C) and the optional 8×16 matrix (CLK/DIN). This program does not start the matrix, so there is no conflict; do not run the matrix example at the same time.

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

(1) The car does not respond to the phone: check the chain — a wrong password or a 5 GHz network keeps it from connecting (endless dots in the REPL). Use **2.4 GHz**, snap the antenna on, and move closer. If an IP appears but the page will not open, enter it with `http://` on a phone on the same WiFi, turn off mobile data, and disable AP isolation.

(2) `ImportError: no module named 'ESP32S3_4WD_Car'`: upload `ESP32S3_4WD_Car.py` to `/lib` or the board root, and use the current version.

(3) Avoidance drives forward with no obstacle: an invalid reading returns 0, which the code treats as "clear". Prop the car up while testing.

(4) The mechanical gripper buzzes or the board reboots: the servo stalled at its limit. Power off, lower the open angle, and power the servos separately with a common ground.

For general library or upload problems, see Section 5.5. Experiment 2 uses the same WiFi checks as (1).
