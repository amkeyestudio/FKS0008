# 2. Vision Line-Following Car

![a4fgd5fg5ds1g](./media/a4fgd5fg5ds1g.jpg)

## 2.1 Introduction

The vision line-following car is a classic application project combining artificial intelligence and robotics technology.

In this project, the **TinyVision module** acts as the "eyes" of the car, responsible for collecting track images in real time and performing AI vision algorithm processing to extract the center offset and angle information of the line; the **ESP32S3 main control board** serves as the "brain" and "nerve center" of the car. After receiving the data from the vision module, it calculates the target speeds for the left and right wheels through motion control algorithms, thereby driving the **4WD car** to achieve smooth and precise automatic line following.

## 2.2 Parts List

Parts used in this project:

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | TinyVision AI Vision Module ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/tinyvision.png) |
| Car Track ×1 |  |  |
| ![](../media/wps31.jpg) |  |  |

**⚠️The TinyVision AI vision module is not included in the FKS0008 kit and must be purchased separately. Prepare your own LEGO pieces and color items before starting — they are not supplied in the kit.**

## 2.3 Expected Behavior

- **Power-on Initialization**: The car stays still for about 1 second after reset — `setup()` calls `stopCar()`, switches the vision module to line mode and then waits for that mode to take effect. The serial monitor prints `mode=`, `offset=`, `angle=`, `valid=`, `dir=`, `L=` and `R=` every 100 ms. `dir=` is the turn direction latched when the line was last lost (`+1` right, `-1` left, `0` unknown), which is useful for checking whether the search chose the correct side.
- **Straight Running (mode `P`)**: a full line gives `valid` = 5, `offset` and `angle` stay close to 0, and both wheels run at the base speed (PWM 130). The PD term only trims the two wheels slightly, so the car tracks the line instead of weaving. Note that `valid` = 4/3/2 on a curve still counts as usable — the code accepts `valid >= 2` and keeps running PD or a sharp turn; only `valid < 2` is treated as a real line loss.
- **Normal Curve (mode `P`)**: `offset` grows, and the correction `offset × KP + dError × KD` (KP 1.6, KD 0.4, limited to ±170) speeds the outer wheel up and slows the inner one down. The inner wheel is clamped at 0, so it may stop but never reverses on a gentle curve.
- **Sharp Turn (mode `H`)**: once `|offset| ≥ 35` or `|angle| ≥ 15` degrees, the outer wheel jumps to 235 while the inner wheel reverses slightly to -30. The sum of both wheels stays above 200, so the car keeps rolling through the corner instead of stalling at the apex.
- **Line Loss (mode `A`, then `R`, then `X`)**: when `valid` drops below 2, the car first assumes the line is running out of frame on a curve and arcs for 350 ms (outer 180, inner 10). The search direction is latched once on entry (`lostTurnDir`, from the last offset sign) and held for the whole search — the live offset is no longer used, so a sign error in the offset convention cannot make the car keep turning the same way. If the line is still missing it spins on the spot at ±170 to widen the search. After 1.6 s with no line it stops and waits (mode `X`) until the line comes back into view.
- **Calibration Switches**: two macros at the top of the sketch handle mismatched wiring or a reversed vision module. Set `MOTOR_SWAP` to `true` if the left/right wheels are wired backwards — it only swaps the final physical output, leaving all control logic unchanged. Set `OFFSET_SIGN` to `-1` if the module reports a positive offset for a line on the left; it flips both `offset` and `angle` at the moment they are read. Change these two first if the car consistently turns away from the line.

## 2.4 Test Code

Code file: see the resource pack for this project's source.

```c
#include "AiCam.h"

// MOTOR_SWAP = true  : swap left/right wheel output if the motors are wired backwards
// MOTOR_SWAP = false : normal wiring
#define MOTOR_SWAP false

// OFFSET_SIGN = -1 : use when the vision module reports positive offset for a line on the left
// OFFSET_SIGN = +1 : normal, offset > 0 means the line is on the right
#define OFFSET_SIGN 1

// ===== Motor pins =====
#define MOTOR_AIN 40  // Left wheel direction
#define MOTOR_AEN 41  // Left wheel PWM
#define MOTOR_BIN 38  // Right wheel direction
#define MOTOR_BEN 21  // Right wheel PWM

// ===== Line-following parameters =====
#define BASE_SPEED   130  // Straight-line base speed
#define KP           1.6  // Proportional gain
#define KD           0.4  // Derivative gain
#define TURN_MAX     170  // Correction limit
#define D_MAX         40  // Derivative term limit
#define INNER_MIN      0  // Inner wheel floor: may stop but never reverse

// ===== Sharp-turn stage =====
#define HARD_OFFSET   35   // |offset| above this counts as a sharp turn
#define HARD_ANGLE    15   // |angle| above this counts as a sharp turn, in degrees
#define HARD_OUTER   235   // Outer wheel speed during a sharp turn
#define HARD_INNER   -30   // Inner wheel speed, small reverse; the sum stays above 200

// ===== Line-loss search =====
#define ARC_OUTER    180   // Stage 1 outer wheel speed
#define ARC_INNER     10   // Stage 1 inner wheel speed, keeps some forward drive
#define ARC_PHASE_MS 350   // Stage 1 duration before treating the loss as real
#define SPIN_SPEED   170   // Stage 2 spin-in-place speed
#define SEARCH_DEAD    6   // Search dead zone, no turn when the last error is smaller
#define LOST_TIMEOUT 1600  // Overall search timeout, in milliseconds

// ===== Line validity =====
// 5 is a full line, 4/3/2 means the line runs partly out of frame on a curve.
// 2 and above still carries usable offset/angle, so it keeps running PD/hard turn.
// Below 2 is treated as a real line loss.
#define LINE_MIN_VALID 2

// ===== Control state =====
int lastError = 0;            // Previous offset, used by the D term
bool hasLast = false;         // Whether lastError holds a valid sample
unsigned long lostStart = 0;  // Timestamp when the line was lost, 0 means still on track
unsigned long lastPrint = 0;  // Timestamp of the last debug print
char modeTag = 'S';           // Active stage: P=PD H=sharp A=arc R=spin X=stop

// Correction direction at the moment the line was lost: +1 was turning right, -1 left, 0 unknown.
// The search stage reuses this instead of the last offset sign, so a wrong sign in the
// offset convention cannot make the car keep turning the same way while searching.
int8_t lostTurnDir = 0;

AiCam aiCam(18, 17);  // Vision module on RX=18, TX=17

// ===== Motor driver: signed speed, positive drives forward =====
// Clamp to +-255 first, then use the sign for the direction pin and the absolute
// value for the PWM duty cycle
void driveMotorsRaw(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }

  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);
  }
}

// Logical interface: lSpeed/rSpeed are logical left/right.
// MOTOR_SWAP flips only the final physical output, so the control logic never depends on wiring.
void driveMotors(int lSpeed, int rSpeed) {
#if MOTOR_SWAP
  driveMotorsRaw(rSpeed, lSpeed);
#else
  driveMotorsRaw(lSpeed, rSpeed);
#endif
}

void stopCar() {
  driveMotors(0, 0);
}

void setup() {
  Serial.begin(115200);  // USB serial for debug output

  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // ESP32 Arduino Core 3.x: bind the pin, 1 kHz, 8-bit resolution
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  stopCar();  // Stay still on power-up

  aiCam.begin();
  aiCam.setAiCamMode("line");
  delay(1000);  // Wait for the mode switch to take effect
}

void loop() {
  aiCam.readEspSerial();

  int offset = aiCam.getLineOffset() * OFFSET_SIGN;  // Negative left, positive right
  int angle  = aiCam.getLineAngle()  * OFFSET_SIGN;  // Negative tilted left, positive right
  int valid  = aiCam.getLineValid();                 // 5 full line, 4/3/2 partly out of frame, below 2 lost

  int leftOut = 0;   // Actual left wheel output, mirrored to the debug log
  int rightOut = 0;  // Actual right wheel output, mirrored to the debug log

  if (valid >= LINE_MIN_VALID) {
    // ===== Line is usable =====
    bool justRecovered = (lostStart != 0);
    lostStart = 0;
    lostTurnDir = 0;

    // First frame after recovery: drop the previous error so the D term does not
    // jump on the offset discontinuity and slam the correction to its limit.
    if (justRecovered) hasLast = false;

    bool hardTurn = (abs(offset) >= HARD_OFFSET) || (abs(angle) >= HARD_ANGLE);
    int  turnDir  = (offset != 0) ? offset : angle;  // Offset first, fall back to angle

    if (hardTurn) {
      // Sharp turn: outer wheel flat out, inner wheel slightly reversed,
      // the sum of both wheels stays above 200 so the car keeps moving.
      modeTag = 'H';
      if (turnDir > 0) {                 // Line is to the right, turn right
        leftOut  = HARD_OUTER;           // Left wheel is the outer one
        rightOut = HARD_INNER;           // Right wheel is the inner one, small reverse
      } else {                           // Line is to the left, turn left
        leftOut  = HARD_INNER;
        rightOut = HARD_OUTER;
      }
      driveMotors(leftOut, rightOut);
    } else {
      // Gentle curve or straight: PD differential
      modeTag = 'P';
      int error = offset;

      int dError = 0;
      if (hasLast) {
        dError = error - lastError;
        dError = constrain(dError, -D_MAX, D_MAX);
      }

      int correction = (int)(error * KP + dError * KD);
      correction = constrain(correction, -TURN_MAX, TURN_MAX);

      // Positive correction means the line is on the right: left wheel speeds up,
      // right wheel slows down, so the car steers right.
      leftOut  = BASE_SPEED + correction;
      rightOut = BASE_SPEED - correction;

      // Keep the inner wheel from reversing, it may stop but never drive backwards
      if (leftOut  < INNER_MIN) leftOut  = INNER_MIN;
      if (rightOut < INNER_MIN) rightOut = INNER_MIN;

      driveMotors(leftOut, rightOut);
    }

    lastError = offset;
    hasLast = true;
  } else {
    // ===== Line lost =====
    if (lostStart == 0) {
      // Entering the loss state: latch the correction direction for the whole search.
      lostStart = millis();
      if (hasLast) {
        if (lastError >  SEARCH_DEAD) lostTurnDir = +1;   // Was steering right
        else if (lastError < -SEARCH_DEAD) lostTurnDir = -1;  // Was steering left
        else lostTurnDir = 0;
      } else {
        lostTurnDir = 0;
      }
      hasLast = false;  // Freeze the D term while the line is lost
    }

    unsigned long lostMs = millis() - lostStart;

    if (lostMs < ARC_PHASE_MS) {
      // Stage 1: most likely the line is partly out of frame on a curve, so keep driving
      modeTag = 'A';
      if (lostTurnDir > 0) {
        leftOut  = ARC_OUTER;
        rightOut = ARC_INNER;
      } else if (lostTurnDir < 0) {
        leftOut  = ARC_INNER;
        rightOut = ARC_OUTER;
      } else {
        leftOut  = BASE_SPEED;
        rightOut = BASE_SPEED;
      }
      driveMotors(leftOut, rightOut);

    } else if (lostMs < LOST_TIMEOUT) {
      // Stage 2: the arc search failed, spin on the spot to widen the scan
      modeTag = 'R';
      if (lostTurnDir > 0) {
        leftOut  = SPIN_SPEED;
        rightOut = -SPIN_SPEED;
      } else if (lostTurnDir < 0) {
        leftOut  = -SPIN_SPEED;
        rightOut = SPIN_SPEED;
      } else {
        leftOut  = 0;
        rightOut = 0;
      }
      driveMotors(leftOut, rightOut);

    } else {
      // Overall timeout, wait for the line to come back
      modeTag = 'X';
      leftOut = 0;
      rightOut = 0;
      stopCar();
    }
  }

  // Debug print every 100 ms
  if (millis() - lastPrint >= 100) {
    Serial.print("mode=");
    Serial.print(modeTag);     // P=PD H=sharp A=arc R=spin X=stop
    Serial.print(" offset=");
    Serial.print(offset);
    Serial.print(" angle=");
    Serial.print(angle);
    Serial.print(" valid=");
    Serial.print(valid);
    Serial.print(" dir=");
    Serial.print(lostTurnDir);
    Serial.print(" L=");
    Serial.print(leftOut);
    Serial.print(" R=");
    Serial.println(rightOut);
    lastPrint = millis();
  }

  delay(5);  // 5 ms per cycle, keeps the control period stable
}
```

## 2.5 Flowchart

![Flowchart](./media/ext3_2_flow.svg)

## 2.6 Code Explanation

See the comments in the code above.

## 2.7 Parameters

| Item | Parameter |
| --- | --- |
| Vision mode | `line` — returns offset and angle |
| Motor swap | `MOTOR_SWAP` if wheels reversed |
| Offset sign | `OFFSET_SIGN` if line offset inverted |
| Vision serial | IO18 RX / IO17 TX, 9600 8N1 |

## 2.8 Wiring

Power off before touching any wire. **Common ground is mandatory.**

| Module | Pin | ESP32S3 Pro | Note |
| :-- | :-- | :-- | :-- |
| Vision module | TX / RX | IO18 / IO17 | crossed serial |
| Motors A/B | AIN/AEN, BIN/BEN | IO40/41, IO38/21 | H-bridge |

## 2.9 Troubleshooting

(1) The car does not react to the color/line: confirm the vision mode and crossed serial wires (TX↔RX). Check the printed result in the Serial Monitor.

(2) The gripper does not move: check the servo signal on GPIO11 and 5 V supply with a common ground.

(3) The car turns the wrong way: swap the motor plugs or flip the left/right mapping in code.
