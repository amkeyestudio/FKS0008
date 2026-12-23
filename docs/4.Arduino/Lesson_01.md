### Lesson 1: LED Control

#### **1.1 Introduction:**

![LED control car](./media/lesson_01.jpg)

The foundations: light an LED, fade it with PWM, sound a buzzer, and draw expressions on the 8×16 dot matrix. These are the smallest building blocks behind every project in this book.

#### **1.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 |
| :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) |
| Battery case ×1 | Red LED Module ×1 |
| ![](../media/wps30.jpg) | ![](../media/wps8.jpg) |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **1.3 Experiment 1: Lighting Up an LED**

##### **1.3.1 Expected Behavior:**

After uploading, the LED turns on and off repeatedly at a steady rate. Changing the `delay()` value changes how fast it blinks — a larger delay gives a slower blink. If the LED stays off, check its orientation and `LED_PIN`.

![LED lighting demo](./media/1-1.gif)

##### **1.3.2 Test Code:**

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

##### **1.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l1_e1_flow.svg)

##### **1.3.4 Code Explanation:**

- **Pin setup**: `LED_PIN` names the GPIO the LED is on; `pinMode(LED_PIN, OUTPUT)` makes it an output.
- **Blink**: `digitalWrite(LED_PIN, HIGH)` turns the LED on, `LOW` off; `delay()` holds each state. Longer delay = slower blink.

#### **1.4 Experiment 2: Breathing Light**

##### **1.4.1 Expected Behavior:**

After uploading, the LED gradually brightens from off to full, then fades back to off, repeating continuously — a breathing effect. Smaller duty steps with a short delay make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.

![Breathing light demo](./media/1-2.gif)

##### **1.4.2 Test Code:**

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

##### **1.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l1_e2_flow.svg)

##### **1.4.4 Code Explanation:**

- **PWM**: `ledcAttach(LED_PIN, freq, 8)` sets an 8-bit PWM channel (duty 0–255); 8-bit means 256 brightness levels.
- **Breathing**: `analogWrite()` / `ledcWrite()` ramps the duty up then down in a loop. Small steps with a short `delay()` make the fade smooth; fewer, larger steps make it jerky.
- **Frequency**: a higher PWM frequency removes visible flicker but is less noticeable to the eye than the duty ramp.

#### **1.5 Parameters:**

| Item | Parameter |
| --- | --- |
| LED pin | set in code; HIGH lights the LED |
| PWM | 0–255 duty cycle; larger is brighter |
| Buzzer | IO10; tone frequency in Hz |
| Dot matrix | CLK IO9, DIN IO8; 16 bytes, one per column |

#### **1.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| 8×16 LED matrix | DIN / CLK | GPIO 8 / 9 | Shares pins with I2C |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **1.7 Troubleshooting:**


(1) The LED does not light: it is inserted backwards (long leg is +), or the pin does not match the code. Check the LED orientation and `LED_PIN`.



(1) The LED stays fully on or off: the PWM pin is wrong, or the duty is not ramping. Confirm `ledcAttach()` uses the LED pin and the loop changes the duty.

(2) The fade is jerky: use smaller duty steps and a shorter delay.
