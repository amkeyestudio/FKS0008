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

After running the program, the LED turns on and off repeatedly at a steady rate. Changing the sleep time changes how fast it blinks — a longer sleep gives a slower blink. If it stays off, check the LED orientation and the pin in the code.

![LED lighting demo](./media/7-1.gif)

##### **7.3.2 Test Code:**

Code file: `MicroPython_Resource/codes/Lesson_07_Basic_Components/1_Lighting_Up_an_LED/1_Lighting_Up_an_LED.py`.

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

- **Pin setup**: `LED_PIN` names the GPIO; `Pin(LED_PIN, Pin.OUT)` makes it an output.
- **Blink**: `led.on()` / `led.off()` (or `value(1)` / `value(0)`) toggle the LED; `time.sleep()` holds each state. Longer sleep = slower blink.

#### **7.4 Experiment 2: Breathing Light**

##### **7.4.1 Expected Behavior:**

After running, the LED gradually brightens then fades, repeating — a breathing effect. Smaller duty steps with a short sleep make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.

![Breathing light demo](./media/7-2.gif)

##### **7.4.2 Test Code:**

Code file: `MicroPython_Resource/codes/Lesson_07_Basic_Components/2_Breathing_Light/2_Breathing_Light.py`.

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

- **PWM**: `PWM(Pin(LED_PIN), freq=...)` sets a pulse channel on the LED pin; `duty_u16()` sets brightness (0–65535).
- **Breathing**: a loop ramps the duty up then down with a short `time.sleep_ms()` per step. Smaller steps make the fade smoother.

#### **7.5 Experiment 3: Birthday Song:**

##### **7.5.1 Expected Behavior:**

After running, the buzzer plays the full "Happy Birthday" tune, then pauses about 2 seconds and repeats. If you hear only a continuous tone, the buzzer is an active type that cannot change pitch via PWM.

![Experiment 3 demo](./media/7-3.gif)

##### **7.5.2 Test Code:**

- **Wiring check first**: the buzzer is soldered to the board — no extra wiring. Make sure the power switch is on before testing.

Code file: `MicroPython_Resource/codes/Lesson_07_Basic_Components/3_Birthday_Song/3_Birthday_Song.py`.

```python
# Import the "control toolbox" written specifically for this car development board
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the "time" toolbox for delays
import time

# Create an object named car to wake up the development board
car = Keyes_ESP32S3_4WD()

# Define the buzzer control pin as IO10, because the buzzer is soldered to this pin
BUZZER_PIN = 10

# Initialize the onboard buzzer, preparing pin 10 to output control signals
car.Buzzer_init(BUZZER_PIN)


# Define a list (which can be thought of as a row of boxes) containing the note indices for "Happy Birthday"
# Numbers represent Do=1, Re=2, Mi=3... These numbers correspond to the preset scale positions in the underlying library
HAPPY_BIRTHDAY = [
    5, 5, 6, 5, 8, 7,       # Wish you a happy birthday
    5, 5, 6, 5, 9, 8,       # Wish you a happy birthday
    5, 5, 12, 10, 8, 7, 6,  # Wish you a happy birthday (climactic part)
    11, 11, 10, 8, 9, 8     # Wish you a happy birthday
]

# Define a list containing the beat length (duration of the sound) corresponding to each note
# Values represent relative beat lengths, where the base beat is 200ms (0.2 seconds), e.g., 2 means 400ms
METER = [
    1, 1, 2, 2, 2, 4,       # Duration corresponding to the first phrase
    1, 1, 2, 2, 2, 4,       # Duration corresponding to the second phrase
    1, 1, 2, 2, 2, 2, 2,    # Duration corresponding to the third phrase
    1, 1, 2, 2, 2, 4        # Duration corresponding to the fourth phrase
]

# Start an infinite loop to keep playing the song
while True:
    # Call the underlying encapsulated music playback function, passing the note list and meter list to it for automatic performance
    car.Buzzer_play_Music(HAPPY_BIRTHDAY,METER)
    # After the entire song finishes playing, pause the program for 2000 milliseconds (2 seconds) before looping to play it again
    time.sleep_ms(2000)
        
```


##### **7.5.3 Flowchart:**

![Birthday song flowchart](./media/l7_e3_flow.svg)

##### **7.5.4 Code Explanation:**

- **Score arrays**: `HAPPY_BIRTHDAY` stores note indices (Do = 1) and `METER` stores relative beat lengths; together they encode the melody.
- **Playback**: `car.Buzzer_init(10)` prepares the on-board buzzer; `car.Buzzer_play_Music(HAPPY_BIRTHDAY, METER)` plays the whole score through the library.
- **Repeat**: `time.sleep_ms(2000)` pauses 2 seconds after the song, then `while True` plays it again. Edit `HAPPY_BIRTHDAY` to play a different tune.

**Finding the pitch frequencies from numbered musical notation:**

![Happy Birthday Numbered Musical Notation: Shows notes and beats of the song](./media/8698e8ed66a48a70d21d9acca4e191d2.png)

In numbered notation, dots below the numbers indicate low pitch, no dots indicate medium pitch, and dots above indicate high pitch.

![Low, Medium, and High Pitch Frequency Comparison Chart: Shows frequency values corresponding to different pitches](./media/20230321145807.jpg)

Use the chart above to identify the pitch, then find the corresponding frequency:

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

Code file: `MicroPython_Resource/codes/Lesson_07_Basic_Components/4_8x16_LED_Matrix/4_8x16_LED_Matrix.py`.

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

- **Interface**: the dot matrix uses a clock/data interface; `CLK` (GPIO9) and `DIN` (GPIO8) are toggled to shift bytes in.
- **Bitmap**: the smile is 16 bytes, one per column; a helper sends each byte. Change the bytes to change the picture.
- **Timing**: a short delay between clock transitions sets the shift speed.
- **Shared pins**: GPIO8/9 are also the line sensor's I2C. Only one is active at a time — do not run both examples together.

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

(1) The LED stays fully on or off: the PWM pin is wrong, or the duty is not ramping. Confirm the PWM is on the LED pin and the loop changes `duty_u16()`.

(2) The fade is jerky: use smaller duty steps and a shorter sleep.

##### **7.9.3 Experiment: Birthday Song**

(1) The tune plays as one continuous beep: a passive buzzer needs PWM to change pitch — if yours is an active buzzer it cannot play notes. Check `BUZZER_PIN` is GPIO10.

(2) The melody is too fast or slow: increase or decrease the `0.2` s base in the playback delay.

##### **7.9.4 Experiment: 8×16 LED Matrix**

(1) The display is blank or garbled: CLK/DIN are swapped or the matrix is not powered. CLK = GPIO9, DIN = GPIO8.

(2) The line sensor stops working after this experiment: the matrix and sensor share GPIO8/9. Only run one at a time.
