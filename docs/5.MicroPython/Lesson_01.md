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

After running the program, the LED turns on and off repeatedly at a steady rate. Changing the sleep time changes how fast it blinks — a longer sleep gives a slower blink. If it stays off, check the LED orientation and the pin in the code.

![LED lighting demo](./media/1-1.gif)

##### **1.3.2 Test Code:**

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

##### **1.3.3 Flowchart:**

![Experiment 1 flowchart](./media/l1_e1_flow.svg)

##### **1.3.4 Code Explanation:**

- **Pin setup**: `LED_PIN` names the GPIO; `Pin(LED_PIN, Pin.OUT)` makes it an output.
- **Blink**: `led.on()` / `led.off()` (or `value(1)` / `value(0)`) toggle the LED; `time.sleep()` holds each state. Longer sleep = slower blink.

#### **1.4 Experiment 2: Breathing Light**

##### **1.4.1 Expected Behavior:**

After running, the LED gradually brightens then fades, repeating — a breathing effect. Smaller duty steps with a short sleep make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.

![Breathing light demo](./media/1-2.gif)

##### **1.4.2 Test Code:**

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

##### **1.4.3 Flowchart:**

![Experiment 2 flowchart](./media/l1_e2_flow.svg)

##### **1.4.4 Code Explanation:**

- **PWM**: `PWM(Pin(LED_PIN), freq=...)` sets a pulse channel on the LED pin; `duty_u16()` sets brightness (0–65535).
- **Breathing**: a loop ramps the duty up then down with a short `time.sleep_ms()` per step. Smaller steps make the fade smoother.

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



(1) The LED stays fully on or off: the PWM pin is wrong, or the duty is not ramping. Confirm the PWM is on the LED pin and the loop changes `duty_u16()`.

(2) The fade is jerky: use smaller duty steps and a shorter sleep.
