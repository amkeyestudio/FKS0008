#include <Wire.h>
#include <PCF8574.h>

PCF8574 pcf8574(0x20);

// Probes on the PCF8574, from far left (A) to far right (E)
#define OUTA P4
#define OUTB P0
#define OUTC P1
#define OUTD P2
#define OUTE P3

// Motor driver pins: channel A drives the left wheel, channel B the right wheel
#define MOTOR_AIN 40
#define MOTOR_AEN 41
#define MOTOR_BIN 38
#define MOTOR_BEN 21

const int BASE_SPEED = 190;  // straight-line speed
const int SPIN_SPEED = 210;  // differential speed for the sharpest turns
uint8_t lastDir = 0;         // last deviation: 0 straight, 1 line on the left, 2 line on the right

#define START_DELAY_MS 2000  // time left to place the car on the track before it moves

// Signed speed: positive drives the wheel forward, negative reverses it.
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

void runLine() {
  // One transaction returns all eight expander pins at once
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();

  // A probe pulls low on black, so invert to make 1 mean "line detected"
  int A = !val.p4;
  int B = !val.p0;
  int C = !val.p1;
  int D = !val.p2;
  int E = !val.p3;

  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  switch (state) {
    case 0b00100:  // centered
    case 0b01110:  // wide line
    case 0b11111:  // crossing or finish line
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;

    case 0b01100:  // slightly left: only the inner wheel slows down
      driveMotors(BASE_SPEED * 0.5, BASE_SPEED);
      lastDir = 1;
      break;

    case 0b01000:  // left: pivot around the stopped left wheel
    case 0b11100:
      driveMotors(0, BASE_SPEED);
      lastDir = 1;
      break;

    case 0b11000:  // far left: spin in place
    case 0b10000:
      driveMotors(-SPIN_SPEED, SPIN_SPEED);
      lastDir = 1;
      break;

    case 0b00110:  // slightly right: only the inner wheel slows down
      driveMotors(BASE_SPEED, BASE_SPEED * 0.5);
      lastDir = 2;
      break;

    case 0b00010:  // right: pivot around the stopped right wheel
    case 0b00111:
      driveMotors(BASE_SPEED, 0);
      lastDir = 2;
      break;

    case 0b00011:  // far right: spin in place
    case 0b00001:
      driveMotors(SPIN_SPEED, -SPIN_SPEED);
      lastDir = 2;
      break;

    case 0b00000:  // line lost: search towards the side it was last seen on
      if (lastDir == 1) {
        driveMotors(-SPIN_SPEED, SPIN_SPEED);
      } else if (lastDir == 2) {
        driveMotors(SPIN_SPEED, -SPIN_SPEED);
      } else {
        driveMotors(0, 0);
      }
      break;

    default:  // rare combinations: hold the previous command for one cycle
      break;
  }

  delay(2);  // control period
}

void setup() {
  Serial.begin(115200);

  Wire.begin();
  Wire.setClock(400000);  // fast mode, every sensor read costs less time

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
  delay(START_DELAY_MS);
}

void loop() {
  runLine();
}
