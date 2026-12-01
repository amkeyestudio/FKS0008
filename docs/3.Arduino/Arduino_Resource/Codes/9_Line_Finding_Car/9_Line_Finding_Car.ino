#include <Wire.h>
#include <PCF8574.h>

PCF8574 pcf8574(0x20);

// ==================== Line Tracking Sensor Pin Definitions ====================
#define OUTA P4  // Far Left
#define OUTB P0  // Left
#define OUTC P1  // Middle
#define OUTD P2  // Right
#define OUTE P3  // Far Right

// ==================== Motor Pin Definitions ====================
#define MOTOR_AIN 40  // Left Motor Direction
#define MOTOR_AEN 41  // Left Motor PWM
#define MOTOR_BIN 38  // Right Motor Direction
#define MOTOR_BEN 21  // Right Motor PWM

// ==================== Speed Parameters (Fine-tune based on surface) ====================
#define BASE_SPEED 190  // Base speed for straight line (220 is slightly fast; 180-200 recommended for tuning)
#define SPIN_SPEED 210  // Pivot-turn speed for sharp turns

// Tracks previous deviation direction: 0-Straight, 1-Veering left (turn left), 2-Veering right (turn right)
uint8_t lastDir = 0;

// Unified motor control function: supports positive/negative speeds (positive for forward, negative for reverse)
// Automatically handles direction pins and clamping
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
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

void setup() {
  Serial.begin(115200);
  
  // Set I2C clock frequency to 400kHz (Fast Mode) to significantly improve sensor read speed
  Wire.begin();
  Wire.setClock(400000);

  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);

  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  driveMotors(0, 0);
  Serial.println("Line Tracking Start");
}

void loop() {
  // Read all PCF8574 pins in a single call to avoid the latency of 5 separate I2C transactions
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();
  
  int A = !val.p4; // OUTA
  int B = !val.p0; // OUTB
  int C = !val.p1; // OUTC
  int D = !val.p2; // OUTD
  int E = !val.p3; // OUTE

  // Pack into a 5-bit status code (ABCDE)
  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  switch (state) {
    // -------------------- 1. Centered / Straight Ahead --------------------
    case 0b00100: // Only center sensor on the line
    case 0b01110: // Middle 3 sensors on the line (wide line or approaching intersection)
    case 0b11111: // All sensors active (intersection or finish line, maintain straight momentum)
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;

    // -------------------- 2. Minor Left Correction (Line is slightly to the left) --------------------
    case 0b01100: // Sensors B and C active
      driveMotors(BASE_SPEED * 0.5, BASE_SPEED); // Reduce left wheel speed by 50%, right wheel full speed for a smooth left turn
      lastDir = 1;
      break;

    // -------------------- 3. Moderate Left Correction --------------------
    case 0b01000: // Only sensor B active
    case 0b11100: // Sensors A, B, and C active (entry to a 90-degree left turn)
      driveMotors(0, BASE_SPEED); // Stop left wheel, run right wheel at full speed
      lastDir = 1;
      break;

    // -------------------- 4. Extreme Left Correction (Sharp turn, spin in place) --------------------
    case 0b11000: // Sensors A and B active
    case 0b10000: // Only outermost left sensor A active
      driveMotors(-SPIN_SPEED, SPIN_SPEED); // Reverse left wheel, drive right wheel forward to recover aggressively
      lastDir = 1;
      break;

    // -------------------- 5. Minor Right Correction (Line is slightly to the right) --------------------
    case 0b00110: // Sensors C and D active
      driveMotors(BASE_SPEED, BASE_SPEED * 0.5); // Left wheel full speed, reduce right wheel speed by 50% for a smooth right turn
      lastDir = 2;
      break;

    // -------------------- 6. Moderate Right Correction --------------------
    case 0b00010: // Only sensor D active
    case 0b00111: // Sensors C, D, and E active (entry to a 90-degree right turn)
      driveMotors(BASE_SPEED, 0); // Left wheel full speed, stop right wheel
      lastDir = 2;
      break;

    // -------------------- 7. Extreme Right Correction (Sharp turn, spin in place) --------------------
    case 0b00011: // Sensors D and E active
    case 0b00001: // Only outermost right sensor E active
      driveMotors(SPIN_SPEED, -SPIN_SPEED); // Drive left wheel forward, reverse right wheel to recover aggressively
      lastDir = 2;
      break;

    // -------------------- 8. Lost Line Detection (Memory-based recovery) --------------------
    case 0b00000:
      if (lastDir == 1) {
        // Line was on the left before losing track; continue spinning left to search
        driveMotors(-SPIN_SPEED, SPIN_SPEED);
      } else if (lastDir == 2) {
        // Line was on the right before losing track; continue spinning right to search
        driveMotors(SPIN_SPEED, -SPIN_SPEED);
      } else {
        // Line lost while moving straight; stop motors
        driveMotors(0, 0);
      }
      break;

    // -------------------- 9. Other Rare / Noise States --------------------
    default:
      // Maintain previous momentum; avoid interrupting steering actions with a generic forward command
      break;
  }

  // Keep a minimal delay (2ms) and omit Serial.print in the main loop to boost sampling rate by over 10x
  delay(2);
}
