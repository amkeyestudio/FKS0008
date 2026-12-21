### Lesson 7: Basic Components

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

Upload the sketch and observe the car's movement and the serial output.

##### **7.3.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# Import the Pin class from the machine module, used for controlling GPIO pin input and output
from machine import Pin
# Import the time module, used to implement program delay functions
import time

# Create an LED control object, specify connection to GPIO11 (i.e., io11), and set it to output mode (Pin.OUT)
led = Pin(11, Pin.OUT)

# Use an infinite loop to make the LED blink continuously
while True:
    # Set GPIO11 to high level (1) to light up the LED 
    # (Note: If your module lights up on a low level, change 1 here to 0)
    led.value(1)
    # Keep the current lit state for 1 second
    time.sleep(1)
    
    # Set GPIO11 to low level (0) to turn off the LED 
    # (Note: If it is a low-level lighting module, change 0 here to 1)
    led.value(0)
    # Keep the current off state for 1 second
    time.sleep(1)
```

##### **7.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l7_e1_flow.svg)

##### **7.3.4 Code Explanation:**

To help you better understand how the code works, we will break down the above program section by section:

1.  **`from machine import Pin`**:
    `machine` is a module in MicroPython used to access underlying hardware resources. The `Pin` class is specifically used to configure and control the input/output pins (GPIO) of the microcontroller.
2.  **`import time`**:
    Imports the time module so that we can use the `time.sleep()` function to pause program execution for a specified amount of time.
3.  **`led = Pin(11, Pin.OUT)`**:
    This line of code instantiates an object named `led`. It tells the development board: "I want to use pin numbered 11 (io11) and use it as an output terminal (`Pin.OUT`)".
4.  **`while True:`**:
    This is an infinite loop. In embedded development, the main program usually needs to run continuously without exiting, so `while True:` is used to make the internal code repeat forever.
5.  **`led.value(1)` and `led.value(0)`**:
    The `value()` method is used to set the level state of the pin. Passing `1` represents outputting a high level (3.3V), and passing `0` represents outputting a low level (0V).
6.  **`time.sleep(1)`**:
    Pauses the program for 1 second. Without these two delay lines, the code would complete an on-off cycle within a few milliseconds, and the human eye would not be able to perceive the blinking at all.


#### **7.4 Experiment 2: Breathing Light**

##### **7.4.1 Expected Behavior:**

Congratulations! When you click the "Upload" button and wait for the progress bar to finish, the magic happens:

1.  **Visual Observation**: The red LED connected to the io11 pin doesn't turn on abruptly; instead, starting from being completely off, it gently and evenly brightens.
2.  **Peak Reached**: The LED slowly brightens until it reaches its maximum state, staying there for a split second (200 milliseconds).
3.  **Gradual Extinction**: Next, it begins to gently and evenly dim until it turns off completely.
4.  **Continuous Loop**: This process continues repeatedly, just like steady breathing in your sleep—inhaling and exhaling with great rhythm.

**How to judge success?**

*   The LED transitions smoothly from dark to bright, and then from bright to dark, with no obvious stepping or flickering.
*   The breathing rhythm is uniform, and the pause times at full brightness and full darkness are consistent.
*   If the light changes very harshly, or stays constantly on/off, please check whether the code has been completely uploaded.

##### **7.4.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# Import the Pin and PWM classes from the machine module; Pin is used to specify pins, and PWM is used to output adjustable-brightness pulses
from machine import Pin, PWM
# Import the time module to control the delay speed of the breathing light
import time

# Create a PWM object using GPIO11, with the frequency set to 1000Hz (higher frequency reduces LED flicker perception)
led = PWM(Pin(11), freq=1000)
# Set the duty cycle to 0, starting in the off state (duty cycle range is 0~65535, where 0 is darkest and 65535 is brightest)
led.duty_u16(0)

# Infinite loop to keep the breathing light running continuously
while True:
    # Brightening loop: Duty cycle starts from 0, increasing by 256 each time until close to 65535
    for duty in range(0, 65536, 256):
        # Write the current duty cycle to PWM to control LED brightness
        led.duty_u16(duty)
        # Delay for 5 milliseconds; larger values make the breathing slower, smaller values make it faster
        time.sleep_ms(5)

    # Ensure the maximum brightness of 65535 is reached
    led.duty_u16(65535)
    # Maintain full brightness state for 200 milliseconds
    time.sleep_ms(200)

    # Dimming loop: Duty cycle starts from 65535, decreasing by 256 each time until close to 0
    for duty in range(65535, -1, -256):
        # Write the current duty cycle to PWM to control LED brightness
        led.duty_u16(duty)
        # Delay for 5 milliseconds, keeping the same speed as the brightening phase
        time.sleep_ms(5)

    # Ensure the minimum brightness of 0 is reached, completely turning off
    led.duty_u16(0)
    # Maintain fully off state for 200 milliseconds
    time.sleep_ms(200)
```

##### **7.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l7_e2_flow.svg)

##### **7.4.4 Code Explanation:**

To help you understand how the code works more clearly, we will break down the key parts in detail:

*   `from machine import Pin, PWM`: Imports the hardware control library. `Pin` is used to configure input and output modes for pins, and `PWM` is used to generate pulse width modulation signals on specified pins.
*   `led = PWM(Pin(11), freq=1000)`: Initializes physical pin 11 as a PWM output mode and sets the PWM signal frequency to 1000Hz. This frequency is high enough that the human eye cannot perceive any flicker.
*   `led.duty_u16(0)`: Sets the initial duty cycle to 0. `duty_u16` means using a 16-bit unsigned integer to set the duty cycle, ranging from 0 to 65535. 0 represents completely off.
*   `for duty in range(0, 65536, 256)`: This is a brightening loop. The `range` function generates a sequence of numbers from 0 to 65535 with a step size of 256. This means the duty cycle will gradually increase in 256 steps, making the brightness change smoother.
*   `time.sleep_ms(5)`: Pauses for 5 milliseconds after each change in the duty cycle. This delay determines the "breathing" speed. Without a delay, the brightness change would happen instantaneously, and the human eye wouldn't see the gradient effect.
*   `for duty in range(65535, -1, -256)`: This is a dimming loop. A step size of -256 means the duty cycle gradually decreases from the maximum value down to 0.


#### **7.5 Experiment 3: Buzzer**

##### **7.5.1 Expected Behavior:**

After successfully uploading the code, please carefully observe and listen:

1.  **Alarm Stage**: You will hear the buzzer make three short, sharp "Beep! Beep! Beep!" sounds, with a brief pause between each sound. This is just like a fire alarm.
2.  **Rest Stage**: After the alarm ends, it will be quiet for about 1 second.
3.  **Music Stage**: Next, the buzzer will emit seven tones in sequence, from low to high: Do, Re, Mi, Fa, Sol, La, Si. Each note lasts for about half a second, sounding like a small piano testing its keys.
4.  **Loop**: After playing the scale, it will be quiet for 2 seconds, and then loop again starting from the alarm sound.

If you hear a continuous long sound "Beep————" instead of a rhythmic sound, please check whether the code was uploaded successfully or whether the buzzer module is an active buzzer (active buzzers cannot change their pitch by changing the PWM frequency; they can only be turned on and off).

##### **7.5.2 Test Code:**

Code file: see the resource pack for this lesson's source.

```python
# Import the "control toolbox" written specifically for this car development board, which encapsulates ready-made commands for controlling hardware such as the buzzer
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the "time" toolbox, used to make the program wait (delay) to control the rhythm of the sound
import time

# Create an object named car, which is equivalent to waking up our development board car, ready to receive commands
car = Keyes_ESP32S3_4WD()

# Define a variable buzzer_pin, telling the program that the buzzer is connected to pin number 10 (IO10)
buzzer_pin = 10

# Initialize the onboard buzzer, preparing the development board to send control signals to the buzzer through pin 10
car.Buzzer_init(buzzer_pin)

# Start an infinite loop, making the code below repeat continuously until you manually stop the program
while True:
    
    # Print a prompt line of text "Playing Alarm..." on the computer, making it easy for you to know which step the program is running
    print("Playing Alarm...")
    # 1. Alarm stage: emit a short, sharp "beep-beep-beep" sound
    # Use a for loop to make i go from 0 to 2, executing a total of 3 iterations
    for i in range(3):
        # Call the play command: set frequency to 1000Hz (sharp sound), continuous sound duration 200 milliseconds (0.2 seconds)
        car.Buzzer_play(1000, 200)
        # Pause the program for 200 milliseconds to form the pause interval between "beeps"
        time.sleep_ms(200)

    # 2. Rest stage
    # Print the prompt text "Resting..." on the computer, indicating that the alarm has ended and rest begins
    print("Resting...")
    # Pause the program quietly for 1000 milliseconds (which is 1 second); during this time, the buzzer does not sound
    time.sleep_ms(1000)

    # 3. Music stage: play the Do-Re-Mi-Fa-Sol-La-Si scale
    # Print the prompt text "Playing Scale..." on the computer, indicating the start of playing the scale
    print("Playing Scale...")
    # Call the ready-made function to play low Do (frequency about 262Hz)
    car.Buzzer_play_Do()  # Low Do
    # Call the ready-made function to play low Re (frequency about 294Hz)
    car.Buzzer_play_Re()  # Low Re
    # Call the ready-made function to play low Mi (frequency about 330Hz)
    car.Buzzer_play_Mi()  # Low Mi
    # Call the ready-made function to play low Fa (frequency about 349Hz)
    car.Buzzer_play_Fa()  # Low Fa
    # Call the ready-made function to play low Sol (frequency about 392Hz)
    car.Buzzer_play_Sol() # Low Sol
    # Call the ready-made function to play low La (frequency about 440Hz)
    car.Buzzer_play_La()  # Low La
    # Call the ready-made function to play low Si (frequency about 494Hz)
    car.Buzzer_play_Si()  # Low Si

    # 4. Long rest before looping
    # Pause the program quietly for 2000 milliseconds (which is 2 seconds), preparing to restart the next round of the loop
    time.sleep_ms(2000)
```

##### **7.5.3 Flowchart:**

![Experiment 3 flowchart](./media/l7_e3_flow.svg)

##### **7.5.4 Code Explanation:**

To help you better understand the above code, let's break down the key parts in detail:

1.  **Import Modules**: Import the `ESP32S3_4WD_Car` module, which contains the "shortcuts" written by the manufacturer for controlling the buzzer; import the `time` module for precise time delays (to give the sound rhythm).
2.  **Hardware Initialization**: Define the buzzer pin as IO10 and call `Buzzer_init` to create the control object. Initially, the duty cycle is set to 0 internally to ensure the buzzer won't accidentally make a sound and startle you when the program first boots up.
3.  **Encapsulated Playback Function**: In the underlying library, the manufacturer has already packaged complex operations like "setting frequency, setting duty cycle, and delaying" into a function called `Buzzer_play`. We only need to tell it the "pitch (frequency)" and "duration," and it will automatically generate the sound for us, greatly simplifying the code. This is what we call "standing on the shoulders of giants."
4.  **Main Loop Logic**:
    *   **Alarm Stage**: Loop 3 times, playing a high-frequency sound of 1000Hz for 200ms each time, followed by a 200ms pause, simulating a rapid alarm sound.
    *   **Rest Stage**: Mute for 1000ms (1 second).
    *   **Music Stage**: Sequentially call `Buzzer_play_XX` to play the 7 standard frequencies of the C major scale (Do to Si), with the duration of each note automatically controlled by the library function (usually about 500ms).
    *   **Long Rest**: After muting for 2000ms (2 seconds), because of the `while True` loop, the program returns to the beginning and restarts the next round of the loop.


#### **7.6 Experiment 4: 8×16 LED Matrix**

##### **7.6.1 Expected Behavior:**

Upload the sketch and observe the car's movement and the serial output.

##### **7.6.2 Test Code:**

Code file: see the resource pack for this lesson's source.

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

# Tell the "magic book" which two pins we want to use to communicate with the dot matrix module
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
    matrix.Matrix_display(heart)       # Send the "heart password" to the dot matrix module to display a heart
    time.sleep(3)               # Make the program "sleep" for 3 seconds (during which the heart stays lit)

    # 2. Display the smile pattern for 2 seconds
    matrix.Matrix_display(smile)       # Send the "smile password" to the dot matrix module, replacing the heart
    time.sleep(2)               # Make the program "sleep" for 2 seconds (during which the smile stays lit)

    # 3. Simple scrolling effect demonstration (calls the built-in scroll function to cyclically shift the smile data to the left)
    matrix.Matrix_Scroll_display(smile)
```

##### **7.6.3 Flowchart:**

![Experiment 4 flowchart](./media/l7_e4_flow.svg)

##### **7.6.4 Code Explanation:**

To help everyone thoroughly understand how the code works, let's break down the code above and explain it in plain terms:

1.  **"Seeking Helpers" Stage (Importing Modules)**:
    *   `from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD`: This line of code means going to the "big warehouse" named `ESP32S3_4WD_Car` to fetch the "control tool" called `Keyes_ESP32S3_4WD` for our use. Since the code controlling the underlying hardware is very complex and has already been written by our predecessors, we can just adopt the "take-and-use" approach.
    *   `import time`: Bringing in the "time management" tool. Without it, the code would execute faster than lightning, and we wouldn't be able to see the changes on the screen at all. With it, we can make the program "pause" for a moment.

2.  **"Establishing Connection" Stage (Initialization)**:
    *   `matrix = Keyes_ESP32S3_4WD()`: Giving this control tool a short code name `matrix`, making it convenient to call later.
    *   `CLK_PIN = 9` and `DIN_PIN = 8`: Telling the program that our "conductor's baton" is connected to pin 9, and the "messenger" is connected to pin 8.
    *   `matrix.Matrix_init(...)`: Formally activating the control tool and telling it: "Hey, get ready to chat with the dot matrix module using pins 9 and 8!"

3.  **"Preparing the Draft" Stage (Defining Data)**:
    *   `smile = bytes([...])` and `heart = bytes([...])`: Storing the "digital passwords" obtained from our dot-matrix encoding tool into variables. `bytes` is a data type specifically used to store such numbers from 0 to 255. The data for each column is packed into a single byte (8 bits), and 16 columns make 16 bytes.

4.  **"Cleaning the Canvas" Stage (Clearing the Screen)**:
    *   `matrix.Matrix_display(bytes(16))`: `bytes(16)` generates 16 `0`s. Sending 16 zeros to the dot matrix means "turning off all lights from column 1 to column 16." This ensures that the screen is clean every time we run the program.

5.  **"Start the Show" Stage (Main Loop)**:
    *   `while True:`: This is an "infinite loop", meaning "as long as the development board is powered on, keep executing the code below continuously."
    *   `matrix.Matrix_display(heart)`: Sending the heart password over, and the screen instantly turns into a heart shape.
    *   `time.sleep(3)`: Pausing the program for 3 seconds. Note that during the pause, the heart on the screen **stays lit continuously** because the dot matrix module has internal "memory" (video memory), eliminating the need for the development board to send signals constantly.
    *   `matrix.Matrix_display(smile)`: Sending the smile password over, overwriting the heart.
    *   `matrix.Matrix_Scroll_display(smile)`: This is an advanced function that internally shifts the smile data to the left bit by bit. Combined with delays, it creates the "scrolling left" animation effect we see.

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

(1) The LED does not light up at all

*   **Troubleshooting Steps**:
    1.  Check the wiring: Confirm that VCC is connected to 5V, GND is connected to GND, and the signal wire S is indeed connected to io11, with no loose jumper wires.
    2.  Check the code: Confirm that the code has been successfully uploaded and is running (running status is displayed in Thonny).

    3.  Level logic: Some LED modules are designed as "active low" (lights up on low level). Try changing `led.value(1)` in the code to `led.value(0)`, and `led.value(0)` to `led.value(1)`, then run it again.
    4.  Hardware damage: If everything above is normal, the LED module itself might be damaged. You can try replacing the module or testing it on a different pin.

(2) The LED stays constantly on (or constantly off) and does not blink

*   **Troubleshooting Steps**:
    1.  Check the loop structure: Confirm that `while True:` is spelled correctly and that the code underneath is properly indented (Python is very strict about indentation).
    2.  Check the delay function: Confirm that `time.sleep(1)` is not commented out and is spelled correctly.
    3.  Check the running status: Click the "Stop" button in Thonny to see if the LED stops blinking. If it stops, it means the code logic might be stuck somewhere, or the uploaded code is not the latest version.

(3) Failed to upload code

*   **Troubleshooting Steps**:
    1.  Check the data cable: Make sure you are using a Type-C cable that **supports data transfer**. Some cheap or charging-only cables only supply power and cannot transmit data.
    2.  Check the serial port settings: In the bottom right corner of Thonny, confirm that the selected serial port (COM port or `/dev/ttyUSBx`) and interpreter (`MicroPython (ESP32)`) are correct.
    3.  Enter download mode: If you still cannot upload, press and hold the `BOOT` button on the development board, then briefly press the `RST` (reset) button. Release `RST` first and then release `BOOT` to let the board enter download mode, and then try uploading again.

(4) The serial monitor (REPL) shows garbled text or is unresponsive

*   **Troubleshooting Steps**:
    1.  Restart the interpreter: Click the "Stop" button in Thonny, and then click "Run" to reload the interpreter.
    2.  Check the baud rate: Although the default baud rate for MicroPython REPL is usually 115200, if you are using custom serial prints, make sure the baud rate setting in the bottom right corner of Thonny matches the initialization in your code.
    3.  Hardware interference: Check whether the wiring is firm, especially whether the GND is common (shared) and the power supply is stable.

##### **7.9.2 Experiment: Breathing Light**

(1) The LED light does not turn on at all

*   **Cause**: There might be a loose connection, or the LED's positive and negative terminals might be reversed.
*   **Solution**: First, check if the jumper wires are plugged in tightly. Then, check the wire sequence of the LED module (since LEDs have polarity, reversing them prevents current flow). Ensure that the signal wire S is connected to io11, power V to VCC, and ground G to GND.

(2) The LED light is very bright, but has no "breathing" effect, staying constantly on

*   **Cause**: The step size of the duty cycle change might be too large, or the delay time too short, making it hard for the human eye to distinguish the brightness transition; or the code failed to enter the loop correctly.
*   **Solution**: Check the `range` step size (e.g., 256) and `time.sleep_ms` delay (e.g., 5) in the code. If the step size is too large, reduce it (e.g., to 128 or 64); if the delay is too short, increase it appropriately (e.g., 10 ms or 20 ms).

(3) The LED light flickers severely, resembling a disco ball

*   **Cause**: The PWM frequency is set too low, allowing the human eye to perceive the flashing on and off of the light.
*   **Solution**: Increase the PWM frequency in the code. Change `freq=1000` to `freq=5000` or higher (e.g., 10000). Usually, when the frequency is greater than 100Hz, the human eye will not perceive flickering.

(4) An error occurs when uploading the code

*   **Cause**: The development board might not be properly connected, the wrong serial port might be selected, or the MicroPython firmware might not be flashed correctly.
*   **Solution**:
    1. Check whether the USB cable supports data transmission (some cheap cables only support charging).
    2. Check whether the correct COM port is selected in the programming software.
    3. Ensure that the MicroPython firmware has been successfully flashed onto the development board and that it is operating normally.

##### **7.9.3 Experiment: Buzzer**

When beginners make hardware produce sound for the first time, they are bound to encounter a few minor setbacks. Don't worry, here are the most common pitfalls and their solutions:

**Error 1: The buzzer emits a continuous, single long tone with no rhythm changes**

*   **Cause Analysis**:
    1.  You may have mistakenly used an **active buzzer**. An active buzzer has a built-in oscillating source, meaning it will emit a long tone at a fixed frequency as soon as power is applied, and it cannot change tones or rhythms through code.
    2.  The delay in the code is not set correctly, or the duty cycle is not zeroed out, causing the buzzer to sound continuously without "pause" intervals.
*   **Solution**: Please confirm that you are using a **passive buzzer** (the expansion board included with this lesson has a passive one built-in, which is usually fine). Also, check the code to ensure that there is a mute operation after playing each note (handled by the underlying library) as well as a `time.sleep_ms()` delay operation.

**Error 2: No sound at all**

*   **Cause Analysis**: You may not have turned on the power switch of the expansion board, or the expansion board is not powered. Because the buzzer is integrated into the expansion board, its power supply is handled by the expansion board. Naturally, it won't make a sound without power.
*   **Solution**: Connect an external DC power supply and turn on the physical switch on the expansion board, or make sure the Type-C power cable is plugged in securely and supplying power properly.

**Error 3: The buzzer stops working after changing the pin number in the code**

*   **Cause Analysis**: Our buzzer is directly soldered and integrated onto the expansion board at the factory, and its hardware wiring is permanently fixed to the "IO10" pin of the main control board. If you change `10` to `11` in the code, the program will look for the buzzer on pin 11, which naturally won't work.
*   **Solution**: Ensure that the pin defined in the code is `10` (`BUZZER_PIN = 10`), and keep the main control board properly plugged into the expansion board.

**Error 4: The sound is extremely quiet, or there is audio distortion**

*   **Cause Analysis**: A quiet sound may be caused by insufficient power supply; audio distortion might be due to the frequency setting exceeding the physical tolerance range of the buzzer, or an improper duty cycle setting.
*   **Solution**: Make sure to use an original or adequately powered power adapter. If there is distortion, check whether the frequency parameter in the code is within a reasonable range (usually between 200Hz - 2000Hz for the best listening experience).

**Safety and Operation Tips:**

*   Do not allow the buzzer to work continuously at maximum volume for a long time (such as looping without a break) to avoid overheating and damaging the module.
*   Although the buzzer's working voltage is very low (usually 3.3V or 5V), it is very important to develop the good habit of "powering off before wiring or modifying wires" to protect your ESP32-S3 Pro development board from accidental short circuits.
*   If you are sensitive to sound, it is recommended to gently cover the buzzer with your hand during early experiments, or lower the sounding frequency in the code to protect your hearing.

Congratulations on completing this lesson! You have successfully made a cold circuit board sing a pleasant song, taking a very interesting step into embedded development. Keep your curiosity alive, and see you in the next lesson!

##### **7.9.4 Experiment: 8×16 LED Matrix**

No common issues reported.

