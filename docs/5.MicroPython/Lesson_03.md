### Lesson 3: 8×16 LED Matrix

#### **3.1 Introduction:**

![8×16 LED matrix car](./media/lesson_03.jpg)

Give the car a face. An 8×16 LED matrix displays bitmaps one column at a time over a two-wire clock/data link, turning 16 bytes into a smile, a heart, or a scrolling smile.

#### **3.2 Principle:**


![8×16 matrix column bitmaps and two-wire link](./media/pr3_matrix.png)
- **Column bitmaps**: the 8×16 matrix has 8 rows and 16 columns of LEDs. Each column is encoded by one byte (8 bits, one bit per row), so a complete picture is a 16-byte array. Changing the bytes changes the displayed shape.
- **Two-wire clock/data transfer**: `CLK` and `DIN` form a simple synchronous serial link. The sender changes the data bit while `CLK` is LOW, then pulses `CLK` HIGH to latch that bit. Sending all 16 bytes refreshes one full frame; a short `time.sleep_us(5)` between steps sets the transfer speed.
- **Shared pins**: `CLK`/`DIN` use GPIO 9/8 — the same pins as the line-tracking sensor's I2C bus. Only one peripheral can be driven at a time, so do not run the matrix and line-sensor examples simultaneously.

#### **3.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 |
| :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) |
| Battery holder ×1 | 8×16 LED Matrix ×1 |
| ![](../media/wps30.jpg) | ![](../media/wps9.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **3.4 Experiment 1: 8×16 LED Matrix**

##### **3.4.1 Expected Behavior:**

After power-on, the 8×16 matrix clears once, then cycles through three stages: a heart for 3 seconds, a smiling face for 2 seconds, and a scrolling smile driven by `Matrix_Scroll_display(smile)`. The cycle repeats continuously. If the display is blank or garbled, check CLK (GPIO9) and DIN (GPIO8).

![8×16 LED matrix demo](./media/3-1.gif)

##### **3.4.2 Test Code:**

```python
# From the pre-prepared "toolbox" (ESP32S3_4WD_Car library), grab the "magic book" specifically designed to control this development board (Keyes_ESP32S3_4WD class)
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD

# Import the "time" toolbox so we can make the program "wait" or "sleep for a while" (delays)
import time

# Create a variable named matrix, granting it superpowers to control the development board
matrix = Keyes_ESP32S3_4WD()

# Define communication pins, keeping them completely consistent with our physical wiring table
CLK_PIN = 9   # Clock pin, connects to the CLK pin on the module (conductor's baton)
DIN_PIN = 8   # Data pin, connects to the DIN pin on the module (megaphone)

# Tell the "magic book" which two pins we want to use to communicate with the 8×16 LED matrix module
matrix.Matrix_init(CLK_PIN, DIN_PIN)


# Define data for the "smile" pattern (16 bytes, corresponding to 16 columns, where each byte's 8 bits correspond to 8 rows)
# These numbers starting with 0x are the "pattern passwords" we generated in the modulus tool
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])

# Define data for the "heart" pattern
heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
    0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
])


# Initialize screen-clearing operation, sending 16 zero-bytes to turn off all lights and prevent garbled displays upon initial power-up
matrix.Matrix_display(bytes(16))       

# Main loop: makes the code run in circles, continuously repeating the following content
while True:
    # 1. Display the heart pattern for 3 seconds
    matrix.Matrix_display(heart)       # Send the "heart password" to the 8×16 LED matrix module to display a heart
    time.sleep(3)               # Make the program "sleep" for 3 seconds (during which the heart stays lit)

    # 2. Display the smile pattern for 2 seconds
    matrix.Matrix_display(smile)       # Send the "smile password" to the 8×16 LED matrix module, replacing the heart
    time.sleep(2)               # Make the program "sleep" for 2 seconds (during which the smile stays lit)

    # 3. Simple scrolling effect demonstration (calls the built-in scroll function to cyclically shift the smile data to the left)
    matrix.Matrix_Scroll_display(smile)
```

##### **3.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l3_e1_flow.png)

##### **3.4.4 Code Explanation:**

- **Interface**: the 8×16 LED matrix uses a clock/data interface; `CLK` (GPIO9) and `DIN` (GPIO8) are toggled to shift bytes in.
- **Bitmap**: the smile is 16 bytes, one per column; a helper sends each byte. Change the bytes to change the picture.
- **Timing**: a short delay between clock transitions sets the shift speed.
- **Shared pins**: GPIO8/9 are also the line sensor's I2C. Only one is active at a time — do not run both examples together.

#### **3.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Clock pin | GPIO 9 (`CLK_PIN`) |
| Data pin | GPIO 8 (`DIN_PIN`) |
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
