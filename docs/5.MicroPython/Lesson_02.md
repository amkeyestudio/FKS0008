### Lesson 2: Buzzer and Music

#### **2.1 Introduction:**

![Buzzer and music car](./media/lesson_02.jpg)

Sound is the second output channel. A passive buzzer turns an electrical frequency into a pitch, so the same board that blinked an LED can now play notes and a short melody.

#### **2.2 Principle:**


![Buzzer square-wave frequency and pitch](./media/pr2_buzzer.svg)
- **Sound from a square wave**: a passive buzzer has a diaphragm driven by an electrical oscillation. The **frequency** (Hz) determines the pitch — higher frequency means a higher note — and the time the signal stays on determines the note's duration. `car.Buzzer_play(frequency, duration)` produces this square wave for the given time.
- **Encoding a melody**: a tune is a sequence of (frequency, duration) pairs. The library provides `car.Buzzer_play_*()` helpers for individual Do–Si notes and `car.Buzzer_play_Music()` to play a melody from its note and beat tables (`HAPPY_BIRTHDAY` and `METER`).
- **Active vs passive buzzers**: a passive buzzer needs an external oscillating signal such as `car.Buzzer_play()`, so it can play different notes. An active buzzer contains its own oscillator and only sounds at one fixed pitch — if you hear a steady buzz instead of a melody, the buzzer is an active type.

#### **2.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery holder ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |

**⚠️The parts list above is for reference only — all components were already installed during the assembly steps (Chapter 2), so there is no need to disassemble the car. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **2.4 Experiment 1: Buzzer**

##### **2.4.1 Expected Behavior:**

After running, listen to the buzzer: three short beeps, about one second of silence, then seven tones in ascending order (Do–Si), half a second each. After two seconds of silence the pattern repeats. A continuous buzz means the buzzer is an active type that cannot change pitch via PWM.

##### **2.4.2 Test Code:**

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

##### **2.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l2_e1_flow.svg)

##### **2.4.4 Code Explanation:**

- **Setup**: `buzzer_pin` names the GPIO; `car.Buzzer_init(buzzer_pin)` prepares it for output.
- **Tone**: the PWM frequency sets the pitch (Hz); `car.Buzzer_play(frequency, duration)` plays one note at the given frequency and duration. Alternating frequencies with a delay produces a melody.

#### **2.5 Experiment 2: Birthday Song:**

##### **2.5.1 Expected Behavior:**

After running, the buzzer plays the full "Happy Birthday" tune, then pauses about 2 seconds and repeats. If you hear only a continuous tone, the buzzer is an active type that cannot change pitch via PWM.

![Experiment 2 demo](./media/2-2.gif)

##### **2.5.2 Test Code:**

- **Wiring check first**: the buzzer is soldered to the board — no extra wiring. Make sure the power switch is on before testing.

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

##### **2.5.3 Flowchart:**

![Birthday song flowchart](./media/l2_e2_flow.svg)

##### **2.5.4 Code Explanation:**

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
| Low 5 Sol | 392 | Mid 5 Sol | 784 | High 5 Sol | 1568 |
| Low 6 La | 440 | Mid 6 La | 880 | High 6 La | 1760 |
| Low 7 Si | 494 | Mid 7 Si | 988 | High 7 Si | 1967 |

#### **2.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Buzzer pin | GPIO 10 (onboard buzzer) |
| Note frequency | set by the `car.Buzzer_play_*()` helpers or by the `frequency` argument of `car.Buzzer_play(frequency, duration)` |
| Tone control | `car.Buzzer_init(10)` + `car.Buzzer_play(...)` |
| Beat / pause | controlled by the `METER` beat list passed to `car.Buzzer_play_Music(HAPPY_BIRTHDAY, METER)`; timing details are handled inside the library |

#### **2.7 Wiring:**

The buzzer is soldered on the development board — no external wiring is needed. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Onboard buzzer | Signal | GPIO 10 | Soldered on the board; controlled by tone / PWM |

#### **2.8 Troubleshooting:**

(1) No sound: the buzzer is an active type driven wrong, or the PWM pin is wrong. Check `BUZZER_PIN` and the buzzer type.

(2) The pitch is wrong: the PWM frequency sets the pitch; adjust it.

(3) The tune plays as one continuous beep: a passive buzzer needs PWM to change pitch — if yours is an active buzzer it cannot play notes. Check `BUZZER_PIN` is GPIO10.

(4) The melody is too fast or slow: change the 200 ms base in `Buzzer_play_Music()` in `ESP32S3_4WD_Car.py` (`meter[i] * 200`).
