### Lesson 1: LED Control

#### **1.1 Introduction:**

![LED control car](./media/lesson_01.jpg)

Start with the smallest building blocks: light an LED and fade it smoothly with PWM. Digital output and pulse-width modulation are used again in almost every later lesson.

#### **1.2 Principle:**


![PWM duty cycle and LED brightness](./media/pr1_pwm.png)
- **Digital output**: setting a GPIO HIGH (3.3 V) sources current through the current-limiting resistor and lights the LED; setting it LOW (0 V) turns the LED off. The resistor protects both the LED and the GPIO from excessive current.
- **PWM (pulse-width modulation)**: instead of holding the pin steadily HIGH, the chip switches it between HIGH and LOW very quickly. The **duty cycle** is the fraction of each period spent HIGH — 0% is off, 100% is full brightness. The eye averages the rapid pulses into a perceived brightness.
- **Bit depth and frequency**: `PWM(Pin(11), freq=1000)` uses `duty_u16()` from 0 to 65535 at 1000 Hz. A frequency high enough to be invisible (around 1 kHz) makes the fade look smooth instead of flickering.

#### **1.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 |
| :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) |
| Battery holder ×1 | Red LED Module ×1 |
| ![](../media/wps30.jpg) | ![](../media/wps8.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **1.4 Experiment 1: Lighting Up an LED**

##### **1.4.1 Expected Behavior:**

After running the program, the LED turns on and off repeatedly at a steady rate. Changing the sleep time changes how fast it blinks — a longer sleep gives a slower blink. If it stays off, check the LED orientation and the pin in the code.

![LED lighting demo](./media/1-1.gif)

##### **1.4.2 Test Code:**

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

##### **1.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l1_e1_flow.png)

##### **1.4.4 Code Explanation:**

- **Pin setup**: `led = Pin(11, Pin.OUT)` makes GPIO11 an output.
- **Blink**: `led.on()` / `led.off()` (or `value(1)` / `value(0)`) toggle the LED; `time.sleep()` holds each state. Longer sleep = slower blink.

#### **1.5 Experiment 2: Breathing Light**

##### **1.5.1 Expected Behavior:**

After running, the LED gradually brightens then fades, repeating — a breathing effect. Smaller duty steps with a short sleep make the fade smoother. If it stays fully on or off, check the PWM pin and the duty ramp.

![Breathing light demo](./media/1-2.gif)

##### **1.5.2 Test Code:**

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

##### **1.5.3 Flowchart:**

![Experiment 2 flowchart](./media/l1_e2_flow.png)

##### **1.5.4 Code Explanation:**

- **PWM**: `led = PWM(Pin(11), freq=1000)` sets a pulse channel on GPIO11; `duty_u16()` sets brightness (0–65535).
- **Breathing**: a loop ramps the duty up then down with a short `time.sleep_ms()` per step. Smaller steps make the fade smoother.

#### **1.6 Parameters:**

| Item | Parameter |
| --- | --- |
| LED pin | GPIO 11; `value(1)` lights the LED, `value(0)` turns it off |
| Blink interval | 1000 ms on / 1000 ms off |
| PWM brightness | `PWM(Pin(11), freq=1000)` + `duty_u16`: 0–65535 |

#### **1.7 Wiring:**

All modules are pre-wired during assembly. This table is the reference for checking a fault. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Red LED module | Signal | GPIO 11 | `value(1)` = on, `value(0)` = off; PWM-capable |

- **GPIO 11 is shared**: the gripper servo uses GPIO 11 after assembly. For this lesson, disconnect the gripper servo from GPIO 11 and connect the Red LED module there instead; reconnect the gripper from Lesson 8 onward.

:::{admonition} Warning
:class: warning
The diagrams below show each component's wiring individually as a reference for pin order and ports; the car is already assembled, so use them to check connections rather than rewiring the whole car.
:::


![](./media/image-20260918085332631.png)

#### **1.8 Troubleshooting:**

(1) The LED does not light: it is inserted backwards (long leg is +), or the pin does not match the code. Check the LED orientation and GPIO11.

(2) The LED stays fully on or off: the PWM pin is wrong, or the duty is not ramping. Confirm the PWM is on the LED pin and the loop changes `duty_u16()`.

(3) The fade is jerky: use smaller duty steps and a shorter sleep.
