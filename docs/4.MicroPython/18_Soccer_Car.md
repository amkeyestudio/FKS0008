# 4.18 Soccer Smart Car

## 4.18.1 Lesson Introduction

![asfas4fdas1f564](./media/asfas4fdas1f564.jpg)

This project turns the 4WD car into an intelligent soccer player with a goal-shooting function. By fitting the car's soccer-clamp expansion kit with a special launching component, a single servo stroke squeezes the ball against the linkage; the energy stored in the compressed mechanism is released instantly and the ball is fired forward — a compact simulation of scoring a goal.

Unlike the line-tracking and infrared projects before it, this car is driven entirely from a **phone browser**. The ESP32S3 hosts a small website on the local network; you open it with a phone or computer, steer the car around the field in real time, and press the shoot button at the right moment. The project brings together several core embedded techniques — motor driving, servo control, WiFi communication and Web front-end interaction — making it an excellent practical build for learning robot control and IoT applications.

## 4.18.2 Lesson Objectives

After completing this lesson, you will be able to:

*   **Assemble the Launching Mechanism**: Fit the soccer clamp to the front of the car and understand how compressing the ball stores the energy used for the shot.
*   **Control the Servo from a Web Button**: Map the `Open` / `Close` buttons to servo angles 160° / 70°, so one press squeezes the ball and triggers the launch.
*   **Drive the Car Remotely**: Use the on-screen directional buttons to move forward, backward, left and right from a phone browser.
*   **Build a Web Server in MicroPython**: Learn how a `socket` serves an HTML page and how a URL such as `/cmd?move=forward` carries a command from the browser to the car.
*   **Find the Car on the Network**: Read the Thonny Shell to obtain the assigned IP address and use it to reach the control page.

## 4.18.3 Lesson Equipment

Before starting assembly and programming, make sure you have prepared the following hardware and materials:

| Component Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Smart Car | ESP32S3 4WD Smart Car | 1 | Core control platform, comes with the ESP32-S3 main control board |
| Soccer Clamp | 4WD Smart Car Soccer Clamp | 1 | Launches soccer balls or grips objects; includes the servo and linkage |
| Soccer Ball | Mini Soccer Ball | 1 | Included in the soccer clamp expansion kit; size must fit the clamp opening |

## 4.18.4 Lesson Principles

### 1. WiFi Connection: Giving the Car an Address

The ESP32S3 has a built-in WiFi chip. Once it is told your router's name (SSID) and password, it asks the router to join the network, and the router answers with an **IP address** — a unique "house number" such as `192.168.1.105`. Any other device on the same WiFi network (your phone, for example) can then find the car by typing that address into a browser. Because MicroPython has no Serial Monitor, you read the IP address in the **Shell panel of Thonny**; the number is assigned by the router and may change each time the car restarts.

### 2. HTTP and the Web Server: The Page Is the Remote

The car runs a tiny **Web server** on port 80, built with MicroPython's `socket` module. When your browser requests the root path `/`, the ESP32 replies with an HTML page — the button panel, stored as `INDEX_HTML` in the soccer-specific library. When you press a button, the page sends a request such as `/cmd?move=forward`; the program reads the `move` parameter and runs the matching action. Because HTTP is the universal language of the web, any phone, tablet or computer can act as the remote control without installing an app.

### 3. Differential Steering: Two Wheels, No Steering Gear

The two driven wheels have no steering gear. The car turns by making the two wheels travel at different speeds:

*   **Both wheels forward at the same speed** → straight line.
*   **Left wheel reversed, right wheel forward** → the car spins left around its own centre.
*   **Left wheel forward, right wheel reversed** → the car spins right around its own centre.

Each direction button therefore maps to one pair of speed values; the library's `forward()` / `back()` / `left()` / `right()` helpers set the direction pins and the PWM duty cycle (0–255).

### 4. Servo Launch: Storing Energy in the Clamp

The soccer clamp is driven by a single servo on GPIO11. At 160° the clamp is open and ready to hold a ball; at 70° it closes hard, squeezing the ball against the elastic linkage. The ball is ejected by the energy released from that compressed structure — the servo does not need to spin fast, it only needs to close. This is why the `Close` button is the "shoot" button, and why the servo must be allowed to reach its mechanical limit for the shot to work.

## 4.18.5 Wiring Instructions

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

> **Note**: The webpage shows an `ultrasonic: 0 cm` readout, but this project has no ultrasonic module. The `/distance` route simply returns `0`, so the figure stays at zero — this is expected and can be ignored.

## 4.18.6 Example Program

The program connects to WiFi, starts a Web server and serves the control page. The four direction buttons drive the wheels, `Open` / `Close` operate the soccer clamp, and `■` stops the motors.

> **Important**: This program needs **two files** on the board: `18_Soccer_Car.py` (below) and the soccer-specific library `ESP32S3_4WD_Car_Football.py` in the `lib/` folder. The web page `INDEX_HTML` lives inside that library — do **not** use the standard Lesson 16 library here, it does not contain `INDEX_HTML`.

```python
# ==================== Import Modules ====================
# Import network module to connect to Wi-Fi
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
# Please modify "your_SSID" to your Wi-Fi name (be sure to keep the English double quotes)
SSID = "your_SSID"
# Please modify "your_PASSWORD" to your Wi-Fi password (be sure to keep the English double quotes)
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
# Create a Wi-Fi Station (STA) interface, meaning the development board acts as a device to connect to a router
wlan = network.WLAN(network.STA_IF)              
# Activate this Wi-Fi interface to make it work
wlan.active(True)                                
# Print prompt text on the screen to tell the user which WiFi is being connected to
print("Connecting to WiFi:", SSID)
# Connect to Wi-Fi using the name and password defined earlier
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

## 4.18.7 Code Explanation

To understand how the program works, we break it into the following parts.

### 1. Imports and the Car Object

```python
import network
import socket
import time
from ESP32S3_4WD_Car_Football import Keyes_ESP32S3_4WD, INDEX_HTML
```

`network` joins the WiFi, `socket` builds the tiny web server, and `time` provides delays. The last line imports both the car class and the web page from the **soccer-specific library** — this is the one difference from Lesson 16, whose standard library has no `INDEX_HTML`. `car = Keyes_ESP32S3_4WD()` then creates the control object.

### 2. WiFi and Motor Setup

```python
SSID = "your_SSID"
PASSWORD = "your_PASSWORD"
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)
car.Servo_init(SERVO_PIN)
```

Replace `your_SSID` / `your_PASSWORD` with your own 2.4 GHz WiFi credentials before running. `Motor_init()` takes the four motor pins (GPIO40 / 41 / 38 / 21) and `Servo_init(11)` attaches the clamp servo.

### 3. Motion Commands

```python
def handle_cmd(move):
    if move == "forward":
        car.forward(200, 200)
    elif move == "backward":
        car.back(200, 200)
    ...
```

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

### 4. Connecting to WiFi

```python
wlan = network.WLAN(network.STA_IF)
wlan.active(True)
wlan.connect(SSID, PASSWORD)
while not wlan.isconnected():
    time.sleep(0.5)
    print(".", end="")
```

The board joins the router in Station mode and prints a dot every 0.5 s until connected. It then prints `WiFi Connected Successfully!` and the IP address from `wlan.ifconfig()[0]` — **write that address down**, you will type it into the browser. ESP32 only supports 2.4 GHz WiFi.

### 5. The Web Server

```python
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(('', 80))
s.listen(5)
```

A TCP socket is bound to port 80 and listens for up to five clients. The `SO_REUSEADDR` option avoids "address already in use" errors when you restart the program.

### 6. Routing and the Main Loop

Inside `while True`, the program calls `s.accept()` and waits for a request. It reads the first line (for example `GET /cmd?move=forward HTTP/1.1`), extracts the path, and routes it:

*   `/` or `/index.html` → send the page (`INDEX_HTML`) with a `text/html; charset=UTF-8` header.
*   `/cmd?...` → pull the `move=` parameter and call `handle_cmd()`, then reply `OK`.
*   `/distance` → return `0` (reserved interface; this car has no ultrasonic sensor).
*   anything else → `404 Not Found`.

Each request is closed in a `finally` block, so a client disconnecting mid-request cannot leak the connection. The `try/except` prints any error to the Thonny Shell and keeps the server running.

## 4.18.8 Experimental Results

1.  **Check the WiFi settings first.** Set `SSID` and `PASSWORD` at the top of the program to your own router's 2.4 GHz network — otherwise the car cannot join.
2.  **Upload both files** to the board: `18_Soccer_Car.py` and `ESP32S3_4WD_Car_Football.py` (in `lib/`). Open `18_Soccer_Car.py` in Thonny and run it.
3.  **Watch the Shell panel**: it first prints `Connecting to WiFi: <your SSID>`, then a row of dots while connecting.
4.  **Wait for** `WiFi Connected Successfully!` followed by `IP Address: 192.168.1.105` (your number may differ). **Write this address down** — it may change after every restart.
5.  **Connect your phone to the same WiFi network**, open a browser and enter the IP address; the control page will load.
6.  **Test the movement buttons**: press and hold `↑` and the car drives forward; release and it stops. Try `↓`, `←`, `→` the same way, and `■` to stop.
7.  **Test the shot**: place a ball in the clamp, press `Open` to confirm the clamp is open, then press `Close` — the clamp should squeeze the ball and launch it. Press `Open` again to reset for the next shot.

![](./media/PRO18.png)

## 4.18.9 FAQ

**Issue: Thonny shows `ImportError: no module named ESP32S3_4WD_Car_Football`**

*   **Cause**: The soccer-specific library is missing from the board.
*   **Solution**: Upload `ESP32S3_4WD_Car_Football.py` into the `lib/` folder on the board. Do not use the standard Lesson 16 library — it does not contain `INDEX_HTML`.

**Issue: The Shell keeps printing dots and never connects**

*   **Cause**: Wrong WiFi name or password, or a weak signal.
*   **Solution**: Check `SSID` and `PASSWORD` for correct spelling and case. **ESP32 only supports 2.4 GHz WiFi — a 5 GHz network will not work.**

**Issue: The browser says "Cannot reach this site"**

*   **Cause**: The phone and the car are on different networks, mobile data is on, or the router has AP isolation enabled.
*   **Solution**: Make sure both devices join the same SSID, turn off mobile data, disable "AP Isolation" in the router, and confirm the IP address is the one currently printed in the Thonny Shell.

**Issue: Pressing `Close` does not launch the ball**

*   **Cause**: The servo cannot reach 70°, the ball is the wrong size, or the linkage is obstructed.
*   **Solution**: Press `Open` first and check the clamp opens fully. Use a ball that fits the clamp, make sure nothing blocks the linkage, and verify the servo horn is not slipping on its shaft.

**Issue: The `ultrasonic: 0 cm` readout stays at zero**

*   **Cause**: This project has no ultrasonic module; the `/distance` route returns a fixed `0`.
*   **Solution**: This is expected — ignore the readout. Use `Open` / `Close` for the clamp and the four arrows for driving.

**Issue: The Shell prints `Error: [Errno 98] EADDRINUSE`**

*   **Cause**: A previous run still holds port 80, or the board was not fully reset.
*   **Solution**: Stop and re-run the program in Thonny, or reset the board. The `SO_REUSEADDR` option normally prevents this, but a hard reboot is the quickest fix.

## 4.18.10 Safety Tips

*   **Avoid Short Circuits**: Be careful when wiring. Never let the positive and negative power terminals touch, or the board and motor driver may be damaged.
*   **Power Supply Safety**: Do not exceed 12 V on the motor driver, and never connect high voltages to the GPIO pins.
*   **Battery Safety**: If you use 18650 cells, make sure they have a protection board, and remove them when the car is stored for a long time.
*   **Servo Safety**: A blocked clamp makes the servo stall and buzz. If you hear a continuous buzz after pressing `Open` or `Close`, switch off and clear the obstruction rather than forcing the mechanism.
*   **Launch Safety**: Always point the car away from people, pets and fragile objects before pressing `Close`. Test the shot with the car held steady and the wheels off the ground first.
