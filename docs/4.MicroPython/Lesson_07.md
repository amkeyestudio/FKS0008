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

After running the program, the LED turns on and off repeatedly at a steady rate. Changing the sleep time changes how fast it blinks — a longer sleep gives a slower blink. If it stays off, check the LED orientation and the pin in the code.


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

- **Pin setup**: `LED_PIN` names the GPIO; `Pin(LED_PIN, Pin.OUT)` makes it an output.
- **Blink**: `led.on()` / `led.off()` (or `value(1)` / `value(0)`) toggle the LED; `time.sleep()` holds each state. Longer sleep = slower blink.

#### **7.4 Experiment 2: Breathing Light**

##### **7.4.1 Expected Behavior:**

After running, the LED gradually brightens then fades, repeating — a breathing effect. Smaller duty steps with a short sleep make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.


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

- **PWM**: `PWM(Pin(LED_PIN), freq=...)` sets a pulse channel on the LED pin; `duty_u16()` sets brightness (0–65535).
- **Breathing**: a loop ramps the duty up then down with a short `time.sleep_ms()` per step. Smaller steps make the fade smoother.

#### **7.5 Experiment 3: Buzzer**

##### **7.5.1 Expected Behavior:**

After running, listen to the buzzer: three short beeps, about one second of silence, then seven tones in ascending order (Do–Si), half a second each. After two seconds of silence the pattern repeats. A continuous buzz means the buzzer is an active type that cannot change pitch via PWM.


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

- **Setup**: `BUZZER_PIN` names the GPIO; `PWM(Pin(BUZZER_PIN), freq=...)` drives it.
- **Tone**: the PWM frequency sets the pitch (Hz); changing `freq` plays different notes. Setting duty to 0 stops the sound. Alternating frequencies with a delay produces a melody.

#### **7.6 Experiment 4: 8×16 LED Matrix**

##### **7.6.1 Expected Behavior:**

After power-on, the 8×16 matrix displays a steady smiling face. The pattern is held by repeatedly sending the same 16-byte bitmap over the clock/data pins. If the display is blank or garbled, check CLK (GPIO9) and DIN (GPIO8).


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

##### **7.9.3 Experiment: Buzzer**

(1) No sound: the buzzer is an active type driven wrong, or the PWM pin is wrong. Check `BUZZER_PIN` and the buzzer type.

(2) The pitch is wrong: the PWM frequency sets the pitch; adjust it.

##### **7.9.4 Experiment: 8×16 LED Matrix**

(1) The display is blank or garbled: CLK/DIN are swapped or the matrix is not powered. CLK = GPIO9, DIN = GPIO8.

(2) The line sensor stops working after this experiment: the matrix and sensor share GPIO8/9. Only run one at a time.
