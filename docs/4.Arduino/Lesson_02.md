### Lesson 2: Buzzer and Music

#### **2.1 Introduction:**

![Buzzer and music car](./media/lesson_02.jpg)

Sound is the second output channel. A passive buzzer turns an electrical frequency into a pitch, so the same board that blinked an LED can now play notes and a short melody.

#### **2.2 Principle:**


![Buzzer square-wave frequency and pitch](./media/pr2_buzzer.svg)
- **Sound from a square wave**: a passive buzzer has a diaphragm driven by an electrical oscillation. The **frequency** (Hz) determines the pitch — higher frequency means a higher note — and the time the signal stays on determines the note's duration. `tone()` produces this square wave; `noTone()` stops it.
- **Encoding a melody**: a tune is a sequence of (frequency, duration) pairs. `doremi[]` maps numbered musical notation (Do–Si in three octaves) to frequencies, `happybirthday[]` stores the note indices, and `meter[]` × 200 ms sets each beat length.
- **Active vs passive buzzers**: a passive buzzer needs an external oscillating signal such as `tone()`, so it can play different notes. An active buzzer contains its own oscillator and only sounds at one fixed pitch — if you hear a steady buzz instead of a melody, the buzzer is an active type.

#### **2.3 Parts List:**

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | Battery case ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/wps30.jpg) |

**⚠️Everything above is already fitted after assembly. The table is for reference only — nothing needs to be removed. Batteries are supplied by the user. For the complete kit, see the parts list in Section 1.4.**

#### **2.4 Experiment 1: Buzzer**

##### **2.4.1 Expected Behavior:**

After uploading, listen to the buzzer:

1. Three short beeps, each with a brief pause.
2. About one second of silence.
3. Seven tones in ascending order (Do–Si), half a second each.
4. Two seconds of silence, then the pattern repeats.

If you hear a continuous buzz instead of distinct tones, the buzzer may be an active type (which cannot change pitch via `tone()`). The Serial Monitor at **115200** prints the current stage.

##### **2.4.2 Test Code:**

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

##### **2.4.3 Flowchart:**

![Experiment 1 flowchart](./media/l2_e1_flow.svg)

##### **2.4.4 Code Explanation:**

- **Pin setup**: `buzzerPin` names the GPIO; `pinMode(..., OUTPUT)` configures it.
- **Tone**: `tone(buzzerPin, frequency)` drives the buzzer at a given pitch (Hz); higher frequency = higher note. `noTone()` stops it. Alternating tones with `delay()` produces a simple melody.

#### **2.5 Experiment 2: Birthday Song:**

##### **2.5.1 Expected Behavior:**

After uploading, the buzzer plays "Happy Birthday" in a loop: 25 notes with the rhythm held for about 0.2–0.8 s each, then a short pause before the tune repeats. If you hear only a continuous tone, the buzzer is an active type that cannot change pitch via `tone()`.

![Experiment 2 demo](./media/2-2.gif)

##### **2.5.2 Test Code:**

- **Wiring check first**: the buzzer is soldered to the board — no extra wiring. Make sure the power switch is on before testing.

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

##### **2.5.3 Flowchart:**

![Birthday song flowchart](./media/l2_e2_flow.svg)

##### **2.5.4 Code Explanation:**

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

#### **2.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Buzzer pin | GPIO 10 (onboard buzzer) |
| Note frequency | `doremi[]`: 262–494 Hz (low), 523–988 Hz (medium), 1047–1967 Hz (high) |
| Tone control | Arduino `tone(pin, frequency)` / `noTone(pin)`; MicroPython `car.Buzzer_init(10)` + `car.Buzzer_play(...)` |
| Beat / pause | Base beat 200 ms (`meter[i] * 200`), 20 ms gap between notes, 2000 ms pause before looping |

#### **2.7 Wiring:**

The buzzer is soldered on the development board — no external wiring is needed. **Power off before touching any wire.**

| Module | Module pin | ESP32S3 Pro pin | Note |
| :-- | :-- | :-- | :-- |
| Onboard buzzer | Signal | GPIO 10 | Soldered on the board; controlled by tone / PWM |

#### **2.8 Troubleshooting:**

(1) No sound: the buzzer is an active type driven wrong, or `tone()` uses the wrong pin. Check `BUZZER_PIN` and the buzzer type.

(2) The pitch is wrong: the frequency argument in `tone()` controls pitch; adjust it.

(1) The tune plays as one continuous beep: a passive buzzer needs `tone()` to change pitch — if yours is an active buzzer it cannot play notes. Check `buzzerPin` is GPIO10.

(2) The melody is too fast or slow: increase or decrease the `200` ms base in `delay(meter[i] * 200)`.
