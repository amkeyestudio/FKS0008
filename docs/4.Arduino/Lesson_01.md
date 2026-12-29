### Lesson 1: LED Control

#### **1.1 Introduction:**

![LED control car](./media/lesson_01.jpg)

Start with the smallest building blocks: light an LED and fade it smoothly with PWM. Digital output and pulse-width modulation are used again in almost every later lesson.

#### **1.2 Principle:**


![PWM duty cycle and LED brightness](./media/pr1_pwm.svg)
- **Digital output**: setting a GPIO HIGH (3.3 V) sources current through the current-limiting resistor and lights the LED; setting it LOW (0 V) turns the LED off. The resistor protects both the LED and the GPIO from excessive current.
- **PWM (pulse-width modulation)**: instead of holding the pin steadily HIGH, the chip switches it between HIGH and LOW very quickly. The **duty cycle** is the fraction of each period spent HIGH — 0% is off, 100% is full brightness. The eye averages the rapid pulses into a perceived brightness.
- **Bit depth and frequency**: Arduino's 8-bit `analogWrite()` gives 256 duty steps (0–255), so brightness has 256 levels. A PWM frequency high enough to be invisible makes the fade look smooth instead of flickering.

#### **1.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 |
| :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) |
| Battery holder ×1 | Red LED Module ×1 |
| ![](../media/wps30.jpg) | ![](../media/wps8.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **1.4 Experiment 1: Lighting Up an LED**

##### **1.4.1 Expected Behavior:**

After uploading, the LED turns on and off repeatedly at a steady rate. Changing the `delay()` value changes how fast it blinks — a larger delay gives a slower blink. If the LED stays off, check its orientation and `ledPin`.

![LED lighting demo](./media/1-1.gif)

##### **1.4.2 Test Code:**

```cpp
// Define the pin number connected to the LED, here we use io11
const int ledPin = 11; 

void setup() {
  // Initialize serial communication with a baud rate of 9600, making it easy to see messages on the computer
  Serial.begin(9600);
  
  // Set ledPin (io11) to output mode because it needs to control the LED on and off
  pinMode(ledPin, OUTPUT);
  
  // Print a message to the serial monitor to tell us the program has started running
  Serial.println("LED Blink Experiment Started!");
}

void loop() {
  // 1. Turn on the LED
  digitalWrite(ledPin, HIGH); 
  Serial.println("LED is ON"); // Display "LED is ON" on the computer screen
  
  // 2. Wait for 1000 milliseconds (which is 1 second)
  delay(1000); 
  
  // 3. Turn off the LED
  digitalWrite(ledPin, LOW);  
  Serial.println("LED is OFF"); // Display "LED is OFF" on the computer screen
  
  // 4. Wait for another 1000 milliseconds (1 second)
  delay(1000); 
}
```

##### **1.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l1_e1_flow.svg)

##### **1.4.4 Code Explanation:**

- **Pin setup**: `ledPin` names the GPIO the LED is on; `pinMode(ledPin, OUTPUT)` makes it an output.
- **Blink**: `digitalWrite(ledPin, HIGH)` turns the LED on, `LOW` off; `delay()` holds each state. Longer delay = slower blink.

#### **1.5 Experiment 2: Breathing Light**

##### **1.5.1 Expected Behavior:**

After uploading, the LED gradually brightens from off to full, then fades back to off, repeating continuously — a breathing effect. Smaller duty steps with a short delay make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.

![Breathing light demo](./media/1-2.gif)

##### **1.5.2 Test Code:**

```cpp
// Define the LED connection pin as io11
const int ledPin = 11; 

// Define the brightness variable with an initial value of 0 (dimmest)
int brightness = 0;    

// Define the step size for each change; smaller values mean smoother changes but slower speed
int fadeAmount = 5;    

void setup() {
  // Set ledPin as an output mode
  pinMode(ledPin, OUTPUT);
}

void loop() {
  // 1. Set the brightness of the current pin
  // analogWrite can output a PWM signal, with a value range of 0-255
  analogWrite(ledPin, brightness);

  // 2. Change the brightness value for the next iteration
  brightness = brightness + fadeAmount;

  // 3. Check if the boundary of maximum or minimum brightness has been reached
  // If brightness reaches 0 or 255, reverse the direction of change
  if (brightness <= 0 || brightness >= 255) {
    fadeAmount = -fadeAmount; 
  }

  // 4. Wait for 30 milliseconds so the human eye can see the changing process clearly
  // If this time is too short, the light will flicker too fast; if too long, the breathing effect will feel disconnected
  delay(30);          
}
```

##### **1.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l1_e2_flow.svg)

##### **1.5.4 Code Explanation:**

- **PWM**: `analogWrite()` outputs an 8-bit PWM duty (0–255) on GPIO11; 8-bit means 256 brightness levels.
- **Breathing**: `analogWrite()` / `ledcWrite()` ramps the duty up then down in a loop. Small steps with a short `delay()` make the fade smooth; fewer, larger steps make it jerky.
- **Frequency**: a higher PWM frequency removes visible flicker but is less noticeable to the eye than the duty ramp.

#### **1.6 Parameters:**

| Item | Parameter |
| --- | --- |
| LED pin | GPIO 11; `HIGH` lights the LED, `LOW` turns it off |
| Blink interval | 1000 ms on / 1000 ms off |
| PWM brightness | `analogWrite()`: 0–255 duty cycle |

#### **1.7 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Red LED module | Signal | GPIO 11 | `HIGH` = on, `LOW` = off; PWM-capable |

- **GPIO 11 is shared**: the gripper servo uses GPIO 11 after assembly. For this lesson, disconnect the gripper servo from GPIO 11 and connect the Red LED module there instead; reconnect the gripper from Lesson 8 onward.

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/image-20260918085332631.png)


#### **1.8 Troubleshooting:**

(1) The LED does not light: it is inserted backwards (long leg is +), or the pin does not match the code. Check the LED orientation and `ledPin`.

(2) The LED stays fully on or off: the PWM pin is wrong, or the duty is not ramping. Confirm `pinMode(ledPin, OUTPUT)` and that the loop changes `brightness` passed to `analogWrite()`.

(3) The fade is jerky: use smaller duty steps and a shorter delay.
