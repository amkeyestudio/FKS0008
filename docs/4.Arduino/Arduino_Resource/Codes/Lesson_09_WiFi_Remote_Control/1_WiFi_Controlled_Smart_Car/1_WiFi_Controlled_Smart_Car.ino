#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <PCF8574.h>
#include "webpage.h" // Include webpage HTML code file

// ================= WiFi Configuration =================
const char* ssid = "your WiFi SSID";        // Modify to your WiFi SSID
const char* password = "your WiFi Password";   // Modify to your WiFi Password

// ================= Global Objects =================
WebServer server(80); // Web server listening on port 80
Servo myClaw;         // Gripper servo (IO11)
Servo myPan;          // Ultrasonic pan servo (IO42)

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Motor A direction control (Left wheel)
#define MOTOR_AEN 41  // Motor A PWM speed control (Left wheel)
#define MOTOR_BIN 38  // Motor B direction control (Right wheel)
#define MOTOR_BEN 21  // Motor B PWM speed control (Right wheel)

// ================= Ultrasonic Pin Definitions =================
const int trigPin = 13;  // Ultrasonic trigger pin (IO13)
const int echoPin = 12;  // Ultrasonic echo pin (IO12)

// ================= Gripper Servo Configuration =================
const int SERVO_PIN = 11;          // Gripper servo signal pin
const int CLAW_OPEN_ANGLE = 110;   // Gripper open angle
const int CLAW_CLOSE_ANGLE = 60;   // Gripper close angle
const int SERVO_STEP = 10;         // Servo adjustment step
int servoAngle = CLAW_CLOSE_ANGLE;  // Current gripper angle, default closed
int panAngle = 90;                  // Current pan servo angle, default centered

// ================= 8×16 LED Matrix Parameters (AiP1640) =================
#define CLK_Pin 9   // Clock pin (IO9)
#define DIN_Pin 8   // Data pin (IO8)

// Smiley face bitmap data (16 bytes)
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// ================= Line Tracking Sensor Definitions (PCF8574 I2C Extension) =================
PCF8574 pcf8574(0x20);             // I2C extension board at address 0x20
#define OUTA P4  // Far Left
#define OUTB P0  // Left
#define OUTC P1  // Middle
#define OUTD P2  // Right
#define OUTE P3  // Far Right

const int BASE_SPEED = 190;  // Line tracking base speed
const int SPIN_SPEED = 210;  // Line tracking differential spin speed
uint8_t lastDir = 0;         // Record deviation direction for off-track recovery

// ================= Ultrasonic Follow Parameters =================
const long safeDistance = 30;        // Upper limit of safe following distance
const long closeDistanceFollow = 10; // Lower limit of safe following distance
const long maxDistance = 50;         // Maximum following distance threshold

// ================= Ultrasonic Avoidance Parameters =================
const long closeDistanceAvoid = 15;  // Obstacle avoidance trigger distance threshold
long leftDistance = 0;               // Distance measured on the left
long rightDistance = 0;              // Distance measured on the right

// ================= Working Mode =================
String carMode = "manual"; // Working mode: manual / line / avoid / follow

// Function prototypes
void matrix_display(unsigned char matrix_value[]);
void IIC_start();
void IIC_send(unsigned char send_data);
void IIC_end();

// ================= Motor Control Functions =================
// Set motor PWM speeds
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);
  ledcWrite(MOTOR_BEN, rightSpeed);
}

// Drive motors with bidirectional differential speed control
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

// Move forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); 
  digitalWrite(MOTOR_BIN, HIGH); 
  setMotor(leftSpeed, rightSpeed);
}

// Move backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  
  digitalWrite(MOTOR_BIN, LOW);  
  setMotor(leftSpeed, rightSpeed);
}

// Turn left
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  
  digitalWrite(MOTOR_BIN, HIGH); 
  setMotor(leftSpeed, rightSpeed);
}

// Turn right
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); 
  digitalWrite(MOTOR_BIN, LOW);  
  setMotor(leftSpeed, rightSpeed);
}

// Stop motors
void stopMotor() {
  setMotor(0, 0);
}

// ================= Ultrasonic Distance Measurement Function =================
int getDistance() {
  long duration;  
  int distance;   

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2); 
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 25000); // 25ms timeout
  distance = duration * 0.034 / 2;

  // Filter out invalid readings beyond valid sensor range
  if (distance < 2 || distance > 300) {
    distance = 0; 
  }
  return distance;
}

// ================= 1. 5-Channel Line Tracking Mode Logic =================
void runLine() {
  // Read all sensor pins from PCF8574 simultaneously
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();
  
  // Invert input logic: 1 indicates black line detected
  int A = !val.p4; 
  int B = !val.p0; 
  int C = !val.p1; 
  int D = !val.p2; 
  int E = !val.p3; 

  // Combine 5 sensor values into a 5-bit binary state
  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  switch (state) {
    case 0b00100: 
    case 0b01110: 
    case 0b11111: 
      // Centered on track: move straight forward
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;
    case 0b01100: 
      // Slight left deviation: veer left
      driveMotors(BASE_SPEED * 0.5, BASE_SPEED);
      lastDir = 1;
      break;
    case 0b01000: 
    case 0b11100: 
      // Moderate left deviation: pivot left
      driveMotors(0, BASE_SPEED);
      lastDir = 1;
      break;
    case 0b11000: 
    case 0b10000: 
      // Severe left deviation: spin left in place
      driveMotors(-SPIN_SPEED, SPIN_SPEED);
      lastDir = 1;
      break;
    case 0b00110: 
      // Slight right deviation: veer right
      driveMotors(BASE_SPEED, BASE_SPEED * 0.5);
      lastDir = 2;
      break;
    case 0b00010: 
    case 0b00111: 
      // Moderate right deviation: pivot right
      driveMotors(BASE_SPEED, 0);
      lastDir = 2;
      break;
    case 0b00011: 
    case 0b00001: 
      // Severe right deviation: spin right in place
      driveMotors(SPIN_SPEED, -SPIN_SPEED);
      lastDir = 2;
      break;
    case 0b00000:
      // Off track: search for line based on last recorded direction
      if (lastDir == 1) {
        driveMotors(-SPIN_SPEED, SPIN_SPEED);
      } else if (lastDir == 2) {
        driveMotors(SPIN_SPEED, -SPIN_SPEED);
      } else {
        driveMotors(0, 0);
      }
      break;
    default:
      break;
  }
  delay(2);
}

// ================= 2. Ultrasonic Follow Mode Logic =================
void runFollow() {
  long distance = getDistance();

  if (distance > safeDistance && distance <= maxDistance) {  
    // Target is moving away: drive forward to catch up
    forward(150, 150);
  } else if ((distance >= closeDistanceFollow && distance <= safeDistance) || distance > maxDistance) {  
    // Target within safe zone or out of range: stop
    stopMotor();
  } else if (distance < closeDistanceFollow && distance > 0) {  
    // Target too close: back away
    back(105, 150);
  }
  delay(100);
}

// ================= 3. Ultrasonic Obstacle Avoidance Mode Logic =================
void runAvoidance() {
  long distance = getDistance();

  if (distance <= closeDistanceAvoid && distance > 0) {
    // Obstacle detected ahead: stop and scan surroundings
    stopMotor();
    myPan.write(180); // Rotate ultrasonic sensor to the left
    delay(300);                    
    leftDistance = getDistance(); // Measure left clearance distance
    delay(100);                    

    myPan.write(0);   // Rotate ultrasonic sensor to the right
    delay(300);                     
    rightDistance = getDistance(); // Measure right clearance distance
    delay(100);                    

    myPan.write(90);  // Center ultrasonic sensor back to forward
    panAngle = 90;    // Keep the tracking variable in sync with the servo

    // Turn toward the direction with more clearance
    if (leftDistance > rightDistance) {
      left(255, 255);
    } else {
      right(255, 255);
    }
    delay(500);
  } else {
    // Path is clear: drive forward
    forward(150, 150);
  }
  delay(100);
}

// ================= Mode Switch Function =================
void setMode(String m) {
  if (m == "manual" || m == "line" || m == "avoid" || m == "follow") {
    carMode = m;
    stopMotor(); // Stop motors when switching modes
    if (m == "manual") {
      myPan.write(90);  // Center pan servo in manual mode
      panAngle = 90;    // Keep the tracking variable in sync with the servo
    }
  }
}

// ================= Web Server Request Handling =================
void handleCmd() {
  // Handle working mode switch requests
  if (server.hasArg("mode")) {
    setMode(server.arg("mode"));
    server.send(200, "text/plain", "OK");
    return;
  }

  // Handle manual movement and servo commands
  String moveCommand = server.arg("move");

  if (moveCommand == "forward") forward(200, 200);
  else if (moveCommand == "backward") back(200, 200);
  else if (moveCommand == "left") left(200, 200);
  else if (moveCommand == "right") right(200, 200);
  else if (moveCommand == "stop") setMode("manual"); 
  else if (moveCommand == "servo_plus") {
    // Increase pan angle: turn the ultrasonic pan servo to the left
    panAngle = min(180, panAngle + SERVO_STEP);
    myPan.write(panAngle);
  }
  else if (moveCommand == "servo_minus") {
    // Decrease pan angle: turn the ultrasonic pan servo to the right
    panAngle = max(0, panAngle - SERVO_STEP);
    myPan.write(panAngle);
  }
  else if (moveCommand == "claw_open") {
    // Open gripper fully
    servoAngle = CLAW_OPEN_ANGLE;
    myClaw.write(servoAngle);
  }
  else if (moveCommand == "claw_close") {
    // Close gripper fully
    servoAngle = CLAW_CLOSE_ANGLE;
    myClaw.write(servoAngle);
  }

  server.send(200, "text/plain", "OK");
}

// ================= Initialization Setup =================
void setup() {
  Serial.begin(115200);

  // 1. Initialize 8×16 LED matrix pins and display smiley face
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  delay(10);
  matrix_display(smile);

  // 2. Initialize I2C bus at 400kHz
  Wire.begin();
  Wire.setClock(400000);

  // 3. Initialize ultrasonic sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // 4. Initialize motor direction and PWM pins
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);

  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  stopMotor();

  // 5. Initialize servo pins and positions
  myClaw.attach(SERVO_PIN);
  myClaw.write(servoAngle);

  myPan.setPeriodHertz(50);
  myPan.attach(42, 500, 2400);
  myPan.write(90);

  // 6. Initialize PCF8574 line tracking expansion board
  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  // 7. Initialize WiFi in Station mode and wait for connection
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // 8. Configure web server routing endpoints
  server.on("/", []() {
    server.send_P(200, "text/html; charset=UTF-8", index_html);
  });
  server.on("/cmd", handleCmd);
  server.on("/distance", []() {
    server.send(200, "text/plain", String(getDistance())); 
  });

  server.begin();
  Serial.println("Web Server Started! Current Mode: manual");
}

// ================= Main Loop =================
void loop() {
  server.handleClient(); // Handle incoming HTTP requests

  // Execute selected autonomous mode logic
  if (carMode == "line") {
    runLine();
  }
  else if (carMode == "avoid") {
    runAvoidance();
  }
  else if (carMode == "follow") {
    runFollow();
  }
}

// ================= AiP1640 LED Matrix Communication Timing =================

// I2C start condition: pull DIN low while CLK is high
void IIC_start() {
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
}

// Send one byte: change DIN on CLK low, latch on CLK high
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);
    delayMicroseconds(5);
    
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(5);
    
    digitalWrite(CLK_Pin, HIGH);
    delayMicroseconds(5);
    
    send_data = send_data >> 1;
  }
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
}

// I2C stop condition: pull DIN high while CLK is high
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(5);
}

// Write display buffer and turn on screen
void matrix_display(unsigned char matrix_value[]) {
  // Set data command: automatic address increment mode
  IIC_start();
  IIC_send(0x40);
  IIC_end();
  
  // Set address command: start at display address 0xC0 and send 16 bytes
  IIC_start();
  IIC_send(0xC0);
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  // Display control command: turn on display with maximum brightness (0x8F)
  IIC_start();
  IIC_send(0x8F);
  IIC_end();
}
