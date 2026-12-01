# Extension

Note: The Video Smart Car project (Project 4 in the Arduino extended tutorial) is Arduino-only, because the TinyVision video program is written in C/C++. The other three extended projects - Color Sorting, Vision Line-Following, and Soccer - are available in both Arduino and MicroPython versions.

## Installation Diagram

![FKS0008_44](./media/FKS0008_44-1790642501780-1.png)

![4ae992e1debe12b5aef52fc67dbb6f15](./media/4ae992e1debe12b5aef52fc67dbb6f15-1790642501781-2.jpg)

## 1. Color Sorting Car

![afd4g56df1](./media/afd4g56df1.jpg)

### 1.1 Introduction

This project aims to build an intelligent color sorting smart car by leveraging the powerful color recognition features of the TinyVision module, combined with the football gripper mechanical structure of the car. The system can capture and recognize specific color targets within its field of view in real time, autonomously plan its movement trajectory based on the recognition results, and precisely deliver items of different colors to designated locations: red items are sorted to the left area, and yellow items to the right area.

---

### 1.2 Required Items

Before starting the experiment, please check and prepare the following hardware components. Reasonable selection is the basis for a successful project.

| Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :--- | :--- |
| Smart Car | ESP32S3 4WD Smart Car | 1 | Includes chassis, motors, battery, and main control board |
| TinyVision | AI Vision Module | 1 | The color recognition model needs to be pre-configured in the TinyVision PC software |
| Football Gripper | 4WD Car Football Gripper | 1 | Can be used to launch footballs or grip objects; must be installed at the front of the car |
| LEGO (Self-provided) | 5x7 LEGO pieces | 1 | Used to build barriers or signs for the sorting target area |
| Red & Yellow Objects (Self-provided) | Any material | 1 | Used for AI vision color recognition; dimensions must ensure the car gripper can securely hold them |

---

### 1.3 Code Explanation

```python
from machine import Pin
import time
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
from aicam import AiCam  # Assuming the AiCam class above is saved in aicam.py

# Initialize AiCam, camera connected to GPIO17 (TX) and GPIO16 (RX), baud rate 9600
cam = AiCam()
cam.begin(tx=17, rx=18, baud=9600)

# Set to color recognition mode (you can also change it to FACE / QR / CARD / LINE)
cam.setMode(AiCam.COLOR)

print("AiCam started, waiting for data...")

car = Keyes_ESP32S3_4WD()
# Define motor control pins (pins are the metal interfaces on the development board used to output electrical signals)
MOTOR_AIN = 40  # Define direction control pin for channel A (left wheel) as 40, which determines whether the left wheel rotates forward or backward
MOTOR_AEN = 41  # Define speed control pin for channel A (left wheel) as 41, which determines how fast the left wheel rotates
MOTOR_BIN = 38  # Define direction control pin for channel B (right wheel) as 38, which determines whether the right wheel rotates forward or backward
MOTOR_BEN = 21  # Define speed control pin for channel B (right wheel) as 21, which determines how fast the right wheel rotates

# Tell the car that the motors are connected to the previously defined pins 40, 41, 38, and 21, and initialize (start) the motors
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)
# Define speed parameters (value range is 0 to 255, 255 is the fastest, 0 is stopped)
BASE_SPEED = 220  # Set the base straight-line speed to 220, which is relatively fast without losing control

# In the initial state, stop all motors to prevent the car from running around randomly when powered on
car.stop_motor()

# Assign a "house number" (pin number) to the servo signal line; here we choose pin 11
SERVO_PIN = 11   
# Tell the magic box: "Please initialize (prepare) pin 11, we are going to start controlling the servo!"
car.Servo_init(SERVO_PIN)

# Issue the first command: make the servo turn to 140 degrees first (gripper closed)
car.Servo_set_angle(140)

while True:
    # Continuously read and parse serial data

    cam.flush()
    time.sleep(0.1)
    cam.readData()
    colorVal = cam.color()
    if colorVal == "RED" or colorVal == "YELLOW" :
        car.Servo_set_angle(90)
        time.sleep(0.3)
        print(colorVal)
        if colorVal == "RED":
            car.left(BASE_SPEED, BASE_SPEED)
        else :
            car.right(BASE_SPEED, BASE_SPEED)   
        time.sleep(0.3)
        car.forward(BASE_SPEED, BASE_SPEED)
        time.sleep(0.3)
        car.stop_motor()
        time.sleep(0.3)
        car.Servo_set_angle(140)
        time.sleep(0.2)
        car.back(BASE_SPEED, BASE_SPEED)
        time.sleep(0.3)
        if colorVal == "RED":
            car.right(BASE_SPEED, BASE_SPEED)
        else :
            car.left(BASE_SPEED, BASE_SPEED)
        time.sleep(0.3)
        car.stop_motor()
    else :
        car.stop_motor()


```

---

### 1.4 Experimental Verification

1. **Power-on Initialization**: After the car is powered on, the servo turns to 140 degrees, and the football gripper fully opens. The car remains stationary in place, and the TinyVision module camera indicator lights up.
2. **Recognizing Red Objects**: When a red object is placed directly in front of the camera, the car's football gripper quickly closes (90 degrees) to clamp the object; the car then rotates in place to the left by about 90 degrees; next, it drives straight forward for a certain distance; upon reaching the designated location, it stops, and the football gripper opens to release the object; afterwards, the car reverses back to near the origin, rotates 90 degrees to the right to realign the car body, and finally stops and waits.
3. **Recognizing Yellow Objects**: The action flow is identical to that of the red object, but the turning direction is reversed (turns right first, then turns left to realign after releasing).
4. **No Target or Wrong Color**: The car remains stationary, and the football gripper stays open.



## 2. Vision Line-Following Car

![a4fgd5fg5ds1g](./media/a4fgd5fg5ds1g.jpg)

### 2.1 Introduction

The vision line-following smart car is a classic application project combining artificial intelligence and robotics technology.

In this project, the **TinyVision module** acts as the "eyes" of the car, responsible for capturing track images in real time and performing AI vision algorithm processing to extract the center offset and angle information of the line; the **ESP32S3 main control board** acts as the "brain" and "nervous center" of the car. After receiving data from the vision module, it calculates the target rotational speeds of the left and right wheels through motion control algorithms, thereby driving the **4WD smart car** to achieve smooth and precise automatic line-following.

### 2.2 Required Items

Before starting the experiment, please ensure you have prepared the following hardware items:

| Name | Specification/Model | Quantity | Remarks |
| :--- | :--- | :---: | :--- |
| Car | ESP32S3 4WD Car | 1 | Includes chassis, 4 DC geared motors, ESP32S3 control board, and motor driver module |
| TinyVision | AI Vision Module | 1 | Built-in AI computing power, supports multiple vision algorithms, communicates with the main control via UART |
| Car Track | Included in the ESP32S3 4WD Car Kit | 1 | Usually a black line on a white background or a white line on a black background, used to provide a line-following trajectory |

### 2.3 Code Explanation

```python
from machine import Pin
import time
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
from aicam import AiCam  # Assuming the AiCam class above is saved in aicam.py

# Initialize AiCam, camera connected to GPIO17 (TX) and GPIO16 (RX), baud rate 9600
cam = AiCam()
cam.begin(tx=17, rx=18, baud=9600)

# Set to line detection mode (you can also change it to FACE / QR / CARD / LINE)
cam.setMode(AiCam.LINE)

print("AiCam started, waiting for data...")

car = Keyes_ESP32S3_4WD()
# Define the pins for motor control (pins are the metal interfaces on the development board used to output electrical signals)
MOTOR_AIN = 40  # Define A-channel (left wheel) direction control pin as 40, which determines whether the left wheel rotates forward or backward
MOTOR_AEN = 41  # Define A-channel (left wheel) speed control pin as 41, which determines how fast the left wheel rotates
MOTOR_BIN = 38  # Define B-channel (right wheel) direction control pin as 38, which determines whether the right wheel rotates forward or backward
MOTOR_BEN = 21  # Define B-channel (right wheel) speed control pin as 21, which determines how fast the right wheel rotates

# Tell the car that the motors are connected to the 40, 41, 38, and 21 pins defined above, and initialize (start) the motors
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)
# Define speed parameters (value range is 0 to 255, 255 is the fastest, 0 is stop)
BASE_SPEED = 220  # Set the base forward speed to 220, which is relatively fast yet controllable

# Stop all motors initially to prevent the car from running around as soon as it is powered on
car.stop_motor()

while True:
    # Continuously read and parse serial data
    cam.readData()
    
    angleVal = cam.lineAngle()
    offsetVal = cam.lineOffset()
    validVal = cam.lineValid()
    if abs(angleVal) <= 25 and abs(offsetVal) <= 50 and validVal == 5:
        car.forward(80,80)
    elif angleVal > 25 or offsetVal > 50:
        car.right(80,255)
    elif angleVal < -25 or offsetVal < -50:
        car.left(255,80)
    else :
        car.forward(80,80)
        time.sleep(0.3)
        car.stop_motor()

```



### 2.4 Experimental Verification

- **At Power-on**: The car will remain stationary for about 1.5 seconds (the `delay` in the code).
- **Straight Driving**: When `validVal` is 5, and `offsetVal` and `angleVal` are close to 0, the car moves straight forward at a moderate speed (PWM=80).
- **Cornering**: When the car approaches a curve, `angleVal` or `offsetVal` will exceed the threshold (such as >25), and the car will automatically trigger the `right` or `left` function, smoothly negotiating the curve through the speed difference between the left and right wheels.
- **Line Loss**: If the car accidentally deviates from the track causing `validVal` to not be 5, it will move forward briefly for 0.3 seconds and then stop completely to prevent running off the track entirely.

## 3. Soccer Smart Car

![asfas4fdas1f564](./media/asfas4fdas1f564.jpg)

### 3.1 Introduction

This project aims to build an intelligent soccer car with a goal-shooting function. By using the car soccer gripper expansion pack and installing a special launching component onto the soccer gripper, you can control the closing of the servo through a program, using the extrusion potential energy of the mechanical structure to instantly kick the soccer ball out (launch action), perfectly simulating the effect of scoring a goal in soccer.

The car not only has basic omnidirectional movement capabilities (forward, backward, left turn, right turn), but also integrates remote Web control functions. Users can access the local area network webpage set up by the car via a mobile phone or computer browser, remotely control the car's positioning in the field in real-time, and trigger the "shooting" command at the optimal time. This project combines multiple embedded core technologies such as motor drive, servo control, WiFi communication, and Web front-end interaction, making it an excellent practice for learning robot control and IoT applications.

### 3.2 Required Items

Before starting assembly and programming, please ensure you have prepared the following hardware and materials:

| Name | Specification/Model | Qty | Remarks |
| :--- | :--- | :--- | :--- |
| Car | ESP32S3 4WD Car | 1 | Core control platform, comes with ESP32-S3 main control |
| Soccer Gripper | 4WD Car Soccer Gripper | 1 | Can be used to launch soccer balls or grip objects, includes servos and linkage mechanisms |
| Soccer Ball | Mini Soccer Ball | 1 | Included in the soccer gripper expansion pack, size must fit the gripper opening |

---

### 3.3 Code Explanation

> **Note**: The Soccer Smart Car uses its own library, `ESP32S3_4WD_Car_Football.py`. Upload it to `/lib` (or the board's root directory) together with `Football_car.py` — it provides both the car driver class and the `INDEX_HTML` web page. Do not use the Chapter 16 library `ESP32S3_4WD_Car.py` here, because that version no longer contains `INDEX_HTML`.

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
        # Rotate the servo to 140 degrees to open the mechanical claw
        car.Servo_set_angle(140)                       
    # If the received command is "claw_close"
    elif move == "claw_close":
        # Rotate the servo to 90 degrees to close the mechanical claw
        car.Servo_set_angle(90)                     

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



### 3.4 Experimental Verification

1. **Check the Wi-Fi settings in the code first.** At the top of the code you will find `SSID = "your_SSID"` and `PASSWORD = "your_PASSWORD"`. Replace them with your own router's Wi-Fi name and password, otherwise the car cannot join your network.
2. Run the code on the ESP32-S3 car.
3. Power on the car and watch the **Shell window in Thonny** (MicroPython has no separate Serial Monitor). The car first prints `Connecting to WiFi: <your SSID>`, then a row of dots while it tries to connect.
4. Wait until it prints `WiFi Connected Successfully!` and then `IP Address: 192.168.1.105` (your number may differ). **Write this IP address down** — it is the address you will type into the browser, and it may change after every restart.
5. Make sure your phone or computer is connected to the **same Wi-Fi network** as the car.
6. Open a browser on your phone, type that IP address into the address bar, and the control page will load.
7. Click the servo open and servo close buttons on the webpage, and observe the car's movements.
