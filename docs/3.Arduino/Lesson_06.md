### Lesson 6: Servo & Motor

#### **6.1 Introduction:**

<!-- FIGURE TODO: intro_l6.jpg — 本课场景图 -->

This is where the car learns to move. A servo holds an exact angle; two DC motors drive the wheels through an H-bridge. Master both and every later project becomes a variation of these two skills.

#### **6.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |
| Servo ×1 | Geared Motor with wheel ×4 |  |
| ![](../media/wps10.jpg) | ![](../media/wps20.jpg) |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **6.3 Experiment 1: Servo Control**

##### **6.3.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **6.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```cpp
#include <ESP32Servo.h>  // Include the ESP32 servo control library

Servo myServo;           // Create a servo object named myServo

// Define the pin connected to the servo signal line as GPIO42 (please modify according to actual wiring)
const int SERVO_PIN = 42; 

void setup() {
  // Initialize the servo
  myServo.attach(SERVO_PIN);
  myServo.write(90);        // Initialize the servo angle to 90 degrees
  delay(1000);              // Wait for 1000 milliseconds (1 second) for the servo to stabilize
}

void loop() {
  // Phase 1: Smoothly rotate from 0 degrees to 180 degrees
  for (int angle = 0; angle <= 180; angle += 1) { 
    myServo.write(angle);   // Command the servo to turn to the current angle
    delay(15);              // Wait for 15 milliseconds to give the servo time to move
  }

  delay(1000);              // Pause for 1 second upon reaching 180 degrees

  // Phase 2: Smoothly rotate back from 180 degrees to 0 degrees
  for (int angle = 180; angle >= 0; angle -= 1) { 
    myServo.write(angle);   // Command the servo to turn to the current angle
    delay(15);              // Wait 15 milliseconds as well
  }

  delay(1000);              // Pause for another 1 second after returning to 0 degrees
}
```

##### **6.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l6_e1_flow.svg)

##### **6.3.4 Code Explanation:**

Let's break down this code like taking apart a toy to see how it works:

**1. Including the Library and Creating an Object**



The first line is "borrowing a tool," telling the compiler that we want to use the ESP32-specific servo library. The second line is "building a robot," where `myServo` is the name we gave to this servo. You can change it to `robotArm` or `headMotor`, as long as the name remains consistent throughout the rest of the code.

**2. Initialization Settings (`setup`)**




`attach()` is like connecting a telephone line, telling the library function which pin the servo is connected to. Here only the pin is passed, so the library applies its default pulse width range (544~2400 μs) to map `write(0)`~`write(180)`. `write(90)` is for safety: right after power-on, if the servo was originally at 0 degrees, running the program directly might cause it to jerk violently. Having it move to the middle position at 90 degrees first makes the movement much gentler.

**3. The `for` Loop in Loop Control (`loop`)**



This is a very classic loop structure.

*   `int angle = 0`: At the start, the angle variable is initialized to 0.
*   `angle <= 180`: As long as the angle has not reached 180, continue executing the code inside the loop body.
*   `angle += 1`: After each iteration, the angle increases by 1 degree.

**4. Executing the Action**



`write(angle)` is the core command; it converts the current `angle` value into a PWM signal and sends it to the servo. `delay(15)` is crucial! Because physical movement of the servo takes time. Without this delay, the loop would run super fast, instantly sending all commands from 0 to 180, and the servo wouldn't be able to react at all, ultimately only stopping at the final angle. 15 milliseconds is a relatively appropriate speed, making it smooth without being too slow.

**💡 Mini Challenge**: If you change `delay(15)` to `delay(5)`, will the servo rotate faster or slower? (Answer: Faster, because the pause time for each step becomes shorter, and the commands are sent more densely!)


#### **6.4 Experiment 2: Motor Driving and Speed Control**

##### **6.4.1 Expected Behavior:**

After uploading the code and turning on the power, observe your motor (or car):

1.  **Startup**: The motor should start from a standstill and accelerate very smoothly into rotation (forward direction). You will hear the motor sound gradually getting louder.
2.  **Full Speed**: After acceleration is complete, the motor will maintain full-speed rotation for about 2 seconds.
3.  **Stop**: Then, the motor will slowly decelerate until it comes to a complete stop. At this time, the motor should be completely silent, and the shaft should not rotate.
4.  **Reverse and Turning**: After a 1-second pause, the motor will slowly accelerate in the opposite direction; subsequently, in-place left turns and right turns will be demonstrated.
5.  **Loop**: After completing all actions, it stops for 2 seconds and then repeats the above process.

If you open the Serial Monitor (with the baud rate set to 115200), you will see the current status prompts printed by the program, such as "Status: Forward", "Status: Turn Left", etc. This helps you confirm which step the program is currently executing.

**Awesome! If you see the motor running to this rhythm, congratulations! You have successfully controlled real mechanical power!**

##### **6.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```cpp
// ================= Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (left wheel)
#define MOTOR_AEN 41  // Motor A PWM control (left wheel)
#define MOTOR_BIN 38  // Motor B direction control (right wheel)
#define MOTOR_BEN 21  // Motor B PWM control (right wheel)

// ================= Motor Control Functions =================

// Set PWM speeds for left and right motors (0-255)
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
// ================= Initialization and Main Loop =================

void setup() {
  // Initialize serial communication with a baud rate of 115200
  Serial.begin(115200);
  Serial.println("Motor driver system initializing...");

  // Set PWM resolution to 8-bit (0-255)
  // analogWriteResolution(8);

  // Set motor direction pins to output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);
  
  // Initial state: Stop motors
  stopMotor();
  Serial.println("Initialization complete, starting execution!");
}

void loop() {
  // 1. Move forward at full speed for 2 seconds
  forward(255, 255);
  delay(2000);

  // 2. Move backward at full speed for 2 seconds
  back(255, 255);
  delay(2000);
  
  // 3. Spin left in place for 2 seconds
  left(255, 255);
  delay(2000);
  
  // 4. Spin right in place for 2 seconds
  right(255, 255);
  delay(2000);
  
  // 5. Stop for 2 seconds, preparing for the next loop
  stopMotor();
  delay(2000);
}
```

##### **6.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l6_e2_flow.svg)

##### **6.4.4 Code Explanation:**

Let's break down this code to see how it directs the "Hercules" to work.

**1. Pin Definitions and PWM Configuration**



We store the connected pin numbers using macro definitions. This makes the subsequent code clearer and allows us to modify the pins in just one place if needed.

**2. Motion Control Function Logic**

Taking `forward()` as an example:



In IN/EN mode, setting the direction pins (AIN/BIN) to `HIGH` represents forward rotation, and `LOW` represents reverse rotation. Then, speed is controlled by outputting a PWM value from 0 to 255 to the enable pins (AEN/BEN) via `ledcWrite`. The `left()` and `right()` functions achieve in-place turns by utilizing speed or direction differences between the two wheels.

**3. Initialization in `setup()`**



`ledcAttach(MOTOR_AEN, 1000, 8)` binds that pin to a PWM channel, sets the frequency to 1000 Hz and the resolution to 8 bits, so the duty cycle range becomes 0-255. The direction pins must still be configured as `OUTPUT` mode with `pinMode`. In ESP32 Arduino Core 3.x the PWM channel is addressed by the pin number itself, so there is no need to manage channel numbers manually like in older Arduino versions.

#### **6.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Pan servo | IO42; 50 Hz, pulse 500–2500 µs |
| Motor channels | A (left) IO40 / IO41, B (right) IO38 / IO21 |
| Speed range | −255 to +255 (negative reverses, 0 stops) |

#### **6.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Pan servo | Signal | GPIO 42 | Carries the ultrasonic |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **6.7 Troubleshooting:**

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **6.7.1 Experiment: Servo Control**

(1) The servo keeps twitching, or makes a clicking/grinding sound, but does not rotate.

*   **Cause**: Usually caused by insufficient power supply. The USB power supply of the ESP32S3 Pro might experience voltage drops when driving a servo, or the servo load is too heavy.
*   **Method**: Check if the red wire is indeed connected to 5V. If it still twitches, try reducing the rotation angle range (e.g., only rotating from 30 degrees to 150 degrees) to avoid the extreme limits at both ends of the servo, where internal resistance is usually highest.

(2) The servo only turns in one direction and does not return.

*   **Cause**: The code logic might be incorrect, or the second `for` loop is not executing.
*   **Method**: Check if the condition of the second `for` loop in the code is `angle >= 0` and the step size is `angle -= 1`. You can also add `Serial.println(angle);` inside the loop and open the Serial Monitor to check if the value of `angle` is decreasing normally.

(3) An error occurs during code upload, prompting that `ESP32Servo.h` or `Servo.h` cannot be found.

*   **Cause**: The ESP32 core libraries usually include related libraries, but if your Arduino IDE version is too old or the ESP32 board package is not installed correctly, it might be missing.
*   **Method**: Make sure you have installed the latest ESP32 support package in the Arduino IDE's "Board Manager". If it still throws an error, search for and install the `ESP32Servo` library via "Tools" -> "Manage Libraries".

(4) The servo stops halfway, or the angle is incorrect.

*   **Cause**: Different brands and batches of servos may have slight differences in the actual physical positions of 0 degrees and 180 degrees (i.e., zero-point drift).
*   **Method**: You can perform software calibration by adjusting the values in `write()`. For example, if you find that the servo is still exerting slight force (making an abnormal noise) at 0 degrees, you can try changing it to `write(5)` as the actual starting point.

##### **6.7.2 Experiment: Motor Driving and Speed Control**

(1) The motor only buzzes but does not rotate.

*   **Cause**: Insufficient power supply. The current provided by USB may not be enough to drive the motor to start, especially when the torque is low at low speeds.
*   **Solution**: Try using an external 5V-12V power supply connected to the VMOT input of the DRV8835, and ensure that GND shares a common ground with the ESP32S3. Alternatively, check if the motor is physically jammed.

(2) The motor rotates in the opposite direction of what was expected.

*   **Cause**: OUTA and OUTB are swapped during wiring, or the logic of AIN/BIN in the code is reversed.
*   **Solution**: The easiest method is to swap the two motor wires connected to OUTA and OUTB of the DRV8835. There is no need to modify the code.

(3) The motor can only spin at full speed and cannot be speed-regulated.

*   **Cause**: The AEN/BEN pins are not connected correctly, or the value passed to `ledcWrite` in the code is always 255.
*   **Solution**: Check the DRV8835 module to ensure that the jumper wires for the AEN and BEN pins are correctly connected to IO41 and IO21 of the ESP32S3, and are not mistakenly connected to regular digital pins.

(4) An error occurs when uploading code or the motor does not move.

*   **Cause**: Pin definitions are wrong, or the ESP32S3 is not recognized correctly.
*   **Solution**: Check whether the pin numbers in the code match the wiring table (IO40, IO41, IO38, IO21). Make sure the correct board model "ESP32S3 Dev Module" is selected in the Arduino IDE.

