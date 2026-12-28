### Lesson 3: 8×16 LED Matrix

#### **3.1 Introduction:**

![8×16 LED matrix car](./media/lesson_03.jpg)

Give the car a face. An 8×16 LED matrix displays bitmaps one column at a time over a two-wire clock/data link, turning 16 bytes into a smile, a heart, or a scrolling message.

#### **3.2 Principle:**


![8×16 matrix column bitmaps and two-wire link](./media/pr3_matrix.svg)
- **Column bitmaps**: the 8×16 matrix has 8 rows and 16 columns of LEDs. Each column is encoded by one byte (8 bits, one bit per row), so a complete picture is a 16-byte array. Changing the bytes changes the displayed shape.
- **Two-wire clock/data transfer**: `CLK` and `DIN` form a simple synchronous serial link. The sender changes the data bit while `CLK` is LOW, then pulses `CLK` HIGH to latch that bit. Sending all 16 bytes refreshes one full frame; a short `delayMicroseconds()` between transitions sets the transfer speed.
- **Shared pins**: `CLK`/`DIN` use GPIO 9/8 — the same pins as the line-tracking sensor's I2C bus. Only one peripheral can be driven at a time, so do not run the matrix and line-sensor examples simultaneously.

#### **3.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 |
| :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) |
| Battery box ×1 | 8×16 LED Matrix ×1 |
| ![](../media/wps30.jpg) | ![](../media/wps9.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **3.4 Experiment 1: 8×16 LED Matrix**

##### **3.4.1 Expected Behavior:**

After power-on, the 8×16 matrix clears once, then cycles through three stages: a heart for 3 seconds, a smiling face for 2 seconds, and a left-scrolling smile that shifts one column every 150 ms. The cycle repeats continuously. If the display is blank or garbled, check CLK (GPIO9) and DIN (GPIO8).

![8×16 LED matrix demo](./media/3-1.gif)

##### **3.4.2 Test Code:**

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

##### **3.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l3_e1_flow.svg)

##### **3.4.4 Code Explanation:**

- **Pins and idle state**: `CLK_Pin` (GPIO9) and `DIN_Pin` (GPIO8) are set as outputs and driven HIGH at idle; `setup()` clears the display by sending 16 zero bytes.
- **Bitmaps**: `heart[]` and `smile[]` each store 16 bytes, one per column. `matrix_display()` sends either array over the clock/data interface; changing the bytes changes the picture.
- **Timing**: `IIC_start()` / `IIC_send()` / `IIC_end()` implement the clock/data handshake — a small `delayMicroseconds()` between transitions sets the speed.
- **Shared pins**: CLK/DIN are GPIO9/8, the same pins as the line sensor's I2C. Only one is active at a time; do not run both examples together.

#### **3.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Clock pin | GPIO 9 (`CLK_Pin` / `CLK_PIN`) |
| Data pin | GPIO 8 (`DIN_Pin` / `DIN_PIN`) |
| Display data | 16 bytes, one byte per column (8 bits = 8 rows) |
| Protocol | Two-wire simulated I2C-like serial transfer (CLK high latches data) |

#### **3.6 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| 8×16 LED matrix | DIN / CLK | GPIO 8 / 9 | Two-wire simulated I2C-like interface |

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/J3.png)

#### **3.7 Troubleshooting:**

(1) The display is blank or garbled: CLK/DIN are swapped or the matrix is not powered. CLK = GPIO9, DIN = GPIO8.

(2) The line sensor stops working after this experiment: the matrix and sensor share GPIO8/9. Only run one at a time.
