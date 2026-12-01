# 4.16 WiFi Controlled Smart Car

## 4.16.1 Lesson Introduction

Hello! Welcome to the super fun smart car lesson! In the previous lesson we connected the ESP32S3 (the "brain" of our car) to WiFi and served a simple webpage. Now we will give that brain four different jobs.

In this lesson the ESP32S3 Pro becomes a tiny website host **and** an autonomous robot. Open a browser on your phone, type in one address, and you get a control panel: a 3×3 pad for driving, two buttons for the camera pan, two buttons for a mechanical claw (an **optional expansion**), and — the new part — four mode buttons. Press **Line Track**, **Avoidance** or **Follow**, and the car keeps driving by itself while the web page stays responsive. Press **Manual Mode** to take the wheel back. No app to install, no extra library to download: the whole page lives inside the program you are about to read.

## 4.16.2 Lesson Objectives

*   **Build a Web Remote**: Write a MicroPython program that turns button presses on a phone into motor commands (`forward`, `backward`, `left`, `right`, `stop`) over HTTP.
*   **Control the Pan Servo (and an Optional Claw)**: Drive the ultrasonic **pan servo** (GPIO42) through the car library, and — only if the optional gripper is fitted — the **claw servo** (GPIO11) with a small PWM function of our own; read the ultrasonic distance and show it on the page.
*   **Switch Between Four Modes**: Understand how a single `carMode` variable selects `manual`, `line`, `avoid` or `follow` behaviour, and how a `/cmd?mode=...` request changes it.
*   **Keep Two Things Running at Once**: Learn why the listening socket must be **non-blocking**, so that the car can follow a line while the web server is still answering requests.
*   **Debug Network Issues**: Learn to read the REPL / Serial Monitor output and fix common WiFi connection and webpage access failures.

## 4.16.3 Lesson Equipment

Before getting started, let's take inventory of our "gear":

| Component Name     | Specification/Model                         | Quantity | Notes (Layman's Explanation)                                 |
| :----------------- | :------------------------------------------ | :------- | :----------------------------------------------------------- |
| Main Control Board | ESP32S3 Pro Development Board               | 1        | Core controller with built-in WiFi, acting as the car's "brain". |
| Expansion Board    | ESP32S3 Pro Expansion Board                 | 1        | The "neural hub" that carries the motor driver and all the sockets. |
| Battery Case       | 6-slot AA case or 2-slot 18650 case         | 1        | Batteries supply the motors; bring your own.                  |
| Geared Motor       | TT Motor with wheels                        | 2        | The "legs" that drive the car.                               |
| Ultrasonic Module  | HC-SR04 or compatible                       | 1        | The "eyes": measures distance by timing an echo.             |
| Pan Servo          | SG90 or MG90S                               | 1        | Rotates the ultrasonic module left / right (GPIO42).          |
| Claw Servo (optional expansion) | SG90 or MG90S + gripper kit | 0 or 1 | **Add-on, not included in the standard car kit.** Only needed for the `Open` / `Close` buttons (GPIO11). |

> **⚠️ The mechanical claw is an optional expansion, not part of the standard car**
>
> A standard car has **one servo**: the pan servo on GPIO42, which turns the ultrasonic module. The claw is an **add-on**: a second SG90/MG90S plus a gripper frame, wired to GPIO11. Everything in this lesson — WiFi, the web page, manual driving, Line Track, Avoidance and Follow — works without it.
>
> If no gripper is fitted, simply leave GPIO11 unconnected and ignore the `Open` / `Close` buttons. They only send a PWM signal to an unused pin: no visible action, no damage, and **no code change is needed**.
>
> The two servos are also driven differently: the pan servo uses `car.Servo_init(42)` / `car.Servo_set_angle()` from the library, while the claw uses the small `machine.PWM` helper `set_claw_angle()` written in the main program, so the program never depends on a claw-specific library method.

## 4.16.4 Lesson Principles

Before getting our hands dirty, let's understand the underlying principles.

### 1. WiFi Connection Principle: Equipping the Brain with "Ears"

The ESP32S3 Pro has a built-in WiFi chip, like a pair of sensitive "ears". When we give it our router's name (the **SSID**) and password, it asks to join the network. Once the password is accepted, the router assigns it a unique "house number" — the **IP address** (e.g. `192.168.1.105`). Any other device on the same WiFi, such as your phone, can then find the board by that address.

### 2. HTTP: The Universal "Language"

We use the **HTTP protocol**. Think of it as a standard letter format: the phone (the postman) delivers a request letter such as `GET /cmd?move=forward`, and the ESP32 replies with a response letter containing either a whole web page or a short `OK`. Because HTTP is the most basic language of the internet, every phone, tablet and computer understands it without installing any special software.

### 3. Application Scenario: The Webpage is the Remote Control

A traditional infrared remote needs line of sight and a dedicated receiver. Here the ESP32S3 becomes a tiny Web Server instead. The HTML page is stored as one long Python string called `INDEX_HTML`, right inside the main program — there is **no separate `webpage.py` or `webpage.h` file to upload**. When the phone visits `/`, the board sends that string. Clicking a button makes the browser `fetch()` a URL:

| Button pressed | URL sent by the browser |
| :------------ | :---------------------- |
| `↑`           | `/cmd?move=forward`    |
| `■`           | `/cmd?move=stop`        |
| `Line Track`  | `/cmd?mode=line`        |
| `Follow`      | `/cmd?mode=follow`     |

The program reads the first line of the request, splits out the path, and decides what to do. A third route, `/distance`, is polled every 500 ms by the page so the `Ultrasonic: xx cm` figure keeps updating.

### 4. Differential Steering: Why Two Wheels Can Turn a Car

A car with two driven wheels has no steering gear. It turns by making the wheels travel at different speeds:

*   **Both forward at the same speed** → straight line.
*   **Left wheel backward, right wheel forward** → spins left on the spot.
*   **Left wheel forward, right wheel backward** → spins right on the spot.

The library wraps this in four simple calls — `car.forward(a, b)`, `car.back(a, b)`, `car.left(a, b)`, `car.right(a, b)` — where `a` and `b` are PWM speeds from 0 to 255. `car.stop_motor()` sets both to 0. Manual commands use 200; the autonomous modes use different values (see §6).

### 5. Five-Channel Line Tracking: Five Sensors, Two Wires

Each probe is an infrared reflector: black tape absorbs the light, white paper reflects it, so each probe answers one yes/no question — "is there black under me?" Five answers together describe **where** the line is relative to the car.

Five probes would normally cost five GPIO pins. Here they are read through a **PCF8574** I2C expander, which costs only two pins (SDA = GPIO8, SCL = GPIO9) and returns all of its inputs in a single byte. The library inverts the byte so that `1` means "black detected", and the program packs the five results into one number:

```python
# 16_ESP32S3_WiFi_Car.py:82-83
A, B, C, D, E = car.Line_get_data()
state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E
```

`0b01110` means the three middle probes see black — perfectly centred. `0b11100` means the line has drifted to one side. A handful of `if / elif` tests on that number is enough to choose the next motor command.

### 6. Ultrasonic Ranging and Two Judgement Rules

The HC-SR04 is triggered with a 10 µs pulse on TRIG, then ECHO stays high for as long as the sound takes to come back. The library converts that time to centimetres:

```python
# ESP32S3_4WD_Car.py:284
distance = duration * 0.034 / 2
```

We divide by two because the sound travels to the obstacle **and back**. The same number is reused by two modes with two different sets of thresholds:

| Mode      | Constant              | Value  | Meaning                                              |
| :-------- | :--------------------- | :----- | :--------------------------------------------------- |
| Following | `closeDistanceFollow` | 10 cm  | Closer than this → back away                          |
| Following | `safeDistance`         | 30 cm  | 10–30 cm → hold position                              |
| Following | `maxDistance`         | 50 cm  | 30–50 cm → drive forward; beyond 50 cm → stop         |
| Avoidance | `closeDistanceAvoid`  | 15 cm  | Closer than this → stop and scan left / right         |

> **Important**: `car.Ultrasonic_measure_distance()` returns **0** when the echo times out or the reading is outside the 2–300 cm window. Treat 0 as "I do not know", not as "the road is clear". In this program the avoidance routine treats any non-positive reading as clear space and drives forward; point the sensor at a real surface and keep the car propped up while testing (see 4.16.9 and 4.16.10).

### 7. A Non-Blocking Server and a Mode State Machine

This is the one idea that makes the whole lesson work. A normal socket server calls `accept()` and **waits** until a phone connects — during that wait the car cannot do anything else. An autonomous car, however, must read sensors and adjust its motors many times per second.

The solution has two parts:

```python
# 16_ESP32S3_WiFi_Car.py:219, 226-229, 295-301
s.setblocking(False)          # Keep accept() non-blocking so the loop can also drive the car
...
conn, addr = s.accept()       # inside try; OSError means "no client right now"
...
if carMode == "line":
    run_line()
elif carMode == "avoid":
    run_avoidance()
elif carMode == "follow":
    run_follow()
```

Each pass through `while True` does two jobs in order: **8.1** try to serve one HTTP request (and quietly carry on if there is none), then **8.2** run exactly one step of the current mode. `carMode` is the state machine: the web page changes it through `/cmd?mode=...`, and the loop reads it. Because there is no `time.sleep()` at the end of the loop, the car keeps reacting while the server keeps listening.

## 4.16.5 Wiring Instructions

Before starting the wiring, **make sure all devices are powered off** (disconnect the battery or USB cable) to prevent short circuits.

> **💡 Terminology Tips**:
>
> *   **Pin / GPIO**: A metal interface on the chip that your program can drive high or low.
> *   **PWM**: Pulse Width Modulation — "regulating voltage by switching the power on and off extremely fast", used here for motor speed and servo angles.
> *   **I2C**: A two-wire bus (SDA for data, SCL for clock) that lets one chip talk to several sensors.
> *   **Common Ground (GND)**: All devices must share the same 0 V reference, otherwise their signals cannot be understood.

### Detailed Wiring Table

| Module Name                 | Module Pin              | ESP32S3 Pro Pin                  | Description                                                  |
| :-------------------------- | :---------------------- | :------------------------------- | :----------------------------------------------------------- |
| **Left Motor (Channel A)**  | Direction Control (AIN) | GPIO 40                          | Sets the left motor's direction.                             |
|                             | Speed Control (AEN)     | GPIO 41                          | PWM signal sets the left motor's speed.                      |
| **Right Motor (Channel B)** | Direction Control (BIN) | GPIO 38                          | Sets the right motor's direction.                             |
|                             | Speed Control (BEN)     | GPIO 21                          | PWM signal sets the right motor's speed.                     |
| **Pan Servo**               | Signal                  | GPIO 42                          | Rotates the ultrasonic module; driven by `car.Servo_set_angle()`. |
| **Claw Servo (optional expansion)** | Signal        | GPIO 11                          | **Skip this row if no gripper is fitted.** Driven by `set_claw_angle()` with `machine.PWM`. |
| **Ultrasonic Module**       | TRIG                    | GPIO 13                          | Sends out the ultrasonic pulse.                              |
|                             | ECHO                    | GPIO 12                          | Receives the reflected echo.                                 |
| **Line Tracking (PCF8574)** | SDA                     | GPIO 8                           | I2C data line; all five probes arrive in one byte.            |
|                             | SCL                     | GPIO 9                           | I2C clock line.                                              |
|                             | VCC / GND               | 3.3V / GND                       | Power for the expander board.                                |
| **Power Supply**            | Positive (VCC/VM)       | Battery case positive            | Powers the motor driver.                                     |
|                             | Negative (GND)          | Battery case negative / board GND | **Must share a common ground** with the development board.    |

> **⚠️ Precautions**:
>
> 1. The motor driver GND **must** be connected to the ESP32S3 Pro GND. Without a shared 0 V reference the control signals are meaningless.
> 2. GPIO8 / GPIO9 are also the CLK / DIN pins of the optional 8×16 LED matrix (its driver lives in the library). This program never initialises the matrix, so there is no conflict here — but do not run the matrix example at the same time, and remember that these two pins are shared on the hardware.
> 3. Servos draw a large instantaneous current when they turn. If the **optional** claw is fitted and the board reboots when it moves, power the servos separately (still with a common ground).

## 4.16.6 Example Code

Two files are needed on the board:

1.  `MicroPython_Resource/codes/16_ESP32S3_WiFi_Car.py` — the program below. Upload it to the board's root directory (or run it directly from Thonny).
2.  `MicroPython_Resource/lib/ESP32S3_4WD_Car.py` — the car library it imports. Upload it to `/lib` on the board (or to the root directory). **Make sure it is this version of the library**; an older copy will not provide the same line-tracking and ranging behaviour.

The web page is embedded in the program as `INDEX_HTML`, so there is **no third file**. Before uploading, replace `your_SSID` and `your_PASSWORD` with your own 2.4 GHz network credentials (keep the English double quotes).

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

# Line-tracking sensor pins (same pins as Lesson 9: SCL=9, SDA=8)
I2C_SCL = 9
I2C_SDA = 8
car.Line_init(I2C_SCL, I2C_SDA)

# 1) Pan servo (IO42): points the ultrasonic sensor
PAN_SERVO_PIN = 42
car.Servo_init(PAN_SERVO_PIN)
panAngle = 90
SERVO_STEP = 10
car.Servo_set_angle(panAngle)

# 2) Claw servo (IO11): driven with plain PWM so no extra library method is needed
CLAW_SERVO_PIN = 11
claw_pwm = PWM(Pin(CLAW_SERVO_PIN), freq=50)

def set_claw_angle(angle):
    """Set the claw servo angle (0-180 degrees)"""
    angle = max(0, min(180, angle))
    pulse_us = 500 + (angle / 180) * 2000
    duty = int(pulse_us / 20000 * 65535)
    claw_pwm.duty_u16(duty)

CLAW_OPEN_ANGLE = 140
CLAW_CLOSE_ANGLE = 90
servoAngle = CLAW_CLOSE_ANGLE
set_claw_angle(servoAngle)

# ==================== 4. Working Mode and Motion Parameters ====================
carMode = "manual"  # Current mode: manual / line / avoid / follow

# Base speed for line tracking (as in Lesson 9)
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
    """Five-channel infrared line tracking (Lesson 9 logic)"""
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

## 4.16.7 Code Explanation

The program is divided into eight numbered blocks. Read them in that order — each one sets up something the next one needs.

### 1. Imports and the Car Object (lines 1–9)

`network` joins the WiFi, `socket` builds the tiny web server, `time` provides delays, and `machine.Pin / PWM` drive the optional claw servo. The only project-specific import is:

```python
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
car = Keyes_ESP32S3_4WD()
```

Note what is **absent**: there is no `import webpage` and no `INDEX_HTML` import from the library. The class gives us `Motor_init`, `Ultrasonic_init`, `Line_init`, `Servo_init`, `Servo_set_angle`, `Line_get_data`, `Ultrasonic_measure_distance` and the four motion helpers. Everything else (the claw, the web page, the modes) is written in this one file.

### 2. Pin Setup and the Two Servos (lines 16–55)

The first block hands the library its pin numbers: motors `40 / 41 / 38 / 21`, ultrasonic `13 / 12`, and the line-tracker I2C bus `SCL = 9`, `SDA = 8`.

The **pan servo** (GPIO42) belongs to the library: `car.Servo_init(42)` creates a 50 Hz PWM and `car.Servo_set_angle()` maps 0–180° onto a 500–2500 µs pulse. Its current angle is remembered in `panAngle`, starting at 90° (straight ahead), and `SERVO_STEP = 10` means each `Pan-L` / `Pan-R` press moves it by ten degrees.

The **claw servo** (GPIO11) belongs to the optional gripper expansion. If your car does not have one, you can ignore this paragraph — nothing else in the program depends on it. When the gripper is fitted, the servo is handled locally instead:

```python
# 16_ESP32S3_WiFi_Car.py:43-50
claw_pwm = PWM(Pin(CLAW_SERVO_PIN), freq=50)

def set_claw_angle(angle):
    """Set the claw servo angle (0-180 degrees)"""
    angle = max(0, min(180, angle))
    pulse_us = 500 + (angle / 180) * 2000
    duty = int(pulse_us / 20000 * 65535)
    claw_pwm.duty_u16(duty)
```

It is exactly the same 50 Hz / 500–2500 µs maths as the library's servo function, just written out so the main program does not depend on a library method that may not exist. `CLAW_OPEN_ANGLE = 140` and `CLAW_CLOSE_ANGLE = 90`; the claw starts closed.

### 3. The Web Page (lines 175–213)

`INDEX_HTML` is one triple-quoted Python string containing HTML, CSS and JavaScript. The CSS builds a white card with a 2-column `.mode-grid` (four blue mode buttons) and a 3-column `.grid` (nine control buttons). Every button calls one of two JavaScript helpers:

```javascript
function cmd(c){document.getElementById('st').innerText='Command: '+c;fetch('/cmd?move='+c);}
function setMode(m){document.getElementById('st').innerText='Mode: '+m;fetch('/cmd?mode='+m);}
```

Direction buttons use `onmousedown` / `onmouseup` (plus `ontouchstart` / `ontouchend` for phones): **hold to move, release to stop**. That is a safety design — if you let go, or your finger slips, the car does not keep driving. A third line polls the sensor twice a second:

```javascript
setInterval(()=>{fetch('/distance').then(r=>r.text()).then(t=>document.getElementById('d').innerText=t);},500);
```

Because the page contains only plain ASCII characters, it needs no `<meta charset>` tag; the HTTP response header already declares `charset=UTF-8`.

### 4. Mode Variables and `set_mode()` (lines 57–77)

`carMode` starts as `"manual"`. Four distance constants control the automatic modes, and `LINE_BASE_SPEED = 220` sets the tracking speed. `set_mode(m)` is the single place where the state changes:

```python
# 16_ESP32S3_WiFi_Car.py:69-77
def set_mode(m):
    """Switch the car to a different working mode"""
    global carMode, panAngle
    if m in ["manual", "line", "avoid", "follow"]:
        carMode = m
        car.stop_motor()
        if m == "manual":
            panAngle = 90
            car.Servo_set_angle(90)
```

Only the four legal names are accepted; every switch stops the motors; returning to manual also re-centres the pan servo and resets `panAngle` to match it. Note that the `■` button calls `set_mode("manual")` too — pressing stop always brings the car back under manual control.

### 5. The Three Autonomous Modes (lines 79–144)

| Function         | What it reads | Decision |
| :--------------- | :------------ | :------- |
| `run_line()`     | `car.Line_get_data()` → five bits packed into `state` | `0b01110` → straight at `LINE_BASE_SPEED`; `0b11100 / 0b11000 / 0b10000` → `car.left()`; `0b00111 / 0b00011 / 0b00001` → `car.right()`; `0b00000` (line lost) → `car.stop_motor()`; any other pattern → creep forward at 150. One pass takes about 20 ms. |
| `run_follow()`   | `car.Ultrasonic_measure_distance()` | 30–50 cm → forward at 150; 10–30 cm or beyond 50 cm → stop; closer than 10 cm → back at `(105, 150)`. |
| `run_avoidance()`| distance, then two scans | Within 15 cm → stop, swing the pan to 180° and 0° to measure left and right clearance, return to 90° (and reset `panAngle`), then turn towards the roomier side; otherwise drive forward at 150. |

Both `set_mode()` and `run_avoidance()` declare `global panAngle`. The latter writes `panAngle = 90` after scanning, so the on-screen `Pan-L` / `Pan-R` buttons continue from the servo's real physical position instead of a stale number.

> **Compare with the Arduino lesson**: the Arduino sketch uses a 14-case `switch` with a `lastDir` memory and signed `driveMotors()` speeds. This MicroPython version is deliberately simpler — five state groups, no memory of the last direction, and fixed `left()` / `right()` calls. Both follow the same black-line logic, but the exact behaviour on a sharp corner is not identical.

### 6. Connecting to WiFi and Starting the Server (lines 146–220)

The program first **resets** the station interface if it was left active by a previous run (`disconnect()` → `active(False)` → `active(True)`), then calls `wlan.connect(SSID, PASSWORD)` and waits up to 30 × 0.5 s, printing a dot each time. On success it prints the IP address you need; on failure it prints `WiFi Connection Failed! Running in offline mode.` and carries on — so seeing `Web Server Started!` in the REPL does **not** prove the phone can reach the car.

The server socket is set up in the usual way: `SO_REUSEADDR`, `bind(('', 80))`, `listen(5)`. Port 80 is what a browser uses by default, so you only type the IP address. The key line in this block is:

```python
# 16_ESP32S3_WiFi_Car.py:219
s.setblocking(False)  # Keep accept() non-blocking so the loop can also drive the car
```

### 7. Routes and Command Dispatch (lines 224–293)

Each loop iteration accepts at most **one** connection. `conn.settimeout(0.1)` keeps a slow browser from holding the loop for long, and `except OSError: pass` is the normal "nobody is calling right now" path. The parser takes the second word of the first request line as `path`, then routes it:

| Path | Response | Side effect |
| :--- | :------- | :---------- |
| `/` or `/index.html` | `200 OK`, `text/html; charset=UTF-8` + `INDEX_HTML` | Sends the control page |
| `/cmd?mode=line` (etc.) | `200 OK`, `OK` | `set_mode()` changes `carMode` |
| `/cmd?move=forward` (etc.) | `200 OK`, `OK` | Drives motors or a servo |
| `/distance` | `200 OK`, a number | One ultrasonic reading |

The `move` values map to actions as follows:

| Button | `move=` | Action |
| :----- | :------ | :----- |
| `↑` / `↓` / `←` / `→` | `forward` / `backward` / `left` / `right` | `car.forward/back/left/right(200, 200)` |
| `■` | `stop` | `set_mode("manual")` — stops the motors and re-centres the pan |
| `Pan-L` / `Pan-R` | `servo_plus` / `servo_minus` | `panAngle ± 10`, clamped to 0–180, then `car.Servo_set_angle()` |
| `Open` / `Close` | `claw_open` / `claw_close` | `set_claw_angle(140)` / `set_claw_angle(90)` |

![image-20260920095951063](./media/image-20260920095951063.png)


### 8. The Main Loop: Serving and Driving (lines 222–301)

Everything comes together in `while True`:

1.  **8.1 Serve** — try `s.accept()`, parse and answer one request, close the connection, swallow the "no client" `OSError`.
2.  **8.2 Drive** — call `run_line()`, `run_avoidance()` or `run_follow()` according to `carMode`. In `manual` mode nothing is called, so the last motor command from a button simply stays in effect until you release the button and `stop` arrives.

There is deliberately no `sleep()` at the bottom of the loop: the sensor routines provide their own short `time.sleep_ms()` calls, and the loop must spin fast enough to notice a new button press.

## 4.16.8 Experimental Results

Follow this order — it goes from "nothing can go wrong" to "the car drives itself". **Keep the wheels off the ground** until the last three steps.

1.  **Upload both files**: put `ESP32S3_4WD_Car.py` on the board (in `/lib` or the root directory) and run `16_ESP32S3_WiFi_Car.py`. Check the import succeeds — an `ImportError: no module named 'ESP32S3_4WD_Car'` means the library is in the wrong place.
2.  **Read the REPL**: you should see `Connecting to WiFi: <your SSID>`, a row of dots, then `WiFi Connected Successfully!` and `IP Address: 192.168.1.105`, followed by `Web Server Started! Current Mode: manual`. **Write that IP down.** If you see `WiFi Connection Failed! Running in offline mode.`, fix the credentials first (see 4.16.9).
3.  **Open the page**: connect the phone to the **same 2.4 GHz WiFi**, turn off mobile data, and browse to the IP. You should see a white card titled **ESP32 Smart Car**, `Ultrasonic: 0 cm`, `Status: Manual`, four blue mode buttons, and a 3×3 grid with `Pan-L` / `Pan-R`, `↑↓←→■`, `Open` / `Close` (the last two only do something when the optional gripper is fitted).
4.  **Check the distance**: wave your hand in front of the sensor. The `Ultrasonic` figure updates about twice a second. If it stays at 0, check TRIG / ECHO wiring.
5.  **Manual driving**: press and hold `↑` — both wheels run forward; release — the car stops and the status line shows `Command: stop`. Repeat for `↓ ← →`. If the car goes backwards when you press `↑`, swap the `MOTOR_AIN` / `MOTOR_BIN` definitions (or the two motor wires).
6.  **Servo test**: tap `Pan-L` / `Pan-R` and watch the ultrasonic module swing in 10° steps. **Only if the optional gripper is fitted**: tap `Open` / `Close` and watch the claw move between 140° and 90°. Without the gripper, skip these two buttons — they drive an unused GPIO and produce no visible action (see the note in 4.16.3).
7.  **Line Track**: place the car over a black line and press `Line Track`. The status line reads `Mode: line` and the car starts following the tape. Press `Manual Mode` (or `■`) to regain control.
8.  **Avoidance and Follow**: press `Avoidance`, hold your hand about 10 cm in front — the car stops, scans left and right, then turns towards the free side. Then press `Follow` and move your hand slowly between 30 and 50 cm; the car follows, and backs away if you come closer than 10 cm.


## 4.16.9 Common Errors and Solutions

**Issue: `ImportError: no module named 'ESP32S3_4WD_Car'`**

*   **Cause**: The library was not uploaded, or it sits in a directory MicroPython does not search.
*   **Solution**: Upload `MicroPython_Resource/lib/ESP32S3_4WD_Car.py` to the board's `/lib` directory (the root directory also works). Run `import sys; print(sys.path)` in the REPL to see the search order. The web page is **not** in this library — it is inside the main program — so an old library without `INDEX_HTML` is fine here.

**Issue: The REPL keeps printing dots and cannot connect to WiFi**

*   **Cause**: Wrong SSID or password, weak signal, or a 5 GHz network.
*   **Solution**: Check `SSID` / `PASSWORD` for case and spaces. **ESP32 supports 2.4 GHz only.** Move closer to the router and make sure the antenna is attached. Remember the program still prints `Web Server Started!` after a failed connection — look for the `IP Address:` line to be sure.

**Issue: The mobile browser says "Cannot reach this site" or times out**

*   **Cause**: Phone and board are on different networks, AP isolation is on, or the phone switched to mobile data.
*   **Solution**: Join the same SSID, turn off mobile data, and disable "AP Isolation" in the router. If the REPL says `WiFi Connection Failed!`, this is the same problem as above.

**Issue: The page loads but looks garbled or the buttons are unstyled**

*   **Cause**: The `INDEX_HTML` string was truncated while editing, so its HTML tags no longer pair up.
*   **Solution**: Encoding is declared by the HTTP response header `Content-Type: text/html; charset=UTF-8`, not by a `<meta charset>` tag — the page contains only ASCII, so none is needed. Re-copy the `INDEX_HTML` block from the source file.

**Issue: Pointing a mode button does nothing**

*   **Cause**: Any `stop` command — including the one sent automatically when you release a direction button — calls `set_mode("manual")`. If you pressed a direction button while in `line` / `avoid` / `follow`, the car has already returned to manual mode. Weak batteries are the second most common cause.
*   **Solution**: Press the mode button again and watch the status line; it should read `Mode: line` (or `avoid` / `follow`). If it does but the wheels stay still, measure the battery voltage under load.

**Issue: Line tracking reads nothing — the car just stops**

*   **Cause**: I2C wiring, the PCF8574 address, or a wrong library version.
*   **Solution**: Check that SDA is on **GPIO8** and SCL on **GPIO9** (reversing them is harmless but gives no data) and that VCC / GND reach the board. The library assumes address `0x20`. Note that `Line_get_data()` silently returns all zeros when the I2C read fails, so `0b00000` makes `run_line()` stop the car — a wiring fault looks exactly like "line lost".

**Issue: In Avoidance mode the car drives forward even with no obstacle in range**

*   **Cause**: The sensor returned `0` (no echo), and the `else` branch of `run_avoidance()` treats any non-positive reading as clear space.
*   **Solution**: This is a known behaviour of this program, inherited from the Arduino version. Keep the car propped up during testing, point the sensor at a real surface, and press `Manual Mode` before it reaches an obstacle. If you want a stricter rule, add `if dist == 0: car.stop_motor(); return` at the start of `run_avoidance()`.

**Issue: I pressed `Open` / `Close` and nothing happened — is the program broken?**

*   **Cause**: The mechanical claw is an **optional expansion**. A standard car has only the pan servo, so GPIO11 has nothing connected to it.
*   **Solution**: Nothing is wrong. Leave GPIO11 unconnected and ignore those two buttons, or fit the gripper kit and connect its servo signal wire to GPIO11. All four driving modes and the rest of the web page work without it.

**Issue: The board reboots or the servos jitter when the claw moves**

*   **Cause**: A stalled servo draws a current spike that browns out the supply.
*   **Solution**: Power the servos separately (with a common ground), do not drive the claw against its mechanical stop, and keep `CLAW_OPEN_ANGLE` / `CLAW_CLOSE_ANGLE` within the range your gripper can actually reach.

### 🚨 Common Pitfalls for Beginners

1.  **Forgetting the battery switch**: The program runs and the page opens, but the wheels do not move — the motors need their own power supply.
2.  **Using a stale IP address**: The router may assign a new IP after every restart. Re-read the REPL if the page suddenly stops loading.
3.  **Mobile data interference**: A weak WiFi signal makes phones fall back to 4G/5G; turn mobile data off while testing.
4.  **Uploading only one of the two files**: The main program and the library are a pair. A missing or older library produces either an `ImportError` or subtly different driving behaviour.

## 4.16.10 Safety Tips

*   **Avoid short circuits**: Never let the positive and negative power terminals touch directly; that can burn out the board or the motor driver.
*   **Power supply safety**: Do not exceed 12 V for the motor driver, and never connect high voltages (12 V / 24 V) to GPIO pins — they tolerate 3.3 V only.
*   **Servo safety (only with the optional gripper)**: A stalled claw servo buzzes and draws a large current. If you hear it after pressing `Open` / `Close`, power off and adjust `CLAW_OPEN_ANGLE` / `CLAW_CLOSE_ANGLE` instead of forcing the mechanism.
*   **Autonomous mode safety**: `Line Track`, `Avoidance` and `Follow` drive the car without your hands on the controls. Always test with the wheels off the ground first, and keep hair, cables and fingers away from the wheels and the claw (if fitted).
*   **Network safety**: The server has no password and answers any device on the same WiFi. Use it only on a trusted local network, and replace the example credentials with your own.

Congratulations on completing this lesson! You have built a car that can be driven from a browser **and** drive itself. Keep up the good work — there are many more interesting projects waiting for you!
