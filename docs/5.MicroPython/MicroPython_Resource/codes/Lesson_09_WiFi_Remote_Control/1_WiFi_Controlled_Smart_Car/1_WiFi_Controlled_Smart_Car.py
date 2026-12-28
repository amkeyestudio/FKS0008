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