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

After uploading the program, watch the gripper go through one full cycle:

1.  **Power-on**: the fingers close to 70° and hold for one second — this is `Claw_Servo_set_angle(CLAW_CLOSE)` taking effect.
2.  **Opening**: the fingers move to 160° in about 1.37 s, one degree at a time.
3.  **Full open**: the gripper pauses for half a second at 160°.
4.  **Closing**: the fingers return to 70° in about 1.37 s.
5.  **Full close**: the gripper pauses for half a second at 70°, then starts the next round.

![A-17](./media/A-17.gif)

**How to judge success**: the fingers open and close smoothly and repeatedly. If they only buzz, or move once and then stop, go through the FAQ below.

##### **2.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# Import the car control class for the ESP32S3 4WD car
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module for delays
import time

STEP_MS = 15               # Delay per degree (ms), smaller is faster
CLAW_OPEN = 160            # Claw fully open
CLAW_CLOSE = 70            # Claw closed

# Create the car object
car = Keyes_ESP32S3_4WD()

# Keep the motors still and the pan servo centred: a floating motor input makes
# the wheels creep, and a floating pan signal picks up noise from the claw PWM
car.Motor_init(40, 41, 38, 21)
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)

# Initialise the claw servo on GPIO11 and start closed
car.Claw_Servo_init(11)
car.Claw_Servo_set_angle(CLAW_CLOSE)
time.sleep(1)

# Repeatedly open and close the claw, one degree at a time
while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):       # 70 -> 160: open
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1):   # 160 -> 70: close
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

##### **2.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l2_e1_flow.svg)

##### **2.3.4 Code Explanation:**

To see how the program works, we break it into the following parts.




The first line borrows the car library for the ESP32S3 4WD car; the second brings in `time` for the delays. `car = Keyes_ESP32S3_4WD()` then creates the object we use to control the hardware.




`STEP_MS` sets how fast the fingers sweep — a smaller value means a faster movement. `CLAW_OPEN` and `CLAW_CLOSE` are the two angles the gripper uses, so they are named once and reused everywhere.




`Motor_init()` takes the four motor pins (two direction, two PWM) and `stop_motor()` holds the wheels still. `Servo_init(42)` / `Servo_set_angle(90)` park the pan servo at the centre. Without these lines the wheels would creep and the mechanical gripper would jitter from a floating signal.




`Claw_Servo_init(11)` attaches the mechanical gripper servo to GPIO11. `Claw_Servo_set_angle(CLAW_CLOSE)` parks the fingers at 70° on power-on, keeping well clear of the 0° dead point where the gears would be under load. The one-second pause lets the servo settle before the loop starts.




`range(70, 161)` walks the angle from 70 up to 160 one degree at a time. Each step writes the angle and waits 15 ms, so the sweep takes roughly 1.37 s — slow enough for a ball to roll into the fingers. Set `STEP_MS` to 0 and the jaws snap open before the ball arrives.




The return sweep is the mirror image: `range(160, 69, -1)` walks down from 160 to 70 with the same write-and-wait rhythm. Closing slowly lets the object settle instead of flicking it away. Gripping force comes from the servo's stall torque, not from a "tighter" angle — writing 65° instead of 70° does not grip harder, it only drives the gears into their limit.




Half a second at full open and another at full close make the movement easy to follow. One full cycle is 1365 + 500 + 1365 + 500 = **3730 ms**, roughly 16 open-close cycles per minute.

This lesson only checks the mechanism. Its real use comes in Lesson 1 (WiFi Car) and Lesson 2 (Soccer Smart Car), where the gripper grabs an object or shoots a ball and then moves on to the next step instead of swinging back and forth.

#### **2.4 Experiment 2: Soccer Smart Car**

##### **2.4.1 Expected Behavior:**

1.  **Check the WiFi settings first.** Set `SSID` and `PASSWORD` at the top of the program to your own router's 2.4 GHz network — otherwise the car cannot join.
2.  **Upload both files** to the board: `18_Soccer_Car.py` and `ESP32S3_4WD_Car_Football.py` (in `lib/`). Open `18_Soccer_Car.py` in Thonny and run it.
3.  **Watch the Shell panel**: it first prints `Connecting to WiFi: <your SSID>`, then a row of dots while connecting.
4.  **Wait for** `WiFi Connected Successfully!` followed by `IP Address: 192.168.1.105` (your number may differ). **Write this address down** — it may change after every restart.
5.  **Connect your phone to the same WiFi network**, open a browser and enter the IP address; the control page will load.
6.  **Test the movement buttons**: press and hold `↑` and the car drives forward; release and it stops. Try `↓`, `←`, `→` the same way, and `■` to stop.
7.  **Test the shot**: place a ball in the clamp, press `Open` to confirm the clamp is open, then press `Close` — the clamp should squeeze the ball and launch it. Press `Open` again to reset for the next shot.

![](./media/PRO18.png)

##### **2.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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
        # Rotate the servo to 160 degrees to open the mechanical claw
        car.Servo_set_angle(160)                       
    # If the received command is "claw_close"
    elif move == "claw_close":
        # Rotate the servo to 70 degrees to close the mechanical claw
        car.Servo_set_angle(70)                     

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

##### **2.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l2_e2_flow.svg)

##### **2.4.4 Code Explanation:**

To understand how the program works, we break it into the following parts.




`network` joins the WiFi, `socket` builds the tiny web server, and `time` provides delays. The last line imports both the car class and the web page from the **soccer-specific library** — this is the one difference from Lesson 1, whose standard library has no `INDEX_HTML`. `car = Keyes_ESP32S3_4WD()` then creates the control object.




Replace `your_SSID` / `your_PASSWORD` with your own 2.4 GHz WiFi credentials before running. `Motor_init()` takes the four motor pins (GPIO40 / 41 / 38 / 21) and `Servo_init(11)` attaches the clamp servo.




`handle_cmd()` is the single entry point for every button. It compares the `move` string and calls the matching library helper — the four directions, `stop`, and `Servo_set_angle(160)` / `Servo_set_angle(70)` for `claw_open` / `claw_close`.

| Button | URL sent | Branch | Action |
| :--- | :--- | :--- | :--- |
| `↑` | `/cmd?move=forward` | `car.forward(200, 200)` | Both wheels forward |
| `↓` | `/cmd?move=backward` | `car.back(200, 200)` | Both wheels reverse |
| `←` | `/cmd?move=left` | `car.left(200, 200)` | Spin left in place |
| `→` | `/cmd?move=right` | `car.right(200, 200)` | Spin right in place |
| `■` | `/cmd?move=stop` | `car.stop_motor()` | Stop the motors |
| `Open` | `/cmd?move=claw_open` | `car.Servo_set_angle(160)` | Clamp opens |
| `Close` | `/cmd?move=claw_close` | `car.Servo_set_angle(70)` | Clamp closes — shoot |




The board joins the router in Station mode and prints a dot every 0.5 s until connected. It then prints `WiFi Connected Successfully!` and the IP address from `wlan.ifconfig()[0]` — **write that address down**, you will type it into the browser. ESP32 only supports 2.4 GHz WiFi.




A TCP socket is bound to port 80 and listens for up to five clients. The `SO_REUSEADDR` option avoids "address already in use" errors when you restart the program.


Inside `while True`, the program calls `s.accept()` and waits for a request. It reads the first line (for example `GET /cmd?move=forward HTTP/1.1`), extracts the path, and routes it:

*   `/` or `/index.html` → send the page (`INDEX_HTML`) with a `text/html; charset=UTF-8` header.
*   `/cmd?...` → pull the `move=` parameter and call `handle_cmd()`, then reply `OK`.
*   `/distance` → return `0` (reserved interface; this car has no ultrasonic sensor).
*   anything else → `404 Not Found`.

Each request is closed in a `finally` block, so a client disconnecting mid-request cannot leak the connection. The `try/except` prints any error to the Thonny Shell and keeps the server running.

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

*   **Cause**: The signal wire is not on GPIO11, or the library file is missing / outdated.
*   **Solution**: Check that the orange / yellow wire goes to GPIO11, and that `ESP32S3_4WD_Car.py` is uploaded alongside the main program. Open the Thonny Shell to see any import error.

(2) The wheels creep or the fingers jitter while the mechanical gripper moves

*   **Cause**: The motor inputs or pan servo signal were left floating.
*   **Solution**: Keep the `Motor_init()` / `stop_motor()` and `Servo_init(42)` / `Servo_set_angle(90)` lines at the top — they give those signals fixed levels.

(3) The fingers open so wide that they cannot hold anything

*   **Cause**: 160° is the widest open position of the linkage; for a small object the jaws close too late.
*   **Solution**: Reduce `CLAW_OPEN` from 160 to about 150 — a smaller opening often grips more securely. Do not push `CLAW_CLOSE` below 65°, where the servo strains and heats up.

(4) The jaws snap shut with a "pop" and the ball flies away

*   **Cause**: The degree-by-degree sweep was replaced by a direct `write`, or `STEP_MS` was set to 0.
*   **Solution**: Keep the `for` loop and a non-zero `STEP_MS`. The 1.37 s interval is what gives the ball time to roll into the fingers.

(5) The fingers buzz at a certain angle

*   **Cause**: The servo is stalled against a mechanical limit.
*   **Solution**: Cut the power, move the fingers by hand to find the free travel, then pull 70° or 160° back a few degrees in the code.

##### **2.7.2 Experiment: Soccer Smart Car**

(1) Thonny shows `ImportError: no module named ESP32S3_4WD_Car_Football`

*   **Cause**: The soccer-specific library is missing from the board.
*   **Solution**: Upload `ESP32S3_4WD_Car_Football.py` into the `lib/` folder on the board. Do not use the standard Lesson 1 library — it does not contain `INDEX_HTML`.

(2) The Shell keeps printing dots and never connects

*   **Cause**: Wrong WiFi name or password, or a weak signal.
*   **Solution**: Check `SSID` and `PASSWORD` for correct spelling and case. **ESP32 only supports 2.4 GHz WiFi — a 5 GHz network will not work.

(3) The browser says "Cannot reach this site"

*   **Cause**: The phone and the car are on different networks, mobile data is on, or the router has AP isolation enabled.
*   **Solution**: Make sure both devices join the same SSID, turn off mobile data, disable "AP Isolation" in the router, and confirm the IP address is the one currently printed in the Thonny Shell.

(4) Pressing `Close` does not launch the ball

*   **Cause**: The servo cannot reach 70°, the ball is the wrong size, or the linkage is obstructed.
*   **Solution**: Press `Open` first and check the clamp opens fully. Use a ball that fits the clamp, make sure nothing blocks the linkage, and verify the servo horn is not slipping on its shaft.

(5) The `ultrasonic: 0 cm` readout stays at zero

*   **Cause**: This project has no ultrasonic module; the `/distance` route returns a fixed `0`.
*   **Solution**: This is expected — ignore the readout. Use `Open` / `Close` for the clamp and the four arrows for driving.

(6) The Shell prints `Error: [Errno 98] EADDRINUSE`

*   **Cause**: A previous run still holds port 80, or the board was not fully reset.
*   **Solution**: Stop and re-run the program in Thonny, or reset the board. The `SO_REUSEADDR` option normally prevents this, but a hard reboot is the quickest fix.

