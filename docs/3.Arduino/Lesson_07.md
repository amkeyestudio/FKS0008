### Lesson 7: Basic Components

#### **7.1 Introduction:**

![Basic components car](./media/lesson_07.jpg)

The foundations: light an LED, fade it with PWM, sound a buzzer, and draw expressions on the 8×16 dot matrix. These are the smallest building blocks behind every project in this book.

#### **7.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | 8×16 LED Matrix ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps9.jpg) |
| Red LED Module ×1 | Buzzer ×1 | Battery case ×1 |
| ![](../media/wps8.jpg) | ![](./media/4ae992e1debe12b5aef52fc67dbb6f15.jpg) | ![](../media/wps30.jpg) |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **7.3 Experiment 1: Lighting Up an LED**

##### **7.3.1 Expected Behavior:**

After uploading, the LED turns on and off repeatedly at a steady rate. Changing the `delay()` value changes how fast it blinks — a larger delay gives a slower blink. If the LED stays off, check its orientation and `LED_PIN`.


##### **7.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **7.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l7_e1_flow.svg)

##### **7.3.4 Code Explanation:**

- **Pin setup**: `LED_PIN` names the GPIO the LED is on; `pinMode(LED_PIN, OUTPUT)` makes it an output.
- **Blink**: `digitalWrite(LED_PIN, HIGH)` turns the LED on, `LOW` off; `delay()` holds each state. Longer delay = slower blink.

#### **7.4 Experiment 2: Breathing Light**

##### **7.4.1 Expected Behavior:**

After uploading, the LED gradually brightens from off to full, then fades back to off, repeating continuously — a breathing effect. Smaller duty steps with a short delay make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.


##### **7.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

##### **7.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l7_e2_flow.svg)

##### **7.4.4 Code Explanation:**

- **PWM**: `ledcAttach(LED_PIN, freq, 8)` sets an 8-bit PWM channel (duty 0–255); 8-bit means 256 brightness levels.
- **Breathing**: `analogWrite()` / `ledcWrite()` ramps the duty up then down in a loop. Small steps with a short `delay()` make the fade smooth; fewer, larger steps make it jerky.
- **Frequency**: a higher PWM frequency removes visible flicker but is less noticeable to the eye than the duty ramp.

#### **7.5 Experiment 3: Buzzer**

##### **7.5.1 Expected Behavior:**

After uploading, listen to the buzzer:

1. Three short beeps, each with a brief pause.
2. About one second of silence.
3. Seven tones in ascending order (Do–Si), half a second each.
4. Two seconds of silence, then the pattern repeats.

If you hear a continuous buzz instead of distinct tones, the buzzer may be an active type (which cannot change pitch via `tone()`). The Serial Monitor at **115200** prints the current stage.


##### **7.5.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```cpp
// Define the buzzer control pin as IO10
const int buzzerPin = 10; 

// Custom function to play notes, encapsulating sound generation, delay, and stop logic to make the code cleaner
void playNote(int pin, int frequency, int duration) {
  tone(pin, frequency);       // Generate sound at the specified frequency
  delay(duration);            // Sustain for the specified duration
  noTone(pin);                // Stop sound generation
  delay(50);                  // Short pause between notes to make the sound clearer
}

void setup() {
  // Initialize serial communication with a baud rate of 115200 for debugging output
  Serial.begin(115200);
  // Set the buzzer pin to output mode
  pinMode(buzzerPin, OUTPUT);
}

void loop() {
  Serial.println("Playing Alarm...");
  // 1. Alarm stage: Produce short, sharp "beep-beep-beep" sounds
  for (int i = 0; i < 3; i++) {
    playNote(buzzerPin, 1000, 200); // 1000Hz sharp sound, lasting 200ms
    delay(200);                     // Pause for 200ms
  }
  
  // 2. Rest stage
  Serial.println("Resting...");
  delay(1000); // Quiet for 1 second

  Serial.println("Playing Scale...");
  // 3. Music stage: Play the Do-Re-Mi-Fa-Sol-La-Si scale
  playNote(buzzerPin, 262, 500); // Low Do
  playNote(buzzerPin, 294, 500); // Low Re
  playNote(buzzerPin, 330, 500); // Low Mi
  playNote(buzzerPin, 349, 500); // Low Fa
  playNote(buzzerPin, 392, 500); // Low Sol
  playNote(buzzerPin, 440, 500); // Low La
  playNote(buzzerPin, 494, 500); // Low Si
  
  // 4. Long rest before looping
  delay(2000); // Quiet for 2 seconds before restarting
}
```

##### **7.5.3 Flowchart:**

![Experiment 3 flowchart](./media/l7_e3_flow.svg)

##### **7.5.4 Code Explanation:**

- **Pin setup**: `BUZZER_PIN` names the GPIO; `pinMode(..., OUTPUT)` configures it.
- **Tone**: `tone(BUZZER_PIN, frequency)` drives the buzzer at a given pitch (Hz); higher frequency = higher note. `noTone()` stops it. Alternating tones with `delay()` produces a simple melody.

#### **7.6 Experiment 4: 8×16 LED Matrix**

##### **7.6.1 Expected Behavior:**

After power-on, the 8×16 matrix displays a steady smiling face. The pattern is held by repeatedly sending the same 16-byte bitmap over the clock/data pins. If the display is blank or garbled, check CLK (GPIO9) and DIN (GPIO8).


##### **7.6.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```cpp
// Define communication pins, keeping consistent with the wiring table
#define CLK_Pin 9   // Clock pin, connected to module CLK
#define DIN_Pin 8   // Data pin, connected to module DIN

// Smile pattern data (16 bytes, corresponding to 16 columns, each byte has 8 bits for 8 rows)
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// Heart pattern data (added to implement the functionality introduced in the lesson)
unsigned char heart[] = {
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
    0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
};

void setup() {
  // Set pins to output mode
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  
  // Initialize default levels to ensure an idle state
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  
  // Clear screen operation to prevent garbled display on power-up
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);
}

void loop() {
  // 1. Display the heart pattern for 3 seconds
  matrix_display(heart);
  delay(3000);
  
  // 2. Display the smile pattern for 2 seconds
  matrix_display(smile);
  delay(2000);
  
  // 3. Simple scrolling effect demonstration (cyclically shift data to the left)
  for (int shift = 0; shift < 16; shift++) {
    unsigned char scroll_data[16];
    for (int i = 0; i < 16; i++) {
      // Cyclically left-shift the smile array to achieve a scrolling effect
      scroll_data[i] = smile[(i + shift) % 16]; 
    }
    matrix_display(scroll_data);
    delay(150); // Control scrolling speed, smaller value means faster scrolling
  }
}

// Core function: Write 16 bytes of pattern data to the AiP1640 VRAM
void matrix_display(unsigned char matrix_value[]) {
  // Step 1: Send data command (0x40), set to write data mode, address auto-increment by 1
  IIC_start();
  IIC_send(0x40);
  IIC_end();
  
  // Step 2: Send address command (0xC0), set VRAM start address to 0
  IIC_start();
  IIC_send(0xC0);
  
  // Step 3: Cyclically send 16 bytes of pattern data
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  // Step 4: Send display control command (0x8A), turn on display, set pulse width to 8/16 (maximum brightness)
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}

// Simulate I2C-like protocol start condition: When CLK is HIGH, DIN transitions from HIGH to LOW
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Simulate I2C-like protocol data transmission: Change data when CLK is LOW, latch when HIGH
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);
    
    // Set DIN pin level based on the least significant bit of the byte
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);
    
    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH to latch data
    delayMicroseconds(3);
    
    send_data = send_data >> 1;  // Right shift data by one bit to prepare for the next bit
  }
}

// Simulate I2C-like protocol stop condition: When CLK is HIGH, DIN transitions from LOW to HIGH
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
}
```

##### **7.6.3 Flowchart:**

![Experiment 4 flowchart](./media/l7_e4_flow.svg)

##### **7.6.4 Code Explanation:**

- **Libraries**: `Wire.h` handles I2C; the dot matrix is driven through a simple clock/data (`CLK`/`DIN`) interface.
- **Bitmap**: the smile is stored as 16 bytes, one per column. `matrix_display()` sends each byte over the interface; changing the bytes changes the picture.
- **Timing**: `IIC_start()` / `IIC_send()` / `IIC_end()` implement the clock/data handshake — a small `delayMicroseconds()` between transitions sets the speed.
- **Shared pins**: CLK/DIN are GPIO9/8, the same pins as the line sensor's I2C. Only one is active at a time; do not run both examples together.

#### **7.7 Parameters:**

| Item | Parameter |
| --- | --- |
| LED pin | set in code; HIGH lights the LED |
| PWM | 0–255 duty cycle; larger is brighter |
| Buzzer | IO10; tone frequency in Hz |
| Dot matrix | CLK IO9, DIN IO8; 16 bytes, one per column |

#### **7.8 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| 8×16 LED matrix | DIN / CLK | GPIO 8 / 9 | Shares pins with I2C |
| Left motor (A) | AIN / AEN | GPIO 40 / 41 | Direction / PWM speed |
| Right motor (B) | BIN / BEN | GPIO 38 / 21 | Direction / PWM speed |
| Motor driver | VM / GND | Battery + / battery − and board GND | **Common ground is mandatory** |

#### **7.9 Troubleshooting:**

##### **7.9.1 Experiment: Lighting Up an LED**

(1) The LED does not light: it is inserted backwards (long leg is +), or the pin does not match the code. Check the LED orientation and `LED_PIN`.

##### **7.9.2 Experiment: Breathing Light**

(1) The LED stays fully on or off: the PWM pin is wrong, or the duty is not ramping. Confirm `ledcAttach()` uses the LED pin and the loop changes the duty.

(2) The fade is jerky: use smaller duty steps and a shorter delay.

##### **7.9.3 Experiment: Buzzer**

(1) No sound: the buzzer is an active type driven wrong, or `tone()` uses the wrong pin. Check `BUZZER_PIN` and the buzzer type.

(2) The pitch is wrong: the frequency argument in `tone()` controls pitch; adjust it.

##### **7.9.4 Experiment: 8×16 LED Matrix**

(1) The display is blank or garbled: CLK/DIN are swapped or the matrix is not powered. CLK = GPIO9, DIN = GPIO8.

(2) The line sensor stops working after this experiment: the matrix and sensor share GPIO8/9. Only run one at a time.
