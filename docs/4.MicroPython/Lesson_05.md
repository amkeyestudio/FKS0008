### Lesson 5: Infrared Remote Control

#### **5.1 Introduction:**

<!-- FIGURE TODO: intro_l5.jpg — 本课场景图 -->

A 17-key infrared remote gives the car a classic遥控 link — no app, no WiFi. First read the decoded key codes, then use them to drive the car from the handset.

#### **5.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| 17-Key Infrared Remote ×1 |  |  |
| ![](../media/wps21.jpg) |  |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **5.3 Experiment 1: Infrared Remote Control Receiving Sensor**

##### **5.3.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **5.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# main.py - ESP32-S3 Infrared Reception (NEC Protocol)
# Import the Pin class from the machine module to control the metal interfaces on the development board
from machine import Pin
# Import the NEC_8 class from the ir_rx.nec module, which is a "dictionary" specially used to translate NEC protocol (8-bit address) infrared signals
from ir_rx.nec import NEC_8
# Import the time module to pause or delay the program
import time

# Define a variable IR_RX_PIN with a value of 48. This tells the program: the infrared receiver is plugged into interface number 48
IR_RX_PIN = 48

# Define a "callback function" (which is a backup assistant). When an infrared signal is successfully understood, the program will automatically call it to work
def ir_callback(data, addr, ctrl):
    # data represents "command data" (which key you pressed)
    # addr represents "device address" (whose remote control signal this is)
    # ctrl represents "control flag" (used to determine whether you pressed it briefly or held it down)
    
    # If data is less than 0, it usually means you are holding down the remote control without releasing it (a repeat code is received)
    if data < 0:
        # Print "Holding down..." on the computer screen
        print("Holding down...")
    else:
        # If it is not a long press, print the "key value" you pressed on the computer screen
        print("Key value: ", data)

# Initialize the infrared receiving object (formally hiring this translation assistant)
# Pin(IR_RX_PIN, Pin.IN) means: set interface number 48 to "input mode" (receive signals only, do not send signals)
# ir_callback means: once translation is successful, automatically call the assistant function defined above
ir = NEC_8(Pin(IR_RX_PIN, Pin.IN), ir_callback)

# Print a prompt on the computer screen to let you know that infrared reception is ready
print("Infrared reception started, please press a remote control button...")

# Start an infinite loop (while True) to keep the program running continuously without stopping halfway
while True:
    # Make the program rest for 100 milliseconds (0.1 seconds) each time.
    # Why is a rest needed? Because infrared reception is automatically handled in the background, letting the main program rest slightly saves brain (CPU) processing power
    time.sleep_ms(100)
```

##### **5.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l5_e1_flow.svg)

##### **5.3.4 Code Explanation:**

See the code comments above.


#### **5.4 Experiment 2: Infrared Remote Control Car**

##### **5.4.1 Expected Behavior:**

1.  **Run the Code**: Open `14_IR_Remote_Control_Robot.py` in Thonny and click **Run** (the green ▶ button). MicroPython runs the script directly on the board, so there is no separate "compile" step.
2.  **Open the Monitor**: Open the "Serial Monitor" in the programming software (the **Serial port** is the "chat box" where the computer and the car talk, and the **Monitor** is the screen showing the chat history).
3.  **Test the Buttons**: Pick up the infrared remote control, point it at the receiving head on the car (usually a black, small dome-like part), and press the "Up" button.
    *   **Serial Output**: You should see text similar to `Button value: 70`.
    *   **Car Action**: Both wheels of the car should rotate forward simultaneously.
4.  **Test Other Buttons**:
    *   Press "Down": The car moves backward.
    *   Press "Left": The car turns left (the principle is that the left wheel reverses and the right wheel rotates forward, making the car turn left in place).
    *   Press "Right": The car turns right (left wheel rotates forward, right wheel reverses).
    *   Press "OK": The car stops immediately.
5.  **Success Sign**: If you press a button, the car responds with the exact corresponding action, and the correct password print information appears on the serial monitor, congratulations! You have successfully built an infrared remote-controlled car!

##### **5.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD  # Import the car-specific "driving manual" library so we can easily control the car
# main.py - ESP32-S3 Infrared Reception (NEC Protocol)       # This is a comment telling others this is an infrared receiving program using the common NEC infrared protocol
from machine import Pin                        # Import the "machine pin" module to control the metal small interfaces (pins) on the development board
from ir_rx.nec import NEC_8                    # Import the NEC protocol infrared decoder, specially designed to understand the remote control's "language"
import time                                    # Import the "time" module to pause or delay the program

car = Keyes_ESP32S3_4WD()                      # Create a "car" object, which is equivalent to summoning the car from the blueprint into code, and name it car

# Motor pin definitions (telling the brain which interfaces the wheel control wires are plugged into)
MOTOR_AIN = 40  # Channel A direction control pin (controls whether the left wheel rotates forward or backward), plugged into interface 40
MOTOR_AEN = 41  # Channel A PWM control pin (controls how fast the left wheel rotates), plugged into interface 41
MOTOR_BIN = 38  # Channel B direction control pin (controls whether the right wheel rotates forward or backward), plugged into interface 38
MOTOR_BEN = 21  # Channel B PWM control pin (controls how fast the right wheel rotates), plugged into interface 21

car.Motor_init(MOTOR_AIN,MOTOR_AEN,MOTOR_BIN,MOTOR_BEN) # Initialize the motors, telling the car the 4 pins defined above so it gets ready to control the wheels

# Speed parameters
BASE_SPEED = 220  # Base driving speed, ranging from 0 to 255. 220 is a relatively fast speed without losing control

# Stop motors in initial state
car.stop_motor() # When first started, make the car stop first to prevent it from running around randomly upon power-up


# Define the infrared reception pin as IO48 (telling the brain that the wire receiving the infrared signal is plugged into interface 48)
IR_RX_PIN = 48

# Define the callback function (this is an "auto-trigger mechanism": once an infrared signal is received, the code inside is automatically executed)
def ir_callback(data, addr, ctrl): 
    # data: Command data (the "password/ID number" corresponding to the button you pressed)
    # addr: Device address (the factory serial number of the remote control, not used here)
    # ctrl: Control flag (used to determine whether a press is short or long)
    if data < 0:
        # If data is less than 0, it usually means you held down the remote control button, receiving a "repeat code"
        print("Holding down...") # Print prompt text on the computer
    else:
        # If it is a normal button press, print the decoded button password and address
        print("Button value: ", data) # Display which password you pressed on the computer
        if data == 70:
            car.forward(BASE_SPEED, BASE_SPEED) # If the password is 70 (usually the "Up" button), the car moves forward at full speed
        elif data == 21:
            car.back(BASE_SPEED, BASE_SPEED)    # If the password is 21 (usually the "Down" button), the car moves backward at full speed
        elif data == 68:
            car.left(BASE_SPEED, BASE_SPEED)    # If the password is 68 (usually the "Left" button), the car turns left
        elif data == 67:
            car.right(BASE_SPEED, BASE_SPEED)   # If the password is 67 (usually the "Right" button), the car turns right
        elif data == 64:
            car.stop_motor()                    # If the password is 64 (usually the "OK" button), the car stops immediately
        

# Initialize the infrared receiving object (officially start the infrared receiving function)
# Pin(IR_RX_PIN, Pin.IN) means setting pin 48 to "input mode" (only receives signals, does not output signals)
# ir_callback is the "mechanism" function automatically called when signal decoding succeeds
ir = NEC_8(Pin(IR_RX_PIN, Pin.IN), ir_callback) 

print("Infrared reception started, please press a remote control button...") # Print a prompt on the computer telling you it's ready


while True: # This is an "infinite loop", meaning the code below will repeat continuously until you disconnect the power
    # The main loop can handle other tasks, while infrared reception is done in the background by interrupts (a background auto-handling mechanism)
    time.sleep_ms(100) # Make the program rest for 100 milliseconds (0.1 seconds) per loop to prevent the brain from getting overworked, while also leaving processing time for infrared reception
```

##### **5.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l5_e2_flow.svg)

##### **5.4.4 Code Explanation:**

For absolute beginners, this code might look a bit long. Don't worry, let's break it down:

1.  **Summoning the car and setting up the wheels**:
    At the beginning, we "summon" the car using `car = Keyes_ESP32S3_4WD()`. Next, we tell the brain (ESP32S3) which **pins** (interfaces) the wires controlling the left and right wheels are plugged into. `BASE_SPEED = 220` sets how fast the car runs, where 255 is the limit speed, and 220 is a safe yet smooth speed.
2.  **Setting up the "auto-trigger mechanism" (callback function)**:
    The `def ir_callback(...)` code is the core! It defines a rule: **Whenever** the receiving head hears a signal from the remote control, it **immediately** executes the judgments inside.
    *   It first retrieves the button's "password" (`data`).
    *   Then it uses `if...elif...` (if...else if...) to check the password. For example, if it matches the password `70`, it calls `car.forward()` to make the car move forward.
3.  **Opening the infrared ears and the infinite loop**:
    The line `ir = NEC_8(...)` officially opens the car's "infrared ears."
    The final `while True:` is an **infinite loop** (a loop that repeats continuously). Why is it needed? Because the program needs to stay running at all times, ready to receive commands from the remote control. Without it, the program would stop after running once, and the car would fall "asleep."

#### **5.5 Parameters:**

| Item | Parameter |
| --- | --- |
| IR receiver | on the expansion board, GPIO48 |
| Remote range | about 5–8 m, line of sight |
| Key codes | NEC protocol; one code per button |

#### **5.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| IR receiver | Onboard | GPIO 48 | Soldered on the expansion board |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **5.7 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **5.7.1 Experiment: Infrared Remote Control Receiving Sensor**

(1) The serial monitor shows no response, and pressing the remote control produces no output.

- **Cause**: There might be a wiring error (if using a standalone module), especially if VCC and GND are reversed, or if the OUT pin is incorrectly connected. Alternatively, the remote control battery may be dead.
- **Solution**:
  1. Check the pin definitions on the back of the module, and confirm that VCC is connected to 5V (or 3.3V, depending on the module specifications) and GND is connected to GND.
  2. Point your phone's camera at the transmitter of the remote control and press a button. Check if there is a purple-white light flashing on the phone screen (phone cameras can capture some infrared light) to determine whether the remote control is transmitting properly.
  3. Confirm that the `IR_RX_PIN` variable value in the code is 48, and that if you are using a standalone module, the jumper wire is indeed plugged into the IO48 pin of the development board.

(2) The printed codes are all 0s or garbled text.

- **Cause**: There is strong infrared interference in the environment (such as direct sunlight on the module), or the remote control protocol is not supported by the library by default.
- **Solution**:
  1. Cover the infrared receiving module with your hand to avoid direct strong light.
  2. Try replacing it with a remote control of another brand.
  3. Ensure that the latest version of the `ir_rx` library file is installed.

(3) Compilation error, prompting that the `ir_rx` module cannot be found.

- **Cause**: You have not uploaded the infrared decoding library files to the development board, or the library file path is not recognized by the programming software.
- **Solution**:
  1. In the programming software (such as Thonny IDE), check whether the `ir_rx` library folder has been successfully imported.
  2. If not, download the MicroPython version of the `ir_rx` library from the internet, and use the software's "Upload to device" feature to upload the entire `ir_rx` folder to the root directory of the development board.
  3. Check the code for spelling errors to ensure that `from ir_rx.nec import NEC_8` is spelled completely correctly.

(4) Pressing a button once prints multiple lines of different codes.

- **Cause**: This is a normal decoding process. If you use other versions of code or libraries, it may print the raw data first, followed by the decoded command.
- **Solution**: Pay attention to the line containing the text `Key value:`, which is the stable key value. If you need a cleaner output, you can add judgment logic in the code to filter out non-standard format data. In our current code, only the final key value is printed, making it very clean.

##### **5.7.2 Experiment: Infrared Remote Control Car**

No common issues reported.

