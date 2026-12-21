### Lesson 6: Basic Components

#### **7.1 Introduction:**

<!-- FIGURE TODO: intro_l7.jpg — 本课场景图 -->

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

1. **Upload the Code**: Click the "Upload" button in the upper left corner of the Arduino IDE (the right-arrow icon). Wait for "Upload successful" to appear at the bottom.

2. **Observe the LED**: You should see the small light on the LED module **turn on for 1 second**, then **turn off for 1 second**, and then turn on again, repeating this cycle rhythmically like breathing.

3. **Check the Serial Monitor**: Click the "Serial Monitor" icon in the upper right corner (magnifying glass shape). Make sure the baud rate selected in the lower right corner is **9600 baud**. You will see the screen continuously scrolling with:

   ```text
   LED is ON
   LED is OFF
   LED is ON
   LED is OFF
   ...
   ```

   This shows that the code is not only controlling the light, but also "chatting" with you!

If the LED does not flash, but stays constantly on or off, please check whether the wiring is secure, or whether the pin number `11` in the code matches the pin you actually connected to.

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

Let's take apart this code like a toy to see how it works:

**Part 1: Preparation**



This line of code gives the number 11 a name called `ledPin`. The advantage of doing this is that if we later move the LED to the io15 pin, we only need to change this one number instead of searching for all 11s below to modify them, which is very convenient! `const` means that once this number is set, it will not change.

**Part 2: The setup() Function**



`setup()` is like the preparation work we do after waking up; it only runs once.

*   `Serial.begin(9600)`: Opens the "telephone line" between the development board and the computer, allowing us to see what the development board says on the computer.
*   `pinMode(ledPin, OUTPUT)`: Tells the development board: "Hey, I'm going to use the io11 pin to output current to control the LED, please get ready!" If you don't write this sentence, the LED might not light up.

**Part 3: The loop() Function**



`loop()` is the main loop, and the code inside will repeat over and over again, never stopping.

*   `digitalWrite(ledPin, HIGH)`: Sends a high level to io11, which is equivalent to pressing a switch, and the LED turns on.
*   `delay(1000)`: The program "daydreams" here for 1000 milliseconds (1 second). Without this sentence, the LED would switch on and off too fast, and the human eye would perceive it as being constantly on.
*   `digitalWrite(ledPin, LOW)`: Sends a low level to io11, which is equivalent to turning off the switch, and the LED turns off.
*   Another `delay(1000)`: Keeps the LED off for 1 second.

Awesome! You just used code to control real hardware!


#### **7.4 Experiment 2: Breathing Light**

##### **7.4.1 Expected Behavior:**

Congratulations! When you click the "Upload" button and wait for the progress bar to finish, the magic happens:

1.  **Visual Observation**: The red LED connected to the io11 pin does not turn on suddenly, but starts from a completely off state and gradually, smoothly, and evenly becomes brighter.
2.  **Reaching the Peak**: The LED slowly brightens until it reaches its maximum state, lingering for a split second.
3.  **Gradual Fading**: Then, it begins to gently and evenly dim until it turns completely off.
4.  **Continuous Loop**: This process continues indefinitely, just like smooth breathing in your sleep—inhaling and exhaling with a strong sense of rhythm.

**How to determine success?**

*   If the light goes straight to fully on or off without a gradual transition, please check whether `analogWrite` was used instead of `digitalWrite`, and whether the pin is correct.
*   If the light flickers severely instead of transitioning smoothly, try increasing the value inside `delay()` or decreasing the value of `fadeAmount`.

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

Let's break down this magical piece of code step by step to see how it commands the LED to "breathe".


Here we define three "little boxes" (variables):
*   `ledPin` stores the pin number 11, so changing the pin later only requires modifying this single line.
*   `brightness` stores the current brightness, starting from 0.
*   `fadeAmount` stores the amount of brightness to add or subtract each time. Setting it to 5 means the brightness increases or decreases by 5 per loop. If you change it to 1, the breathing will become very slow and delicate; if you change it to 20, the breathing will become rushed.


This part is the same as the previous lesson, telling the development board: "io11 pin, get ready to output electrical signals to light up the LED!"


This is the protagonist of this lesson! Unlike `digitalWrite` which only has on and off, `analogWrite` can output PWM waves with different duty cycles based on the value of `brightness` (0-255). When `brightness` is 128, it outputs half-energy power.


This line of code changes the brightness. On the first loop, `brightness` is 0, adding `fadeAmount` (5) makes it 5. The next time it becomes 10, 15... and the light gets brighter and brighter.


This is a smart decision-making logic:

*   When the brightness increases to 255 (maximum brightness), we need to make it start dimming. Therefore, we change `fadeAmount` from 5 to -5.
*   The next time `brightness = brightness + (-5)` is executed, the brightness begins to decrease.
*   When the brightness decreases to 0 (minimum brightness), change `fadeAmount` back to 5 to make it brighten again.
*   This creates an infinite "breathing" loop!


Without this delay, the ESP32 runs too fast (240MHz) and completes the change from 0 to 255 in an instant. You wouldn't notice a gradient at all, and would only see the light stay fully lit. A 30-millisecond pause allows the human eye to catch the subtle changes in brightness.


#### **7.5 Experiment 3: Buzzer**

##### **7.5.1 Expected Behavior:**

After successfully uploading the code, please observe and listen carefully:

1.  **Alarm Stage**: You will hear the buzzer emit three short, sharp "Beep! Beep! Beep!" sounds, with a short pause between each sound. This is just like a fire alarm.
2.  **Rest Stage**: After the alarm ends, it will be quiet for about 1 second.
3.  **Music Stage**: Next, the buzzer will emit seven tones in sequence, from low to high: Do, Re, Mi, Fa, Sol, La, and Si. Each note lasts for half a second, sounding like a small piano testing its keys.
4.  **Loop**: After playing the scale, it will be quiet for 2 seconds, and then restart the loop from the alarm sound.

If you hear a continuous long buzzing sound "Beep————" instead of a rhythmic sound, please check whether the code was uploaded successfully, or whether the buzzer module is an active buzzer (active buzzers cannot change pitch via `tone()`, they can only be turned on and off).

Open the Serial Monitor (with the baud rate set to 115200), and you should see text prompts like "Playing Alarm...", "Resting...", and "Playing Scale...", which helps you know where the program is currently running.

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

Let's break down this code to see how it commands the buzzer to "sing".



We store the pin number `10` to which the buzzer is connected into the variable `buzzerPin`, and use `const` to define it as a constant. This way, if you change the pin later, you only need to change this one line of numbers instead of searching for a needle in a haystack in your code. Clever, right?



This is the core magic! The `tone()` function takes two parameters: the first is the pin number, and the second is the frequency. Here we make IO10 output a 1000Hz signal. 1000Hz means vibrating 1000 times per second, which is a relatively sharp sound.



Where there is a start, there is an end. The `noTone()` function stops the specified pin from outputting a signal, and the buzzer falls silent. If you don't add this line, the buzzer might keep buzzing continuously until you unplug the power or call a new `tone()`.



This is a "utility" function we created ourselves. Because playing each note requires writing three lines of code (`tone`, `delay`, `noTone`), it is too cumbersome. So we packaged it into a function. When you call `playNote(buzzerPin, 262, 500)`, it automatically completes the whole process of "sound-wait-stop" for you. This keeps the main program `loop()` very neat and as easy to read as sheet music.

**Try modifying it:**
If you change the frequency value in `playNote` from 262 to 523, do you think the pitch will go higher or lower? (Answer: It goes higher because the frequency is doubled!)


#### **7.6 Experiment 4: 8×16 LED Matrix**

##### **7.6.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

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

Let's break down this code to see how it controls the lamp beads.

**1. Including Libraries and Defining Pins**

At the beginning of the code, instead of including third-party libraries, we directly define the hardware pins. `#define CLK_Pin 8` and `#define DIN_Pin 9` bind the physical pins to variables in the code. This software-simulated serial protocol approach allows us to flexibly use any GPIO pin of the ESP32S3 without being limited by the hardware I2C interface.

**2. Defining Heart and Smile Patterns**

We defined two arrays, `smile` and `heart`. Each array contains 16 hexadecimal numbers (such as `0x3C`). These 16 numbers correspond to the 16 columns of the dot matrix, and the 8 binary bits of each number correspond to the 8 rows of that column. For example, `0x3C` converted to binary is `00111100`, which means the 3rd, 4th, 5th, and 6th lamp beads in that column will light up. These array data are usually generated using "PCtoLCD" or online matrix code-generation software.

**3. setup() Initialization**

In the `setup()` function, we first set `CLK_Pin` and `DIN_Pin` to output mode and initialize them to a default HIGH state. Next, we create an all-zero array `clear_data` and call `matrix_display()`. This step clears any residual data on the screen, ensuring the experiment starts from a clean state.

**4. loop() Main Loop**

In `loop()`, the program first calls `matrix_display(heart)` to display the heart pattern, pauses for 3 seconds via `delay(3000)`, and then displays the smile pattern for 2 seconds. Finally, using a `for` loop, it cyclically shifts the data of the `smile` array, cooperating with a `delay(150)` delay to achieve the visual effect of the pattern scrolling from right to left.

**5. Core Communication Function**

The `matrix_display` function is the core of the control. It first sends `0x40` to enable the data writing mode, then sends `0xC0` to specify the starting address, and then sends 16 bytes of data consecutively. Finally, it sends `0x87` to turn on the display and set the maximum brightness (Note: `0x8A` in the original code exceeds the valid brightness control range `0x80~0x87` of the AiP1640, so it has been corrected to `0x87`). `IIC_start`, `IIC_send`, and `IIC_end` strictly follow the timing requirements of the AiP1640, simulating data transmission by pulling the CLK and DIN pins HIGH/LOW.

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

<!-- FIGURE TODO: RESET.png — 开发板 RESET 按钮位置图 -->

##### **7.9.1 Experiment: Lighting Up an LED**

(1) The LED light does not turn on at all
Cause: The wiring may be loose, or the positive and negative poles are reversed, or the wrong pin was selected.
Solution:

1. Check if the jumper wires are firmly inserted.
2. Confirm that the `+` of the LED module is connected to `5V` of the development board, and `-` is connected to `GND`.
3. Confirm that the signal wire `S` is connected to `io11`.

(2) The LED stays on all the time and doesn't flash
Cause: The `delay()` time in the code is too short, or `digitalWrite` was written incorrectly.
Solution: Check if there is `delay(1000);` in the code. If the delay is 10 or 100, the blinking will be so fast that the naked eye cannot see it. Try changing it to 1000 to see the effect.

(3) Code upload fails, prompting "Connection Error"
Cause: The USB cable is not plugged in properly, the driver is not installed, or the wrong development board model is selected.
Solution:

1. Unplug and replug the USB cable.
2. In the "Tools" menu of the Arduino IDE, confirm that the development board selected is "ESP32S3 Dev Module" or a similar option.
3. Confirm that the correct COM port is selected under Port.

(4) The serial monitor displays garbled text
Cause: The baud rate of the serial monitor does not match the one set in the code.
Solution: The code says `Serial.begin(9600);`, so the lower right corner of the serial monitor must be set to **9600 baud**. If 115200 is selected, garbled characters will appear.

##### **7.9.2 Experiment: Breathing Light**

(1) The LED light does not turn on at all.
Cause: The wiring may be loose, or the positive and negative terminals of the LED might be reversed.
Solution: First, check whether the jumper wires are plugged in securely. Next, try swapping the two wires of the LED (since LEDs are polarized, they won't conduct electricity if reversed). Make sure the positive terminal is connected to io11 and the negative terminal to GND.

(2) The LED light is very bright, but there is no "breathing" effect; it just stays on.
Cause: You might have mistakenly used `digitalWrite` in the code, or the `delay` time is too short for the human eye to distinguish the change.
Solution: Check whether `analogWrite(ledPin, brightness)` is used in the code. Additionally, try changing `delay(30)` to `delay(100)` to see if you can observe the change.

(3) The LED light flickers violently like a disco ball.
Cause: `fadeAmount` is set too large, or `delay` is set improperly, causing noticeable jumps in brightness.
Solution: Change `int fadeAmount = 5;` to `int fadeAmount = 1;` so that it changes only a little bit each time, making the transition smoother.

(4) An error occurs when uploading the code, indicating a pin error.
Cause: The pin naming of the ESP32S3 Pro may require a specific format, or the wrong board model was selected.
Solution: Make sure "ESP32S3 Dev Module" is selected under "Tools" -> "Board" in the Arduino IDE. The pin definition `const int ledPin = 11;` in the code is a generic GPIO number and is usually fine.

##### **7.9.3 Experiment: Buzzer**

(1) The buzzer keeps making a single continuous long beep with no rhythm changes.

*   **Cause**: You might be using an **active buzzer**, or the code only uses `digitalWrite` instead of `tone()`. An active buzzer has an internal oscillating source; it beeps when powered and stops when unpowered, making it impossible to change pitch.
*   **Solution**: Confirm your module type. If it is a passive buzzer, ensure you use the `tone()` function. If it is an active buzzer, you can only control the "beep" and "stop" rhythm via `digitalWrite(HIGH/LOW)` combined with `delay()`, but you cannot change the pitch.

(2) No sound.

*   **Cause**: It could be that you didn't turn on the expansion board switch, or the expansion board is not powered. Since the buzzer is integrated onto the expansion board, its power supply is also handled by the expansion board.
*   **Solution**: Connect an external DC power supply and turn on the expansion board switch, or ensure Type-C power supply is working properly.

(3) The buzzer doesn't sound after changing pins.

*   **Cause**: Certain pins on the ESP32-S3 (such as Strapping Pins or pure input pins) may not support hardware PWM output, causing the `tone()` function to fail.
*   **Solution**: Try to use recommended general GPIO pins of the ESP32-S3 (such as IO10, IO11, etc.) to connect the buzzer. If you must change pins, check the ESP32-S3 datasheet to confirm that the pin supports LEDC/PWM output.

**Safety & Operation Tips**:

*   Do not let the buzzer work continuously at maximum volume for a long time to avoid overheating the module.
*   Although the buzzer's working voltage is very low, it is very important to form a good habit of "powering off before wiring or rewiring" to protect your ESP32-S3 Pro development board from accidental short circuits.
*   If you are sensitive to sound, it is recommended to gently cover the buzzer with your hand during the initial experiment, or lower the sound frequency in the code to protect your hearing.

##### **7.9.4 Experiment: 8×16 LED Matrix**

(1) The screen does not light up at all and has no response

*   **Cause**: The power might not be connected, or VCC/GND might be reversed; or the pin definitions in the code do not match the actual wiring.
*   **Solution**: Check if the USB cable is plugged in properly, and confirm that the VCC of the dot matrix is connected to the 5V of the development board, and GND is connected to GND. You can use a multimeter to check whether there is a 5V voltage between VCC and GND of the dot matrix module. At the same time, verify whether `CLK_Pin` and `DIN_Pin` in the code are 8 and 9 respectively.

(2) The screen lights up, but displays garbled characters or strange stripes

*   **Cause**: The DIN and CLK signal lines are connected wrongly, or the timing delay is too short for the chip to correctly recognize the data.
*   **Solution**: Carefully check the wiring table. Make sure the DIN of the dot matrix is connected to IO9, and CLK is connected to IO8. If the wiring is correct, you can try to slightly increase the delay time in `delayMicroseconds(3)` in the code (for example, change it to 5 or 10) to lower the communication rate and improve stability.

(3) The heart pattern is incomplete, or only half is displayed

*   **Cause**: The 8×16 dot matrix is controlled by 16 columns of data. If the data generated by the matrix software has a width of only 8 columns, or the loop count in the code is written as 8, only half will be displayed.
*   **Solution**: Check `for (int i = 0; i < 16; i++)` in the `matrix_display` function to ensure the loop count is 16. At the same time, check the matrix software settings to ensure the dot matrix size is set to 8×16 (or 16x8, depending on the row/column definition) and output 16 bytes of hexadecimal data.

(4) Compilation error, prompting that the relevant library cannot be found

*   **Cause**: Some tutorials use the `LedControl.h` library, but this library is specifically designed for the Max7219 chip and is not suitable for the AiP1640.
*   **Solution**: The code provided in this tutorial uses pure software to simulate the AiP1640 communication protocol and **does not require** the installation of any additional third-party libraries. Please make sure you directly copied the complete code provided in this article and did not import incompatible library files.

**⚠️ Safety and Protection Tips**:
Although the LED dot matrix voltage is not high, do not stare directly at high-brightness LEDs for a long time to avoid eye fatigue. In addition, do not forcibly plug or unplug jumper wires while powered on, as this can easily damage the pins or cause a short circuit. Have fun!

