### Lesson 4: Infrared Remote Control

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

```cpp
#include <IRremote.hpp> // Include the IRremote infrared remote control library

// Define the GPIO number connected to the infrared receiving module signal pin
#define IR_RECEIVE_PIN 48 

void setup()
{
    // Initialize serial communication and set the baud rate to 115200
    Serial.begin(115200);
    delay(1000); // Delay for 1 second to let the serial port stabilize

    Serial.println("ESP32-S3 IR Receiver Start");
    // Initialize the infrared receiver, specify the pin, and disable onboard LED feedback blinking
    IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
    Serial.println("Waiting IR...");
}

void loop()
{
    // Check if an infrared signal has been successfully decoded
    if (IrReceiver.decode())
    {
        Serial.println("------ IR DATA ------");
        Serial.print("IR Value:");
        // Print the decoded command code in decimal format
        Serial.println(IrReceiver.decodedIRData.command);
        Serial.println("---------------------");
        
        // Resume receiving state, clear the buffer, and prepare to receive the next infrared signal
        IrReceiver.resume(); 
    }
}
```

##### **5.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l5_e1_flow.svg)

##### **5.3.4 Code Explanation:**

See the code comments above.


#### **5.4 Experiment 2: Infrared Remote Control Car**

##### **5.4.1 Expected Behavior:**

1.  **Upload the Code**: Compile and upload the code to the ESP32S3 Pro development board.
2.  **Open the Serial Monitor**: Open the Serial Monitor in the Arduino IDE and set the baud rate to **115200**.
3.  **Test the Buttons**: Pick up the infrared remote control, point it at the receiver head on the car, and press the "Up" button.
    *   **Serial Output**: You should see text similar to `IR Value: 70` and `Status: Forward`.
    *   **Car Action**: Both wheels of the car should spin forward simultaneously.
4.  **Test Other Buttons**:
    *   Press the "Down" button: The car moves backward.
    *   Press the "Left" button: The car turns left (left wheel reverses, right wheel goes forward).
    *   Press the "Right" button: The car turns right (left wheel goes forward, right wheel reverses).
    *   Press the "OK" button: The car stops immediately.
    *   Hold a direction key: The car keeps moving, because the repeat frames of the held key keep refreshing the stop timer.
    *   Release the key: The car stops by itself within about 1.5 seconds, and the serial monitor stays quiet.
5.  **Success Indicator**: If pressing the buttons causes the car to accurately perform the corresponding actions, and the serial monitor shows correct decimal print information, congratulations! You have successfully built an infrared remote-controlled smart car!

##### **5.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```cpp
#include <IRremote.hpp>  // Include the IRremote infrared remote control library

// Define GPIO48 connected to the signal pin of the infrared receiving module
#define IR_RECEIVE_PIN 48

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Channel A direction control (Left wheel)
#define MOTOR_AEN 41  // Channel A PWM control (Left wheel speed)
#define MOTOR_BIN 38  // Channel B direction control (Right wheel)
#define MOTOR_BEN 21  // Channel B PWM control (Right wheel speed)

// ================= Remote Control Key Codes =================
// Key codes of the 17-key infrared remote control supplied with the kit (NEC protocol)
// If the remote control is replaced, read the real values in the Serial Monitor of lesson 13 and edit these five lines
#define KEY_UP    70  // Up arrow on the direction pad
#define KEY_DOWN  21  // Down arrow on the direction pad
#define KEY_LEFT  68  // Left arrow on the direction pad
#define KEY_RIGHT 67  // Right arrow on the direction pad
#define KEY_STOP  64  // OK key in the middle of the direction pad

// Stop automatically if no valid key arrives within this time, so that the car
// will not keep running away when the remote control is out of sight or out of power
#define STOP_AFTER 1500

unsigned long lastKeyTime = 0;  // Timestamp of the last valid key press

void setup() {
  // Initialize serial communication with a baud rate of 115200
  Serial.begin(115200);
  delay(1000);  // Delay for 1 second to wait for the serial port to stabilize

  Serial.println("ESP32-S3 Infrared Receiver Initialized");
  // Initialize the infrared receiver, specify the pin, and disable onboard LED feedback blinking
  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("Waiting for infrared signals...");

  // Set motor direction pins as output mode
  pinMode(MOTOR_AIN, OUTPUT); 
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Ensure motors are stopped in the initial state
  stopMotor();
}

void loop() {
  // Check if an infrared signal has been successfully decoded
  if (IrReceiver.decode()) {
    // Get the decoded 8-bit command code
    uint8_t irCommand = IrReceiver.decodedIRData.command;

    // A held key does not send the whole frame again; the remote control only sends
    // a short repeat frame every 108 ms, and the library marks it with this flag
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

    if (holding) {
      // A repeat frame means the key is still held down, so only refresh the stop timer
      lastKeyTime = millis();
    } else {
      // A fresh press: print the decoded code first, which is the value used in the switch below
      Serial.println("------ Infrared Data ------");
      Serial.print("IR Value:");
      Serial.println(irCommand);
      Serial.println("---------------------");

      if (isKnownKey(irCommand)) {
        handleKey(irCommand);      // Execute the action of this key
        lastKeyTime = millis();    // Refresh the stop timer
      }
    }

    // Resume the receiving state, clear the buffer, and prepare to receive the next infrared signal
    // This step is critical; without it, the receiver will stop working after processing one signal
    IrReceiver.resume();
  }

  // Stop the car if no valid key press has been received for more than 1.5 s
  if (millis() - lastKeyTime > STOP_AFTER) {
    stopMotor();
  }
}

// ================= Key Handling =================

// Execute the action bound to the key code
void handleKey(uint8_t cmd) {
  switch (cmd) {
    case KEY_UP:    // Up arrow: drive forward
      Serial.println("Status: Forward");
      forward(200, 200);
      break;
    case KEY_DOWN:  // Down arrow: drive backward
      Serial.println("Status: Backward");
      back(200, 200);
      break;
    case KEY_LEFT:  // Left arrow: spin left in place
      Serial.println("Status: Turn left");
      left(200, 200);
      break;
    case KEY_RIGHT: // Right arrow: spin right in place
      Serial.println("Status: Turn right");
      right(200, 200);
      break;
    case KEY_STOP:  // OK key: stop immediately
      Serial.println("Status: Stop");
      stopMotor();
      break;
    default:        // Undefined key: do nothing
      break;
  }
}

// Whether the key code is one of the five keys defined above
bool isKnownKey(uint8_t cmd) {
  return cmd == KEY_UP || cmd == KEY_DOWN || cmd == KEY_LEFT ||
         cmd == KEY_RIGHT || cmd == KEY_STOP;
}

// ================= Motor Control Functions =================

// Set PWM speed for left and right motors (0-255)
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);  // Write PWM value for left wheel
  ledcWrite(MOTOR_BEN, rightSpeed); // Write PWM value for right wheel
}

// Move Forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Move Backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverse
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverse
  setMotor(leftSpeed, rightSpeed);
}

// Turn Left (Left wheel reverses, right wheel moves forward: spins left in place)
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Turn Right (Left wheel moves forward, right wheel reverses: spins right in place)
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop Motors
void stopMotor() {
  setMotor(0, 0); // Set speed to 0
}
```

##### **5.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l5_e2_flow.svg)

##### **5.4.4 Code Explanation:**

**1. Including Libraries and Defining Pins**
The code begins by including the `IRremote.hpp` library, which is the core for handling infrared decoding. Next, `#define` is used to define the IR receiver pin `IR_RECEIVE_PIN` as 48, along with four motor control pins and five remote control key codes. Using macro definitions makes the code more readable, and modifying pins later only requires changing a single place.

**2. Key Code Definition and Parsing**
The five lines `KEY_UP 70` … `KEY_STOP 64` are the key codes of the 17-key remote control supplied with the kit, and they are the only values in the program that depend on the remote control itself. In the `loop` function we obtain the 8-bit command code via `IrReceiver.decodedIRData.command`, and `handleKey()` uses a `switch-case` structure to match that code with the five macros, thereby deciding which action to execute. If the remote control is replaced, read the new values with the program of lesson 13 and edit these five lines only — the five `case` branches never need to be touched.

**3. Initialization in Setup**
In the `setup` function, the serial port is first initialized for debugging printouts. Then, `IrReceiver.begin()` is called to initialize the IR receiver, and onboard LED blink feedback is disabled to reduce resource usage. Finally, the motor control pins are set to output mode, and `stopMotor()` is called to ensure the smart car remains stationary upon startup.

**4. Decoding and Judging in Loop**
The `loop` function runs continuously. When `IrReceiver.decode()` returns `true`, it means an infrared signal has been successfully received and decoded. The program prints the command code for debugging purposes, then judges whether the code is one of the five known keys and calls the corresponding motion function through `handleKey()`. **Special Note**: After the key has been processed, `IrReceiver.resume()` must be called; this clears the reception buffer and prepares the receiver for the next signal.

**5. Long Press and Automatic Stop**
A held key does not repeat the whole frame; the remote control only sends a short **repeat frame** every 108 ms, and the library marks it with `IRDATA_FLAGS_IS_REPEAT`. `loop` separates the two cases: a repeat frame only refreshes `lastKeyTime` instead of executing the action again, while a fresh press executes the action and refreshes the same timer. When no valid key press has arrived for more than `STOP_AFTER` (1500 ms), `stopMotor()` is called, so the car stops by itself once the key is released or the remote control is out of range — you never have to chase a car that keeps running.

**6. Motor Control Functions**
Five motion control functions are defined at the bottom. `forward` and `back` control the forward and reverse rotation of the motors by setting direction pins to `HIGH` or `LOW`, and output PWM waves via `ledcWrite` to control the speed. The `left` and `right` functions utilize the **differential steering** principle: for example, when turning left, the left wheel reverses while the right wheel goes forward, causing the car to turn left on the spot or within a very small radius. `stopMotor` sets the PWM value to 0, cutting off power to the motors.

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

- **Cause**: This may be due to wiring errors, especially if VCC and GND are reversed, or if the OUT pin is connected incorrectly. Alternatively, the remote control batteries may be dead.
- **Solution**:
  1. Check the pin definitions on the back of the module to confirm that VCC is connected to 5V and GND to GND.
  2. Point your phone's camera at the remote control's transmitting head and press a button. Check if a purple-white light flashes on the phone screen (phone cameras can capture some infrared light) to determine whether the remote control is transmitting normally.
  3. Confirm that the `IR_RECEIVE_PIN` macro definition in the code is set to 48, and that the jumper wire is indeed connected to the io48 pin of the development board.

(2) The printed codes are all 0 or garbled characters.

- **Cause**: There is strong infrared interference in the environment (such as direct sunlight on the module), or the remote control protocol is not supported by the library by default.
- **Solution**:
  1. Cover the infrared receiving module with your hand to avoid direct strong light.
  2. Try replacing it with a remote control of another brand.
  3. Ensure that the latest version of the `IRremote` library is installed.

(3) Compilation error indicating `'IRremote.hpp' file not found`.

- **Cause**: You have not installed the IRremote library, or the library path is not recognized by the IDE.
- **Solution**:
  1. In the Arduino IDE, click `Tools` -> `Manage Libraries`.
  2. Search for `IRremote`.
  3. Find the version developed by Armin Joachimsmeyer and click `Install`.
  4. Restart the Arduino IDE and try again.

(4) Pressing a button once prints multiple lines of different codes.

- **Cause**: This is a normal decoding process. The library may first print the raw data (Raw Data) and then print the decoded command (Command).
- **Solution**: Pay attention to the line with `Command: 0x...`, which is the stable key value. If you need a cleaner output, you can add judgment logic in the code to filter out non-standard format data.

##### **5.7.2 Experiment: Infrared Remote Control Car**

(1) Pressing the remote control yields no response in the serial monitor, and the car does not move.

*   **Cause**: The IR receiver wiring might be incorrect, the remote control batteries might be dead, or the pin definitions in the code do not match the actual wiring.
*   **Solution**:
    1.  Check whether the VCC, GND, and OUT of the IR receiver are connected correctly. In particular, VCC and GND must not be reversed.
    2.  Point your phone's camera at the remote's transmitting head and press a button to see if a white light flashes on the phone screen (phone cameras can capture infrared light) to determine if the remote is transmitting normally.
    3.  Confirm that the value of `IR_RECEIVE_PIN` in the code (currently 48) matches the GPIO pin number you actually connected to.

(2) The serial monitor prints messages, but the command codes differ from those defined in the code.

*   **Cause**: Every infrared remote control uses different encoding protocols and key codes; directly copying someone else's key values will not work.
*   **Solution**: Upload the program of lesson 13 (`13_IRremote`) instead, press various buttons on your remote and record the decimal command code corresponding to each button in the serial monitor (e.g., `70` for "Up"), then edit the five `KEY_xxx` macros at the top of this program. Do not edit the `case` branches: they already refer to the macros, so one change of a macro updates both the judgement and the printed explanation.

(3) The car's actions are reversed (e.g., moving backward when pressing forward).

*   **Cause**: The positive and negative poles of the motor wires are reversed, or the `HIGH/LOW` logic for direction control in the code is inverted.
*   **Solution**: The easiest method is to physically swap the two wires of the corresponding motor on the motor driver module (e.g., swap A-IA and A-IB); or swap the `HIGH` and `LOW` states of `MOTOR_AIN` and `MOTOR_BIN` inside the `forward` function in the code.

(4) The car moves only for a split second and then stops, or its movement is stuttering.

*   **Cause**: The infrared receiving library needs to be manually reset after processing a signal, the battery power is insufficient, or `STOP_AFTER` is too short for your remote control.
*   **Solution**: Ensure the battery has sufficient charge. Additionally, make sure to check whether `IrReceiver.resume()` is called at the end of the `loop` function. Without this line of code, the receiver enters a suspended state after processing a single signal, resulting in it only responding to a single button press. If `resume()` is already there, the repeat frames of your remote control may be slower than 1.5 s; increase `STOP_AFTER` to `2500` and try again.

