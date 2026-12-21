# 3. Video Smart Car

![ad45sadf51ds5f1](./media/ad45sadf51ds5f1.jpg)

## 3.1 Introduction

This project aims to use TinyVision's Wi-Fi communication capabilities and camera module to build a Wi-Fi video smart car with real-time image transmission. The system adopts a dual-core architecture: TinyVision acts as the "brain" and "eyes", responsible for camera video stream capture, Wi-Fi network establishment, and Web server setup; the ESP32S3 development board acts as the "cerebellum" and "limbs", responsible for underlying motor driving and motion control.

The car and your phone or tablet join the same Wi-Fi network (your home router). Users can view real-time video footage in the browser and send control commands through virtual buttons on the web page. After receiving the commands, TinyVision sends the data for the car's forward, backward, left turn, right turn, and 4 other custom function buttons to the ESP32S3 development board via the UART serial port. The ESP32S3 parses the commands and drives the motors, thereby achieving smooth remote control of the Wi-Fi video smart car.

## 3.2 Parts List

Parts used in this project:

| ESP32S3 Pro Development Board ×1 | ESP32S3 Pro Expansion Board ×1 | TinyVision AI Vision Module ×1 |
| :---: | :---: | :---: |
| ![](../media/wps2.jpg) | ![](../media/wps3.jpg) | ![](../media/tinyvision.png) |

**⚠️The TinyVision AI vision module is not included in the FKS0008 kit and must be purchased separately. Prepare your own phone or tablet before starting — it is not supplied in the kit.**

## 3.3 Expected Behavior

#### 1. Hardware Connection Check
1. Ensure the TinyVision module is securely mounted on top of the car.
2. Check whether the serial ribbon cable between TinyVision and ESP32S3 is firmly plugged in. Confirm that **TX connects to RX, RX connects to TX**, and **GND shares a common ground**.
3. Ensure the car motor wires are correctly connected to the driver board, and the battery has sufficient charge.

#### 2. Flashing and Running Steps
1. Use a Type-C data cable to connect the ESP32S3 development board to the computer, select the correct COM port, and flash the ESP32S3 code from **Section 3.3**.
2. Connect the TinyVision module to the computer, **making sure that the `index_html.h` file is in the same directory as the code**, and flash the TinyVision code from **Section 3.4**.
3. After flashing is complete, power on the car.

#### 3. Expected Phenomena Description
- **Screen Display**: The TinyVision TFT screen will sequentially display the startup status and finally stay on the `TinyVision Ready` interface, showing the IP address assigned by your router (e.g., `192.168.1.105`).
- **Wi-Fi Connection**: Make sure your phone or tablet is connected to the **same Wi-Fi network** as the car.
- **Web Access**: Open the browser on your phone and enter the IP address displayed on the screen into the address bar.
- **Video and Control**:
  - After the web page loads, you should see the real-time video feed from the camera (there may be a 1-2 second delay).
  - Direction control buttons (Forward, Backward, Left Turn, Right Turn, Stop) and other function buttons should appear on the webpage.
  - Click the "Forward" button, and the car should move forward smoothly; click "Stop", and the car should stop immediately. When turning, the car should execute differential steering.

#### 4. Result Analysis
This experiment successfully verifies the feasibility of the dual-core architecture. Utilizing its powerful image processing capabilities and asynchronous web server, TinyVision achieves low-latency MJPEG video streaming push; meanwhile, the ESP32S3 precisely executes motion control commands through high-precision PWM and stable serial communication. Together, they complete a comprehensive IoT video car project.

## 3.4 Test Code

Code file: see the resource pack for this project's source.

```c
// Define the serial pins for communication with TinyVision
#define ESP_RX_PIN 18  // ESP32S3 receive pin, connected to TinyVision's TX
#define ESP_TX_PIN 17  // ESP32S3 transmit pin, connected to TinyVision's RX

// ================= Pin Definitions =================
// Define motor control pins connected to the motor driver module
#define MOTOR_AIN 40  // Channel A direction control (left wheel) - controls forward/reverse of the left wheel
#define MOTOR_AEN 41  // Channel A PWM control (left wheel) - controls the speed of the left wheel
#define MOTOR_BIN 38  // Channel B direction control (right wheel) - controls forward/reverse of the right wheel
#define MOTOR_BEN 21  // Channel B PWM control (right wheel) - controls the speed of the right wheel

// ================= Motor Control Functions =================

// Set PWM speeds for left and right motors (0-255)
// Parameters: leftSpeed for left wheel, rightSpeed for right wheel
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);   // Write left wheel PWM value; duty cycle determines speed
  ledcWrite(MOTOR_BEN, rightSpeed);  // Write right wheel PWM value; duty cycle determines speed
}

// Forward function
// Parameters: leftSpeed for left wheel, rightSpeed for right wheel
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH);  // Set left wheel direction pin HIGH for forward rotation
  digitalWrite(MOTOR_BIN, HIGH);  // Set right wheel direction pin HIGH for forward rotation
  setMotor(leftSpeed, rightSpeed); // Set speeds for both sides
}

// Backward function
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);  // Set left wheel direction pin LOW for reverse rotation
  digitalWrite(MOTOR_BIN, LOW);  // Set right wheel direction pin LOW for reverse rotation
  setMotor(leftSpeed, rightSpeed);
}

// Left turn function (left wheel reverses, right wheel moves forward, spinning left in place)
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, LOW);   // Left wheel reverses
  digitalWrite(MOTOR_BIN, HIGH);  // Right wheel rotates forward
  setMotor(leftSpeed, rightSpeed); // Both wheels get the same speed, so the car spins around its center
}

// Right turn function (left wheel moves forward, right wheel reverses, spinning right in place)
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_AIN, HIGH);  // Left wheel rotates forward
  digitalWrite(MOTOR_BIN, LOW);   // Right wheel reverses
  setMotor(leftSpeed, rightSpeed);
}

// Stop motor function
void stopMotor() {
  setMotor(0, 0);  // Set both left and right wheel PWM speeds to 0 to stop the motors
}

void setup() {
  // Initialize hardware serial port Serial1 for communication with TinyVision
  // Parameters: baud rate 9600, data format 8 data bits, no parity, 1 stop bit, RX pin, TX pin
  Serial1.begin(9600, SERIAL_8N1, ESP_RX_PIN, ESP_TX_PIN);
  
  // Initialize USB virtual serial port for connecting to computer to view debug info
  Serial.begin(115200);  
  Serial.println("Car ready"); // Print startup prompt

  // Set motor direction control pins to output mode
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BIN, OUTPUT);

  // Configure PWM channels (Note: This uses the new syntax of ESP32 Arduino Core 3.x)
  // Parameters: pin number, PWM frequency (1000Hz suitable for motor control), resolution (8-bit, value range 0-255)
  ledcAttach(MOTOR_AEN, 1000, 8);
  ledcAttach(MOTOR_BEN, 1000, 8);

  // Initial state: Ensure motors are stopped upon power-up to prevent the car from running away wildly
  stopMotor();
  Serial.println("Initialization complete, starting execution!");
}

void loop() {
  // Check if data has arrived in the Serial1 serial buffer
  if (Serial1.available()) {
    // Read a single byte of data (i.e., the control command character)
    char cmd = Serial1.read();

    // Print the received command to the USB debug serial port for easy troubleshooting
    Serial.print("Receive: ");
    Serial.println(cmd);

    // Use switch-case structure to parse commands and execute corresponding actions
    switch (cmd) {
      case 'F':
        // Received 'F', motors move forward
        {
          Serial.println("MOTOR FORWARD");
          forward(200, 200); // Set left and right wheel speeds to 200 (max 255) to prevent abrupt startup
        }
        break;

      case 'B':
        // Received 'B', motors move backward
        {
          Serial.println("MOTOR BACKWARD");
          back(200, 200);
        }
        break;

      case 'L':
        // Received 'L', turn left
        {
          Serial.println("MOTOR LEFT");
          left(200, 200); 
        }
        break;

      case 'R':
        // Received 'R', turn right
        {
          Serial.println("MOTOR RIGHT");
          right(200, 200);
        }
        break;

      case 'S':
        // Received 'S', stop
        {
          Serial.println("MOTOR STOP");
          stopMotor();
        }
        break;

      case 'O':
        // Received 'O', servo open (reserved function)
        Serial.println("SERVO OPEN");
        break;

      case 'C':
        // Received 'C', servo close (reserved function)
        Serial.println("SERVO CLOSE");
        break;

      case '1':
        // Received '1', extension function 1 (reserved function)
        Serial.println("EXT1");
        break;

      case '2':
        // Received '2', extension function 2 (reserved function)
        Serial.println("EXT2");
        break;
        
      default:
        // If an unknown character is received, handling logic can be added here
        break;
    }
  }
  // Short delay of 20ms to reduce CPU usage and act as software debounce for serial reception
  delay(20);
}
```

```c
// generated by KidsBlock
#include <Arduino.h>
#include "esp_camera.h"       // ESP32 camera driver library
#include "img_converters.h"   // Image format conversion library (used for RGB565 to JPEG)
#include <WiFi.h>             // Wi-Fi function library
#include <AsyncTCP.h>         // Asynchronous TCP library (underlying dependency for AsyncWebServer)
#include <ESPAsyncWebServer.h>// Asynchronous Web Server library, handles high concurrency without blocking
#include "index_html.h"       // Web frontend code (HTML/CSS/JS), included from an external file
#include <SPI.h>              // SPI communication library
#include <Adafruit_GFX.h>     // TFT screen graphics base library
#include <Adafruit_ST7789.h>  // ST7789 screen driver library

// ================= Camera Pin Definitions (for TinyVision Hardware) =================
#define PWDN_GPIO_NUM -1      // Power down pin, -1 means not used
#define RESET_GPIO_NUM -1     // Reset pin, -1 means not used
#define XCLK_GPIO_NUM 15      // External clock pin
#define SIOD_GPIO_NUM 4       // SCCB data line (I2C SDA)
#define SIOC_GPIO_NUM 5       // SCCB clock line (I2C SCL)
#define Y2_GPIO_NUM 11        // Data pins D0-D7
#define Y3_GPIO_NUM 9
#define Y4_GPIO_NUM 8
#define Y5_GPIO_NUM 10
#define Y6_GPIO_NUM 12
#define Y7_GPIO_NUM 18
#define Y8_GPIO_NUM 17
#define Y9_GPIO_NUM 16
#define VSYNC_GPIO_NUM 6      // Vertical synchronization pin
#define HREF_GPIO_NUM 7       // Horizontal reference pin
#define PCLK_GPIO_NUM 13      // Pixel clock pin

// Camera initialization function
void setupCamera() {
  camera_config_t config = {}; // Create configuration struct and zero it out
  
  // Configure LEDC channel and timer to generate XCLK clock
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  
  // Map data pins D0-D7
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  
  // Map control pins
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  
  // Set XCLK frequency to 20MHz
  config.xclk_freq_hz = 20000000;
  
  // Set pixel format to RGB565 (will be converted to JPEG later)
  config.pixel_format = PIXFORMAT_RGB565;
  
  // Set resolution: QVGA (320x240), suitable for web transmission, balancing clarity and bandwidth
  config.frame_size = FRAMESIZE_QVGA;
  
  // Set frame buffer count to 1 to save memory
  config.fb_count = 1;
  // Frame buffer allocated in internal DRAM
  config.fb_location = CAMERA_FB_IN_DRAM;
  // Grab image when buffer is empty
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

  // Execute camera initialization
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    // If initialization fails, print error code and enter infinite loop
    Serial.printf("Camera init failed: 0x%x\n", err);
    while (true) delay(1000);
  }

  // Get camera sensor object for subsequent configuration
  sensor_t *s = esp_camera_sensor_get();
  if (s) {
    Serial.printf("Sensor PID: 0x%04X\n", s->id.PID); // Print sensor ID
    s->set_vflip(s, 0); // Set vertical flip, 0 for no flip (adjust based on camera mounting orientation)
  }
  Serial.println("Camera init OK");
}

// ================= Serial Communication Definitions =================
#define CAR_TX_PIN 20       // TinyVision transmit pin, connects to ESP32S3's RX
#define CAR_RX_PIN 19       // TinyVision receive pin, connects to ESP32S3's TX
#define CAR_BAUD 9600       // Serial baud rate

// Send control commands to ESP32S3
void sendToCar(const String &cmd) {
  Serial.printf("Car TX -> %s\n", cmd.c_str()); // Debug print
  Serial1.println(cmd);                         // Send via hardware serial
}

// ================= Wi-Fi Configuration =================
// Please modify "your_SSID" to your Wi-Fi name (be sure to keep the English double quotes)
const char *ssid = "your_SSID";
// Please modify "your_PASSWORD" to your Wi-Fi password (be sure to keep the English double quotes)
const char *password = "your_PASSWORD";

// Create asynchronous Web Server instance, listening on port 80
AsyncWebServer server(80);
// Define MJPEG video stream boundary string to separate each JPEG frame
static const char *BOUNDARY = "123456789000000000000987654321";

// Video stream state management struct
struct StreamState {
  uint8_t *jpg = nullptr;   // JPEG image data pointer
  size_t jpgLen = 0;        // JPEG data length
  size_t sent = 0;          // Number of bytes sent
  char header[128];         // HTTP response header buffer
  size_t headerLen = 0;     // Response header length
  size_t headerSent = 0;    // Number of response header bytes sent

  // Destructor to ensure memory is released
  ~StreamState() { release(); }

  // Release memory for the current frame
  void release() {
    if (jpg) free(jpg);
    jpg = nullptr;
    jpgLen = sent = 0;
    headerLen = headerSent = 0;
  }

  // Grab a frame of image and convert to JPEG
  bool capture() {
    camera_fb_t *fb = esp_camera_fb_get(); // Get a frame of raw data from camera
    if (!fb) return false;

    if (fb->format == PIXFORMAT_JPEG) {
      // If camera outputs JPEG directly (current config is RGB565, won't enter this branch)
      jpg = (uint8_t *)malloc(fb->len);
      if (!jpg) {
        esp_camera_fb_return(fb);
        return false;
      }
      memcpy(jpg, fb->buf, fb->len);
      jpgLen = fb->len;
    } else {
      // Convert RGB565 to JPEG, parameter 80 indicates JPEG compression quality (1-100)
      if (!frame2jpg(fb, 80, &jpg, &jpgLen)) {
        esp_camera_fb_return(fb);
        return false;
      }
    }
    esp_camera_fb_return(fb); // Return frame buffer to driver

    // Construct HTTP boundary header for MJPEG stream
    headerLen = snprintf(header, sizeof(header),
                         "\r\n--%s\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                         BOUNDARY, (unsigned)jpgLen);
    return true;
  }

  // Fill data chunks into network buffer (core flow control logic)
  size_t fill(uint8_t *buffer, size_t maxLen) {
    // If there is currently no image data, try to capture a frame
    if (jpg == nullptr && !capture()) return RESPONSE_TRY_AGAIN;

    size_t written = 0;
    // 1. Send HTTP response header first
    if (headerSent < headerLen) {
      size_t n = min(maxLen, headerLen - headerSent);
      memcpy(buffer, header + headerSent, n);
      headerSent += n;
      written += n;
    }
    // 2. Send JPEG image data
    if (written < maxLen && sent < jpgLen) {
      size_t n = min(maxLen - written, jpgLen - sent);
      memcpy(buffer + written, jpg + sent, n);
      sent += n;
      written += n;
    }
    // 3. If current frame is completely sent, release memory to prepare for the next frame
    if (sent >= jpgLen && headerSent >= headerLen) release();
    return written;
  }
};

// Route callback for handling video stream requests
void handleStream(AsyncWebServerRequest *request) {
  Serial.println("Stream client connected");
  StreamState *st = new StreamState(); // Create state instance for each connected client

  char contentType[80];
  // Set Content-Type to multipart/x-mixed-replace, which is the standard format for MJPEG streams
  snprintf(contentType, sizeof(contentType),
           "multipart/x-mixed-replace;boundary=%s", BOUNDARY);

  // Use Chunked Response to avoid loading the entire image into memory at once
  AsyncWebServerResponse *response = request->beginChunkedResponse(
    contentType,
    [st](uint8_t *buffer, size_t maxLen, size_t) {
      return st->fill(buffer, maxLen); // Call fill method to populate data on demand
    });

  // Add HTTP headers to disable browser caching and allow CORS
  response->addHeader("Cache-Control", "no-cache");
  response->addHeader("Access-Control-Allow-Origin", "*");
  
  // Register disconnect callback to release memory
  request->onDisconnect([st]() {
    Serial.println("Stream client disconnected");
    delete st;
  });
  request->send(response);
}

// Define whitelist of valid control commands
static const char *VALID_CMDS[] = {"F", "B", "L", "R", "S", "O", "C", "1", "2"};

// Route callback for handling control command requests
void handleControl(AsyncWebServerRequest *request) {
  // Check if "cmd" parameter is included in the request
  if (!request->hasParam("cmd")) {
    request->send(400, "text/plain", "Missing command");
    return;
  }

  // Get parameter value
  String cmd = request->getParam("cmd")->value();
  
  // Verify if command is in the whitelist
  for (auto valid : VALID_CMDS) {
    if (cmd == valid) {
      sendToCar(cmd); // Valid command, forward to ESP32S3
      request->send(200, "text/plain", "OK");
      return;
    }
  }

  // Invalid command handling
  Serial.printf("Unknown command: %s\n", cmd.c_str());
  request->send(400, "text/plain", "Unknown command");
}

// ================= TFT Screen Driver Definitions =================
// 1.54-inch ST7789 TFT screen pin definitions
static const int TFT_SCK_PIN = 45;  // SPI Clock
static const int TFT_MOSI_PIN = 48; // SPI Master Out Slave In
static const int TFT_DC_PIN = 47;   // Data/Command selection
static const int TFT_CS_PIN = 21;   // Chip Select

// Initialize SPI bus and screen object
SPIClass tinyVisionTftSPI(FSPI);
Adafruit_ST7789 tinyVisionTft(&tinyVisionTftSPI, TFT_CS_PIN, TFT_DC_PIN, -1);
bool tinyVisionTftReady = false;

// Screen status display function
void tinyVisionTftStatus(const String &title, const String &line1,
                         const String &line2, const String &line3) {
  if (!tinyVisionTftReady) return;
  tinyVisionTft.fillScreen(ST77XX_BLACK);       // Clear screen
  tinyVisionTft.setTextWrap(false);             // Disable auto-wrapping
  tinyVisionTft.setTextSize(2);                 // Set font size
  tinyVisionTft.setTextColor(ST77XX_CYAN);      // Title color: Cyan
  tinyVisionTft.setCursor(12, 18);
  tinyVisionTft.println(title);
  tinyVisionTft.drawFastHLine(12, 44, 216, ST77XX_BLUE); // Draw a blue dividing line
  tinyVisionTft.setTextColor(ST77XX_WHITE);     // Body text color: White
  tinyVisionTft.setCursor(12, 72);
  tinyVisionTft.println(line1);
  tinyVisionTft.setCursor(12, 110);
  tinyVisionTft.println(line2);
  tinyVisionTft.setTextColor(ST77XX_GREEN);     // Status color: Green
  tinyVisionTft.setCursor(12, 148);
  tinyVisionTft.println(line3);
}

// TFT screen initialization
void tinyVisionTftInit() {
  tinyVisionTftSPI.begin(TFT_SCK_PIN, -1, TFT_MOSI_PIN, TFT_CS_PIN);
  tinyVisionTft.init(240, 240);       // Initialize 240x240 resolution
  tinyVisionTft.setRotation(2);       // Set screen rotation orientation
  tinyVisionTftReady = true;
  tinyVisionTftStatus("TinyVision", "TFT: ST7789", "Camera: Starting", "WiFi: Waiting");
  Serial.println("TFT ST7789 status screen ready");
}

// ================= Main Program Entry =================
void setup() {
  Serial.begin(115200); // Initialize USB debug serial port
  delay(500);
  Serial.println("\n================================");
  Serial.println("ESP32-S3 Smart Car");
  Serial.println("================================");
  Serial.printf("PSRAM: %u, Free Heap: %u\n", ESP.getPsramSize(), ESP.getFreeHeap());
  
  tinyVisionTftInit(); // Initialize screen
  
  // Initialize serial port for communication with ESP32S3 car control
  Serial1.begin(CAR_BAUD, SERIAL_8N1, CAR_RX_PIN, CAR_TX_PIN);
  Serial.printf("Car Serial1: TX=GPIO%d, RX=GPIO%d\n", CAR_TX_PIN, CAR_RX_PIN);
  
  setupCamera(); // Initialize camera
  tinyVisionTftStatus("TinyVision", "Camera: OK", "WiFi: Connecting", "");
  
  WiFi.begin(ssid, password); 
  WiFi.setSleep(false); // Disable Wi-Fi sleep to ensure low-latency video streaming
  Serial.print("WiFi connecting");
  tinyVisionTftStatus("TinyVision", "Camera: OK", "WiFi: Connecting", "");
  
  // Wait for Wi-Fi connection to succeed
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.printf("IP address: %s\n", WiFi.localIP().toString().c_str());
  tinyVisionTftStatus("TinyVision", "Camera: OK", "WiFi: Connected", "IP: " + WiFi.localIP().toString());
  
  // Configure Web Server routes
  // Root path returns frontend HTML page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  // Control command route
  server.on("/control", HTTP_GET, handleControl);
  // Video stream route
  server.on("/stream", HTTP_GET, handleStream);
  
  server.begin(); // Start server
  Serial.printf("HTTP server started\nOpen: http://%s\n", WiFi.localIP().toString().c_str());
  tinyVisionTftStatus("TinyVision Ready", "Camera: OK", "WiFi: Connected", "IP: " + WiFi.localIP().toString());
}

void loop() {
  // Asynchronous server handles interrupts in the background, main loop just needs to keep running
  delay(1 * 1000);
}
```

## 3.5 Flowchart

![Flowchart](./media/ext3_3_flow.svg)

## 3.6 Code Explanation

See the comments in the code above.

## 3.7 Parameters

| Item | Parameter |
| --- | --- |
| TinyVision | runs Wi-Fi AP + web video server |
| ESP32S3 | parses UART commands, drives motors |
| Vision serial | IO18 RX / IO17 TX, 9600 8N1 |

## 3.8 Wiring

Power off before touching any wire. **Common ground is mandatory.**

| Module | Pin | ESP32S3 Pro | Note |
| :-- | :-- | :-- | :-- |
| Vision module | TX / RX | IO18 / IO17 | crossed serial |
| Motors A/B | AIN/AEN, BIN/BEN | IO40/41, IO38/21 | H-bridge |

## 3.9 Troubleshooting

(1) The car does not react to the color/line: confirm the vision mode and crossed serial wires (TX↔RX). Check the printed result in the Serial Monitor.

(2) The gripper does not move: check the servo signal on GPIO11 and 5 V supply with a common ground.

(3) The car turns the wrong way: swap the motor plugs or flip the left/right mapping in code.
