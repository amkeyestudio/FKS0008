### Lesson 7: Infrared Remote Control

#### **7.1 Introduction:**

![Infrared remote control car](./media/lesson_07.jpg)

A 17-key infrared remote gives the car a classic remote-control link — no app, no WiFi. First read the decoded key codes, then use them to drive the car from the handset.

#### **7.2 Principle:**


![NEC infrared remote protocol frame](./media/pr7_nec.png)
- **Infrared carrier and NEC frames**: the remote sends infrared light modulated onto a 38 kHz carrier. The NEC protocol packs each key press into a frame with an address code, an 8-bit command code, and an inverted copy of the command for error checking.
- **Decoded command bytes**: the receiver module demodulates the carrier and `NEC_8` from `ir_rx.nec` decodes the frame, calling `ir_callback(data, addr, ctrl)` with a single command byte — for example 70 for Up and 64 for Stop on this 17-key remote.
- **Mapping to actions**: Experiment 1 prints the raw key codes; Experiment 2 maps five of them (70, 21, 68, 67, 64) to motor actions. With a different remote, re-read the codes and edit only those five numeric comparisons in the `if/elif` chain.

#### **7.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery holder ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| 17-Key Infrared Remote ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/wps21.jpg) | ![](../media/wps20.jpg) |  |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **7.4 Experiment 1: Infrared Remote Control Receiving Sensor**

##### **7.4.1 Expected Behavior:**

Open Thonny's REPL and press keys on the remote. It prints `Infrared reception started, please press a remote control button...` at startup. Each press prints `Key value: ` followed by the 8-bit code (e.g. `70` for Up, `64` for Stop); holding a key prints `Holding down...`. Note the codes — Experiment 2 uses them to drive the car.

![Serial output of decoded infrared key codes](./media/P7-1.jpg)

##### **7.4.2 Test Code:**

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

##### **7.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l7_e1_flow.png)

##### **7.4.4 Code Explanation:**

- **Receiver pin**: `IR_RX_PIN` is GPIO48, set as `Pin.IN`. `NEC_8(Pin(...), ir_callback)` starts the NEC decoder and calls `ir_callback` on each received code.
- **Callback**: `ir_callback(data, addr, ctrl)` receives the key value in `data`; the code prints the key value and long-press state. `while True` keeps the program alive.

#### **7.5 Experiment 2: Infrared Remote Control Car**

##### **7.5.1 Expected Behavior:**

Run the code in Thonny. It prints `Infrared reception started, please press a remote control button...`, then point the remote at the receiver on the car. Each press prints `Button value:` with the decoded key code (e.g. `70`); a held key also prints `Holding down...`:

1. `↑` — the car moves forward.
2. `↓` — the car moves backward.
3. `←` — the car turns left (left wheel reverses, right wheel goes forward).
4. `→` — the car turns right (left wheel goes forward, right wheel reverses).
5. `OK` — the car stops immediately.

If the printed values match the keys and the car makes the corresponding moves, the infrared control works. Unlike the Arduino version, this program has no automatic stop timer: after a direction key the car keeps moving in that direction until you press `OK` (64) or cut power.

![Infrared remote control car demo](./media/7-2.gif)

##### **7.5.2 Test Code:**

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
            car.forward(BASE_SPEED, BASE_SPEED) # If the password is 70 (usually the "Up" button), the car moves forward at base speed
        elif data == 21:
            car.back(BASE_SPEED, BASE_SPEED)    # If the password is 21 (usually the "Down" button), the car moves backward at base speed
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

##### **7.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l7_e2_flow.png)

##### **7.5.4 Code Explanation:**

- **Setup**: `car = Keyes_ESP32S3_4WD()` creates the control object; `Motor_init()` binds the four motor pins. `BASE_SPEED` (220) is the driving speed (255 is the limit).
- **Callback**: `def ir_callback(...)` runs whenever a code arrives. It checks the key value (`data`) through `if/elif` and calls `car.forward()` / `back()` / `left()` / `right()` / `stop_motor()`.
- **Receiver**: `NEC_8(Pin(48, Pin.IN), ir_callback)` opens the receiver; `while True` keeps the program running so the callback can fire.

#### **7.6 Parameters:**

| Item | Parameter |
| --- | --- |
| IR receiver | on the expansion board, GPIO48 |
| Remote range | about 5–8 m, line of sight |
| Key codes | NEC protocol; one code per button |

#### **7.7 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| IR receiver | Onboard | GPIO 48 | Soldered on the expansion board |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/f0fa2181-9ec7-44bb-9a3a-2e99c1deae40.png)

#### **7.8 Troubleshooting:**

##### **7.8.1 Experiment: Infrared Remote Receiving Sensor**

(1) No codes print when pressing keys: the receiver is not on GPIO48, or the remote has no batteries. Check the pin and the remote.

(2) Garbled or repeated values: strong light near the receiver, or key-repeat. Shield the sensor from direct sunlight and ignore repeats.

For library problems (`ir_rx` missing), see Section 5.4.

##### **7.8.2 Experiment: Infrared Remote Control Car**

(3) The car does not respond to a key: the code value in `ir_callback` does not match your remote. Read the actual value with Experiment 1 and update the comparisons.

(4) The car moves the wrong way: the motor pins are reversed. See Section 2.6.

(5) The car will not stop: the stop key value is not handled in the callback. Check the `if/elif` chain.

(6) It responds only at very short range: the remote battery is weak or the receiver is obstructed. Replace the battery and clear the line of sight.
