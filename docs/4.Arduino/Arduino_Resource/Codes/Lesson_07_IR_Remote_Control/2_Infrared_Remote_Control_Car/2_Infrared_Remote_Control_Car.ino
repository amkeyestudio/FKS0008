#include <IRremote.hpp>  // Include the IRremote infrared remote control library

// Define GPIO48 connected to the signal pin of the infrared receiving module
#define IR_RECEIVE_PIN 48

// ================= Motor Pin Definitions =================
#define MOTOR_AIN 40  // Channel A direction control (Left wheel)
#define MOTOR_AEN 41  // Channel A PWM control (Left wheel speed)
#define MOTOR_BIN 38  // Channel B direction control (Right wheel)
#define MOTOR_BEN 21  // Channel B PWM control (Right wheel speed)

// ================= Remote Control Key Codes =================
// Key codes of the 17-key infrared remote control supplied with the kit (NEC protocol)
// If the remote control is replaced, read the real values in the Serial Monitor of Experiment 1 and edit these five lines
#define KEY_UP    70  // Up arrow on the direction pad
#define KEY_DOWN  21  // Down arrow on the direction pad
#define KEY_LEFT  68  // Left arrow on the direction pad
#define KEY_RIGHT 67  // Right arrow on the direction pad
#define KEY_STOP  64  // OK key in the middle of the direction pad

// Stop automatically if no valid key arrives within this time, so that the car
// will not keep running away when the remote control is out of sight or out of power
#define STOP_AFTER 1500

unsigned long lastKeyTime = 0;  // Timestamp of the last valid key press

void setup() {
  // Initialize serial communication with a baud rate of 115200
  Serial.begin(115200);
  delay(1000);  // Delay for 1 second to wait for the serial port to stabilize

  Serial.println("ESP32-S3 Infrared Receiver Initialized");
  // Initialize the infrared receiver, specify the pin, and disable onboard LED feedback blinking
  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("Waiting for infrared signals...");

  // Set motor direction pins as output mode
  pinMode(MOTOR_AIN, OUTPUT); 
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (ESP32 Arduino Core 3.x syntax)
  // Parameters: pin, frequency (1000Hz), resolution (8-bit, i.e., 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Ensure motors are stopped in the initial state
  stopMotor();
}

void loop() {
  // Check if an infrared signal has been successfully decoded
  if (IrReceiver.decode()) {
    // Get the decoded 8-bit command code
    uint8_t irCommand = IrReceiver.decodedIRData.command;

    // A held key does not send the whole frame again; the remote control only sends
    // a short repeat frame every 108 ms, and the library marks it with this flag
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

    if (holding) {
      // A repeat frame means the key is still held down, so only refresh the stop timer
      lastKeyTime = millis();
    } else {
      // A fresh press: print the decoded code first, which is the value used in the switch below
      Serial.println("------ Infrared Data ------");
      Serial.print("IR Value:");
      Serial.println(irCommand);
      Serial.println("---------------------");

      if (isKnownKey(irCommand)) {
        handleKey(irCommand);      // Execute the action of this key
        lastKeyTime = millis();    // Refresh the stop timer
      }
    }

    // Resume the receiving state, clear the buffer, and prepare to receive the next infrared signal
    // This step is critical; without it, the receiver will stop working after processing one signal
    IrReceiver.resume();
  }

  // Stop the car if no valid key press has been received for more than 1.5 s
  if (millis() - lastKeyTime > STOP_AFTER) {
    stopMotor();
  }
}

// ================= Key Handling =================

// Execute the action bound to the key code
void handleKey(uint8_t cmd) {
  switch (cmd) {
    case KEY_UP:    // Up arrow: drive forward
      Serial.println("Status: Forward");
      forward(200, 200);
      break;
    case KEY_DOWN:  // Down arrow: drive backward
      Serial.println("Status: Backward");
      back(200, 200);
      break;
    case KEY_LEFT:  // Left arrow: spin left in place
      Serial.println("Status: Turn left");
      left(200, 200);
      break;
    case KEY_RIGHT: // Right arrow: spin right in place
      Serial.println("Status: Turn right");
      right(200, 200);
      break;
    case KEY_STOP:  // OK key: stop immediately
      Serial.println("Status: Stop");
      stopMotor();
      break;
    default:        // Undefined key: do nothing
      break;
  }
}

// Whether the key code is one of the five keys defined above
bool isKnownKey(uint8_t cmd) {
  return cmd == KEY_UP || cmd == KEY_DOWN || cmd == KEY_LEFT ||
         cmd == KEY_RIGHT || cmd == KEY_STOP;
}

// ================= Motor Control Functions =================

// Set PWM speed for left and right motors (0-255)
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);  // Write PWM value for left wheel
  ledcWrite(MOTOR_BEN, rightSpeed); // Write PWM value for right wheel
}

// Move Forward
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Move Backward
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverse
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverse
  setMotor(leftSpeed, rightSpeed);
}

// Turn Left (Left wheel reverses, right wheel moves forward: spins left in place)
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH); // Right wheel forward
  setMotor(leftSpeed, rightSpeed);
}

// Turn Right (Left wheel moves forward, right wheel reverses: spins right in place)
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH); // Left wheel forward
  digitalWrite(MOTOR_BIN, LOW);  // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop Motors
void stopMotor() {
  setMotor(0, 0); // Set speed to 0
}
