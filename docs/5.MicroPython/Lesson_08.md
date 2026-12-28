### Lesson 8: Gripper & Soccer Car

#### **8.1 Introduction:**

![Gripper and soccer car](./media/lesson_08.jpg)


*Note: the 8×16 LED matrix shown lit in the photo is fitted on the car, but this lesson's code does not drive it — the image is illustrative only.*
The car has a second servo on the front: the mechanical gripper. Lesson 9 will show it from a web page; here you drive it directly — open, close, grab, and shoot. The second experiment mounts a 3D-printed soccer ball and turns the car into a simple soccer robot that pushes the ball into a goal.

#### **8.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Mechanical Gripper ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps32.png) |
| Gripper Servo ×1 | Geared Motor with wheel ×4 | Battery box ×1 |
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

```python
# Import the car control class for the ESP32S3 4WD car
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module for delays
import time

STEP_MS = 15               # Delay per degree (ms), smaller is faster
CLAW_OPEN = 110            # Gripper fully open
CLAW_CLOSE = 60            # Gripper closed

# Create the car object
car = Keyes_ESP32S3_4WD()

# Keep the motors still and the pan servo centred: a floating motor input makes
# the wheels creep, and a floating pan signal picks up noise from the gripper PWM
car.Motor_init(40, 41, 38, 21)
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)

# Initialise the gripper servo on GPIO11 and start closed
car.Claw_Servo_init(11)
car.Claw_Servo_set_angle(CLAW_CLOSE)
time.sleep(1)

# Repeatedly open and close the gripper, one degree at a time
while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):       # 60 -> 110: open
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1):   # 110 -> 60: close
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

##### **8.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l8_e1_flow.svg)

##### **8.3.4 Code Explanation:**

- **Setup**: the car library and `time` provide hardware control and delays. `Motor_init()` holds the wheels still; `Servo_init(42)` parks the pan servo at centre; `Claw_Servo_init(11)` attaches the gripper servo.
- **Power-on park**: `Claw_Servo_set_angle(CLAW_CLOSE)` closes the fingers at 60°, clear of the 0° dead point. A one-second pause lets the servo settle.
- **One-degree sweep**: `range(60, 111)` walks 60→110 a degree at a time with `STEP_MS` (15 ms) between writes — about 0.75 s per sweep. The slow return lets the object settle; gripping force comes from stall torque, not a smaller angle.

The gripper mechanism is reused in the soccer car experiment of this lesson and in Lesson 9 (WiFi Car) to grab or shoot, not just swing back and forth.

#### **8.4 Experiment 2: Soccer Smart Car**

##### **8.4.1 Expected Behavior:**

Set `SSID` and `PASSWORD` at the top to your own **2.4 GHz** WiFi credentials, upload the soccer-specific library (it contains `INDEX_HTML`), then run the program. Open Thonny's REPL: dots print while it connects, then `WiFi Connected Successfully!` and an `IP address:` — write the IP down.

On a phone on the **same WiFi**, open a browser and enter that IP. The movement buttons (`↑`/`↓`/`←`/`→`/`■`) drive forward, backward, left, right and stop. Then place a ball in the gripper: press `Open`, then `Close` to squeeze and launch it, and `Open` again to reload.

![Soccer smart car demo](./media/8-2.gif)

![](./media/PRO18.png)

##### **8.4.2 Test Code:**

```python
# ==================== Import Modules ====================
# Import network module to connect to WiFi
import network          
# Import socket module to create an HTTP server (i.e., a micro-website)
import socket           
# Import time module to pause the program (delay)
import time             
# Import the car control class and the INDEX_HTML web page from our soccer-specific library
from ESP32S3_4WD_Car_Football import Keyes_ESP32S3_4WD, INDEX_HTML

# Create a "car" object, equivalent to naming the car "car", so you can control it using car later
car = Keyes_ESP32S3_4WD()

# ==================== WiFi Configuration ====================
# Please modify "your_SSID" to your WiFi name (be sure to keep the English double quotes)
SSID = "your_SSID"
# Please modify "your_PASSWORD" to your WiFi password (be sure to keep the English double quotes)
PASSWORD = "your_PASSWORD"

# ==================== Motor Pin Definitions ====================
# Define the interface number connected to the left wheel direction control as 40
MOTOR_AIN = 40          
# Define the interface number connected to the left wheel speed control as 41
MOTOR_AEN = 41          
# Define the interface number connected to the right wheel direction control as 38
MOTOR_BIN = 38          
# Define the interface number connected to the right wheel speed control as 21
MOTOR_BEN = 21          

# Tell the car the 4 interface numbers defined above and initialize the motors
car.Motor_init(MOTOR_AIN,MOTOR_AEN,MOTOR_BIN,MOTOR_BEN)

# Speed parameter: Set the base driving speed of the car, range is 0 to 255, set to 220 here
BASE_SPEED = 220           

# ==================== Servo Pin and Status ====================
# Define the interface number connected to the servo signal line as 11
SERVO_PIN = 11          

# Tell the car the servo interface number and initialize the servo
car.Servo_init(SERVO_PIN)

# ==================== Command Processing Function ====================
# Define a "handle command" function to execute corresponding actions based on the received move parameter
def handle_cmd(move):
    """Execute corresponding actions based on the move parameter"""
    # If the received command is "forward"
    if move == "forward":
        # Make the car move forward at a speed of 200
        car.forward(200, 200)
    # If the received command is "backward"
    elif move == "backward":
        # Make the car move backward at a speed of 200
        car.back(200, 200)
    # If the received command is "left"
    elif move == "left":
        # Make the car turn left at a speed of 200
        car.left(200, 200)
    # If the received command is "right"
    elif move == "right":
        # Make the car turn right at a speed of 200
        car.right(200, 200)
    # If the received command is "stop"
    elif move == "stop":
        # Stop the car motors from rotating
        car.stop_motor()                                       
    # If the received command is "claw_open"
    elif move == "claw_open":
        # Rotate the servo to 110 degrees to open the mechanical gripper
        car.Servo_set_angle(110)                       
    # If the received command is "claw_close"
    elif move == "claw_close":
        # Rotate the servo to 60 degrees to close the mechanical gripper
        car.Servo_set_angle(60)                     

# ==================== Connect to WiFi ====================
# Create a WiFi Station (STA) interface, meaning the development board acts as a device to connect to a router
wlan = network.WLAN(network.STA_IF)              
# Activate this WiFi interface to make it work
wlan.active(True)                                
# Print prompt text on the screen to tell the user which WiFi is being connected to
print("Connecting to WiFi:", SSID)
# Connect to WiFi using the name and password defined earlier
wlan.connect(SSID, PASSWORD)                     
# Loop and wait as long as it is not successfully connected
while not wlan.isconnected():                    
    # Pause for 0.5 seconds each time to prevent the program from freezing due to running too fast
    time.sleep(0.5)
    # Print a dot on the screen indicating that it is trying hard to connect
    print(".", end="")

# New line, so subsequent text displays on the next line
print()
# Print successful connection prompt
print("WiFi Connected Successfully!")
# Print the IP address acquired by the development board (i.e., its house number in the network)
print("IP Address:", wlan.ifconfig()[0])

# ==================== Start HTTP Server ====================
# Create a network socket (equivalent to establishing a communication channel) using IPv4 and TCP protocols
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
# Set socket options to allow address reuse, preventing errors when restarting the program
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
# Bind the socket to port 80 (80 is the default port number for web pages)
s.bind(('', 80))                                 
# Start listening, allowing a maximum of 5 devices to connect simultaneously
s.listen(5)                                      
# Print prompt to tell the user that the web server is ready
print("Web Server Started!")

# ==================== Main Loop ====================
# This is an infinite loop that keeps the server running and continuously waits for requests sent by mobile phones
while True:
    try:
        # Wait for a mobile phone connection. Once connected, get the connection object conn and the phone address addr
        conn, addr = s.accept()                              
        # Read data sent by the phone from the connection (up to 1024 bytes) and convert it to text
        request = conn.recv(1024).decode('utf-8')            

        # Parse the first line of the request, e.g.: GET /cmd?move=forward HTTP/1.1
        first_line = request.split('\r\n')[0]
        # Split the first line by spaces into several parts
        parts = first_line.split(' ')
        # Extract the requested path (e.g., "/" or "/cmd?move=forward")
        path = parts[1] if len(parts) >= 2 else "/"

        # Routing judgment: If the requested path is the root path (homepage)
        if path == "/" or path == "/index.html":
            # Assemble an HTTP response containing webpage content (INDEX_HTML)
            response = ('HTTP/1.1 200 OK\r\n'
                        'Content-Type: text/html; charset=UTF-8\r\n'
                        'Connection: close\r\n\r\n' + INDEX_HTML)
            # Encode the response and send it to the phone
            conn.send(response.encode('utf-8'))

        # Routing judgment: If the requested path is the control command path (starting with /cmd)
        elif path.startswith("/cmd"):
            # Initialize an empty move variable to store the action command
            move = ""
            # If the path contains a question mark (indicating parameters are included)
            if "?" in path:
                # Extract the parameter part after the question mark
                query = path.split("?", 1)[1]
                # Split parameters by the & symbol and check them one by one
                for param in query.split("&"):
                    # If the parameter starts with "move="
                    if param.startswith("move="):
                        # Extract the specific action after "move=" (e.g., forward)
                        move = param.split("=", 1)[1]
            # Call the function defined earlier to execute the extracted action
            handle_cmd(move)
            # Assemble a successful text response telling the phone that the command has been executed
            response = ('HTTP/1.1 200 OK\r\n'
                        'Content-Type: text/plain\r\n'
                        'Connection: close\r\n\r\nOK')
            # Send the response to the phone
            conn.send(response.encode('utf-8'))

        # Routing judgment: If the requested path is the ranging path (/distance)
        elif path == "/distance":
            # Call the ultrasonic module to measure distance and store the result in the dist variable
            dist = 0
            # Assemble a text response containing distance data
            response = ('HTTP/1.1 200 OK\r\n'
                        'Content-Type: text/plain\r\n'
                        'Connection: close\r\n\r\n' + str(dist))
            # Send the response to the phone
            conn.send(response.encode('utf-8'))

        # Routing judgment: If any other unrecognized path is requested
        else:
            # Assemble a 404 Not Found error response
            response = ('HTTP/1.1 404 Not Found\r\n'
                        'Content-Type: text/plain\r\n'
                        'Connection: close\r\n\r\nNot Found')
            # Send the error response to the phone
            conn.send(response.encode('utf-8'))

    # Catch any errors that occur during the execution above
    except Exception as e:
        # Print the error message on the screen for easy troubleshooting
        print("Error:", e)
    # Execute this step finally, regardless of success or failure
    finally:
        # Close this connection, release resources, and get ready for the next connection
        conn.close()
```

##### **8.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l8_e2_flow.svg)

##### **8.4.4 Code Explanation:**

- **Libraries**: `network` joins WiFi, `socket` builds the web server, and the soccer-specific car library supplies both the control class and the page HTML (`INDEX_HTML`) — the difference from Lesson 9's standard library.
- **Command handling**: `handle_cmd()` reads the `move` string from `/cmd?move=...` and calls the matching helper — four directions, `stop`, and `Servo_set_angle(110)` / `(60)` for `Open` / `Close`.
- **Web server**: a TCP socket binds port 80 and handles one request per loop; `/` serves the page, `/cmd` runs a command, `/distance` returns `0` (this sketch does not read the ultrasonic sensor fitted on the car). Each request closes in `finally`.
- **Shooting**: the gripper parks at 110° on power-on; `Close` writes 60° to launch the ball.

#### **8.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Gripper servo | GPIO11; closed 60°, open 110° |
| Servo signal | 50 Hz, pulse 500–2500 µs |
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

(1) The fingers do not move, or only buzz: the signal is not on GPIO11, or a timer conflict. Check the wire on GPIO11; the library's `Claw_Servo_init(11)` must run before the loop.

(2) The jaws snap shut and flick the ball away: `STEP_MS` was set to 0. Keep the 15 ms delay — the 0.75 s sweep gives the ball time to roll in.

(3) The fingers buzz at one angle: the servo is stalled against a mechanical limit. Power off, find the free travel by hand, and pull 60° or 110° back a few degrees.

For `ImportError` on the car library, see Section 5.4.

##### **8.7.2 Experiment: Soccer Smart Car**

(4) The REPL prints dots forever: wrong `SSID`/`PASSWORD`, or a 5 GHz network. Check spelling and case; ESP32 only supports **2.4 GHz**. If the browser still cannot open the IP, check that the phone is on the same network and AP isolation is off (see Section 5.5).

(5) The browser says "Cannot reach this site": phone and car are on different networks, mobile data is on, or the router has AP isolation enabled. Join the same SSID, turn off mobile data, and disable AP isolation.

(6) Pressing `Close` does not launch the ball: the gripper does not open fully, the ball is the wrong size, or the linkage is blocked. Press `Open` first, use a fitting ball, and check the servo horn.

(7) The `+`/`-` buttons and the `ultrasonic: 0 cm` readout do nothing: expected — the car has the ultrasonic sensor fitted, but this program does not read it and `/distance` returns a fixed `0`. Use `Open`/`Close` and the four arrows.
