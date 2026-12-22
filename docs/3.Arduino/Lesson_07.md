### Lesson 7: Basic Components

#### **7.1 Introduction:**

![Basic components car](./media/lesson_07.jpg)

The foundations: light an LED, fade it with PWM, sound a buzzer, and draw expressions on the 8×16 dot matrix. These are the smallest building blocks behind every project in this book.

#### **7.2 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | 8×16 LED Matrix ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps9.jpg) |
| Red LED Module ×1 | Battery case ×1 |  |
| ![](../media/wps8.jpg) | ![](../media/wps30.jpg) |  |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **7.3 Experiment 1: Lighting Up an LED**

##### **7.3.1 Expected Behavior:**

After uploading, the LED turns on and off repeatedly at a steady rate. Changing the `delay()` value changes how fast it blinks — a larger delay gives a slower blink. If the LED stays off, check its orientation and `LED_PIN`.

![LED lighting demo](./media/7-1.gif)

##### **7.3.2 Test Code:**

Code file: `Arduino_Resource/Codes/Lesson_07_Basic_Components/1_Lighting_Up_an_LED/1_Lighting_Up_an_LED.ino`.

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

![Breathing light demo](./media/7-2.gif)

##### **7.4.2 Test Code:**

Code file: `Arduino_Resource/Codes/Lesson_07_Basic_Components/2_Breathing_Light/2_Breathing_Light.ino`.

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

#### **7.5 Experiment 3: Birthday Song:**

##### **7.5.1 Expected Behavior:**

After uploading, the buzzer plays "Happy Birthday" in a loop: 25 notes with the rhythm held for about 0.2–0.8 s each, then a short pause before the tune repeats. If you hear only a continuous tone, the buzzer is an active type that cannot change pitch via `tone()`.

![Experiment 3 demo](./media/7-3.gif)

##### **7.5.2 Test Code:**

- **Wiring check first**: the buzzer is soldered to the board — no extra wiring. Make sure the power switch is on before testing.

Code file: `Arduino_Resource/Codes/Lesson_07_Basic_Components/3_Birthday_Song/3_Birthday_Song.ino`.

```cpp
// Define the buzzer control pin as IO10
const int buzzerPin = 10; 

// Define the note frequency array (including low, medium, and high pitches)
// Indices 0-6 are low notes, 7-13 are medium notes, 14-20 are high notes
int doremi[] = {
  262, 294, 330, 349, 392, 440, 494,       // Low Do to Si 
  523, 587, 659, 698, 784, 880, 988,       // Medium Do to Si
  1047, 1175, 1319, 1397, 1568, 1760, 1967 // High Do to Si
};

// Note indices corresponding to the numbered musical notation of Happy Birthday (position numbers in the array, starting from 1)
int happybirthday[] = {
  5, 5, 6, 5, 8, 7, 
  5, 5, 6, 5, 9, 8, 
  5, 5, 12, 10, 8, 7, 6, 
  11, 11, 10, 8, 9, 8
};   

// Rhythm array, values represent relative note lengths
int meter[] = {
  1, 1, 2, 2, 2, 4, 
  1, 1, 2, 2, 2, 4, 
  1, 1, 2, 2, 2, 2, 2, 
  1, 1, 2, 2, 2, 4
};    

void setup() {
  // Set the buzzer pin to output mode
  pinMode(buzzerPin, OUTPUT); 
}

void loop() {
  // Iterate through the score, array length is 25, indices from 0 to 24
  for (int i = 0; i <= 24; i++) {       
    // Get the frequency of the current note (array index needs to minus 1)
    int frequency = doremi[happybirthday[i] - 1];
    
    // Use the tone() function to output a square wave signal of the specified frequency
    tone(buzzerPin, frequency);
    
    // Calculate the delay time based on the rhythm (base rhythm 200ms)
    delay(meter[i] * 200); 
    
    // Stop sound, prepare to play the next note
    noTone(buzzerPin);
    
    // Add a very short pause between notes to make the rhythm clearer
    delay(20); 
  }
  
  // After playing the whole song, pause for 2 seconds before looping
  delay(2000);
}
```


##### **7.5.3 Flowchart:**

![Birthday song flowchart](./media/l7_e3_flow.svg)

##### **7.5.4 Code Explanation:**

- **Note table**: `doremi[]` holds 21 frequencies — indices 0–6 low, 7–13 middle, 14–20 high — matching the numbered notation.
- **Score arrays**: `happybirthday[]` stores note indices (Do = 1) and `meter[]` stores relative beat lengths; together they encode the melody.
- **Playback**: `loop()` walks all 25 notes, calls `tone(buzzerPin, frequency)`, waits `meter[i] * 200` ms, then `noTone()` before the next note.
- **Tempo**: change the `200` ms base in `delay()` to speed up or slow down the song; edit `happybirthday[]` to play a different tune.

**Finding the tone frequencies from numbered musical notation:**

![Happy Birthday Jianpu](./media/8698e8ed66a48a70d21d9acca4e191d2.png)

Compare with the numbered notation to find out whether the corresponding tone is a low, middle, or high pitch.

![Low, Mid, and High Pitch Frequency Comparison Chart](./media/20230321145807.jpg)

Use the chart above to identify the pitch, then use the number with its pitch to find the frequency:

| Note | Frequency(Hz) | Note | Frequency(Hz) | Note | Frequency(Hz) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| Low 1 Do | 262 | Mid 1 Do | 523 | High 1 Do | 1047 |
| Low 2 Re | 294 | Mid 2 Re | 587 | High 2 Re | 1175 |
| Low 3 Mi | 330 | Mid 3 Mi | 659 | High 3 Mi | 1319 |
| Low 4 Fa | 349 | Mid 4 Fa | 698 | High 4 Fa | 1397 |
| Low 5 So | 392 | Mid 5 So | 784 | High 5 So | 1568 |
| Low 6 La | 440 | Mid 6 La | 880 | High 6 La | 1760 |
| Low 7 Si | 494 | Mid 7 Si | 988 | High 7 Si | 1967 |

#### **7.6 Experiment 4: 8×16 LED Matrix**

##### **7.6.1 Expected Behavior:**

After power-on, the 8×16 matrix displays a steady smiling face. The pattern is held by repeatedly sending the same 16-byte bitmap over the clock/data pins. If the display is blank or garbled, check CLK (GPIO9) and DIN (GPIO8).

![8x16 LED matrix demo](./media/7-5.gif)

##### **7.6.2 Test Code:**

Code file: `Arduino_Resource/Codes/Lesson_07_Basic_Components/4_8x16_LED_Matrix/4_8x16_LED_Matrix.ino`.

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

##### **7.9.3 Experiment: Birthday Song**

(1) The tune plays as one continuous beep: a passive buzzer needs `tone()` to change pitch — if yours is an active buzzer it cannot play notes. Check `buzzerPin` is GPIO10.

(2) The melody is too fast or slow: increase or decrease the `200` ms base in `delay(meter[i] * 200)`.

##### **7.9.4 Experiment: 8×16 LED Matrix**

(1) The display is blank or garbled: CLK/DIN are swapped or the matrix is not powered. CLK = GPIO9, DIN = GPIO8.

(2) The line sensor stops working after this experiment: the matrix and sensor share GPIO8/9. Only run one at a time.
