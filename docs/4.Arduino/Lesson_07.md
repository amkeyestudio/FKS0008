### Lesson 7: Infrared Remote Control

#### **7.1 Introduction:**

![Infrared remote control car](./media/lesson_07.jpg)

A 17-key infrared remote gives the car a classic remote-control link — no app, no WiFi. First read the decoded key codes, then use them to drive the car from the handset.

#### **7.2 Principle:**


![NEC infrared remote protocol frame](./media/pr7_nec.png)
- **Infrared carrier and NEC frames**: the remote sends infrared light modulated onto a 38 kHz carrier. The NEC protocol packs each key press into a frame with an address code, an 8-bit command code, and an inverted copy of the command for error checking.
- **Decoded command bytes**: the receiver module demodulates the carrier and the `IRremote` library decodes the frame, so the program reads a single number (`decodedIRData.command`) rather than raw pulses — for example 70 for Up and 64 for Stop on this 17-key remote.
- **Mapping to actions**: Experiment 1 prints the raw key codes; Experiment 2 assigns five of them (`KEY_UP`, `KEY_DOWN`, `KEY_LEFT`, `KEY_RIGHT`, `KEY_STOP`) to motor actions. With a different remote, re-read the codes and edit only those five definitions.

#### **7.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery holder ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| 17-Key Infrared Remote ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/wps21.jpg) | ![](../media/wps20.jpg) |  |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **7.4 Experiment 1: Infrared Remote Control Receiving Sensor**

##### **7.4.1 Expected Behavior:**

Open the Serial Monitor at **115200** and press keys on the remote. Each press prints an 8-bit key code (e.g. `70` for Up, `64` for Stop) with a header line. Note the codes — Experiment 2 uses them to drive the car. Nothing prints until a key is pressed.

![Serial output of decoded infrared key codes](./media/7-1.jpg)

##### **7.4.2 Test Code:**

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

##### **7.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l7_e1_flow.png)

##### **7.4.4 Code Explanation:**

- **Receiver pin**: `IR_RECEIVE_PIN` is GPIO48 — the receiver module's output pin. `IrReceiver.begin()` starts decoding the NEC protocol.
- **Reading a key**: `IrReceiver.decode()` returns true when a complete code arrives; `decodedIRData.command` is the 8-bit key value. The loop prints it so you can map each button on the 17-key remote.
- **Use**: press keys and note the printed values. Experiment 2 uses these values to drive the car.

#### **7.5 Experiment 2: Infrared Remote Control Car**

##### **7.5.1 Expected Behavior:**

Upload the code, open the Serial Monitor at **115200**, and point the remote at the receiver on the car. Each press prints an `------ Infrared Data ------` block with `IR Value:` and the decoded key code (e.g. `70`), followed by a `Status:` line:

1. `↑` — `Status: Forward`; both wheels run forward.
2. `↓` — `Status: Backward`; the car reverses.
3. `←` — `Status: Turn left`; the left wheel reverses and the right wheel goes forward.
4. `→` — `Status: Turn right`; the left wheel goes forward and the right wheel reverses.
5. `OK` — `Status: Stop`; the car stops immediately.

Hold a direction key and the car keeps moving; release it and the car stops by itself within about 1.5 seconds. If the printed values match the keys and the car makes the corresponding moves, the infrared control works.

![Infrared remote control car demo](./media/7-2.gif)

##### **7.5.2 Test Code:**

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
// If the remote control is replaced, read the real values in the Serial Monitor of Experiment 1 and edit these five lines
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

##### **7.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l7_e2_flow.png)

##### **7.5.4 Code Explanation:**

- **Libraries and pins**: `IRremote.hpp` decodes the remote; `IR_RECEIVE_PIN` is GPIO48. The four motor pins and five key codes are `#define`d at the top — the only values tied to this specific remote.
- **Key codes**: `KEY_UP` (70), `KEY_DOWN`, `KEY_LEFT`, `KEY_RIGHT`, `KEY_STOP` (64) are the 17-key remote's codes. `handleKey()` uses a `switch` on `decodedIRData.command` to pick the action. If you change remotes, re-read the codes with Experiment 1 and edit only these five lines.
- **Loop**: `IrReceiver.decode()` waits for a code, then `handleKey()` drives the motors for as long as the button is interpreted; the stop-timeout check still runs each loop.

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

(2) Garbled or repeated values: the receiver is too close to a strong light source or the code is re-printed on key repeat. Ignore repeats and shield the sensor from direct sunlight.

For library installation (`IRremote.hpp` missing), see Section 4.4.

##### **7.8.2 Experiment: Infrared Remote Control Car**

(3) The car does not respond to a key: the key code in the code does not match your remote. Read the actual value with Experiment 1 and update the five `KEY_*` defines.

(4) The car moves the wrong way: the motor AIN/BIN pins are reversed. See Section 2.6.

(5) The car will not stop: `KEY_STOP` (64) is not mapped, or `stopMotor()` is not reached in `handleKey()`. Check the `switch` branches.

(6) It responds only at very short range: the remote battery is weak or the receiver is obstructed. Replace the battery and clear the line of sight.
