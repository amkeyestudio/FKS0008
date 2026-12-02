#include "AiCam.h"

// ===== Motor pins: channel A drives the left wheel, channel B drives the right wheel =====
#define MOTOR_AIN 40  // Left wheel direction
#define MOTOR_AEN 41  // Left wheel PWM
#define MOTOR_BIN 38  // Right wheel direction
#define MOTOR_BEN 21  // Right wheel PWM

// ===== Line-following parameters =====
// On a differential drive, L+R sets the forward speed and L-R sets the turn rate.
// 235/-30 gives a sum of 205 and a difference of 265: it turns hard and still moves.
// 160/-100 gives a sum of 60, which spins on the spot and never clears a curve.
#define BASE_SPEED   130  // Straight-line base speed
#define KP           1.6  // Proportional gain; 0.4 produced only 16 of correction at offset 40
#define KD           0.4  // Derivative gain, kept low because KP is already large
#define TURN_MAX     170  // Correction limit
#define D_MAX         40  // Derivative term limit
#define INNER_MIN      0  // Inner wheel floor: it may stop but must never reverse

// ===== Sharp-turn stage: outer wheel flat out, inner wheel slightly reversed =====
#define HARD_OFFSET   35   // |offset| above this counts as a sharp turn
#define HARD_ANGLE    15   // |angle| above this counts as a sharp turn, in degrees
#define HARD_OUTER   235   // Outer wheel speed during a sharp turn
#define HARD_INNER   -30   // Inner wheel speed, a small reverse; the sum stays above 200

// ===== Line-loss search: arc first, then spin on the spot =====
#define ARC_OUTER    180   // Stage 1 outer wheel speed
#define ARC_INNER     10   // Stage 1 inner wheel speed, keeps some forward drive
#define ARC_PHASE_MS 350   // Stage 1 duration before treating the loss as real
#define SPIN_SPEED   170   // Stage 2 spin-in-place speed
#define SEARCH_DEAD    6   // Search dead zone, no turn when the last error is smaller
#define LOST_TIMEOUT 1600  // Overall search timeout, in milliseconds

// ===== Line validity =====
// The third field counts detected boxes: 5 is a full line, 4/3/2 means the line
// runs partly out of frame on a curve, below 2 means no line at all. Only 5 runs
// the PD fine tuning; 4/3/2 must go to the search branch and turn hard.
#define LINE_MIN_VALID 5

// ===== Control state =====
int lastError = 0;            // Previous offset, used by the D term and the search direction
bool hasLast = false;         // Whether lastError holds a valid sample
unsigned long lostStart = 0;  // Timestamp when the line was lost, 0 means still on track
unsigned long lastPrint = 0;  // Timestamp of the last debug print
char modeTag = 'S';           // Active stage: P=PD H=sharp A=arc R=spin X=stop

AiCam aiCam(18, 17);  // Vision module on RX=18, TX=17

// ===== Motor driver: signed speed, positive drives forward =====
// Clamp to +-255 first, then use the sign for the direction pin and the absolute
// value for the PWM duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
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

  int offset = aiCam.getLineOffset();  // Negative means left, positive means right
  int angle  = aiCam.getLineAngle();   // Negative means tilted left, positive means right
  int valid  = aiCam.getLineValid();   // 5 full line, 4/3/2 partly out of frame, below 2 lost

  int leftOut = 0;   // Actual left wheel output, mirrored to the debug log
  int rightOut = 0;  // Actual right wheel output, mirrored to the debug log

  if (valid == LINE_MIN_VALID) {
    lostStart = 0;  // Back on the line, reset the loss timer

    bool hardTurn = (abs(offset) >= HARD_OFFSET) || (abs(angle) >= HARD_ANGLE);
    int  turnDir  = (offset != 0) ? offset : angle;  // Offset first, fall back to angle

    if (hardTurn) {
      // Sharp turn: the sum of both wheels stays above 200, so the car keeps moving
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

      // A positive correction means the line is on the right: left wheel speeds up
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
    // valid != 5: assume a curve first and arc-search, spin only after it times out
    if (lostStart == 0) {
      lostStart = millis();
    }

    unsigned long lostMs = millis() - lostStart;

    if (lostMs < ARC_PHASE_MS) {
      // Stage 1: most likely the line is partly out of frame on a curve, so keep driving
      modeTag = 'A';
      if (lastError > SEARCH_DEAD) {          // Line was on the right
        leftOut  = ARC_OUTER;
        rightOut = ARC_INNER;
        driveMotors(leftOut, rightOut);
      } else if (lastError < -SEARCH_DEAD) {  // Line was on the left
        leftOut  = ARC_INNER;
        rightOut = ARC_OUTER;
        driveMotors(leftOut, rightOut);
      } else {                                // Direction unknown, drive straight
        leftOut  = BASE_SPEED;
        rightOut = BASE_SPEED;
        driveMotors(leftOut, rightOut);
      }
    } else if (lostMs < LOST_TIMEOUT) {
      // Stage 2: the arc search failed, spin on the spot to widen the scan
      modeTag = 'R';
      if (lastError > SEARCH_DEAD) {
        leftOut  = SPIN_SPEED;
        rightOut = -SPIN_SPEED;
        driveMotors(leftOut, rightOut);
      } else if (lastError < -SEARCH_DEAD) {
        leftOut  = -SPIN_SPEED;
        rightOut = SPIN_SPEED;
        driveMotors(leftOut, rightOut);
      } else {
        leftOut  = 0;
        rightOut = 0;
        stopCar();
      }
    } else {
      // Overall timeout, wait for the line to come back
      modeTag = 'X';
      stopCar();
      leftOut  = 0;
      rightOut = 0;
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
    Serial.print(" L=");
    Serial.print(leftOut);
    Serial.print(" R=");
    Serial.println(rightOut);
    lastPrint = millis();
  }

  delay(5);  // 5 ms per cycle, keeps the control period stable
}
