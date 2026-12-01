#ifndef AICAM_H
#define AICAM_H

#include <Arduino.h>

// ---------- Platform type aliases ----------
#ifdef ESP32
  // ESP32 uses a hardware serial pointer
  #define AiCamSerial HardwareSerial*
  #define DEFAULT_ESP_RX 16
  #define DEFAULT_ESP_TX 17
#elif defined(ARDUINO_AVR_UNO)
  // Uno uses a software serial object
  #include <SoftwareSerial.h>
  #define AiCamSerial SoftwareSerial
  #define DEFAULT_ESP_RX 2
  #define DEFAULT_ESP_TX 3
#else
  #error "Unsupported board. Only ESP32 and Arduino Uno are supported."
#endif

// ---------- Default baud rate (can still be overridden) ----------
// #ifndef USB_BAUD
//   #define USB_BAUD 115200
// #endif
#ifndef ESP_BAUD
  #define ESP_BAUD 9600
#endif

// ---------- Data structures ----------
struct EspData {
  int faceX = 0;
  int faceY = 0;
  bool faceValid = false;

  String color;
  bool colorValid = false;

  String qr;
  bool qrValid = false;

  String card;
  bool cardValid = false;

  int lineOffset = 0;
  int lineAngle = 0;
  int lineValid = false;
};

class AiCam {
public:
  // Constructors
  AiCam();                                 // Use the default pins
  AiCam(uint8_t rxPin, uint8_t txPin);    // Use custom pins

  // Initialise (must be called in setup())
  void begin();

  // Send a command
  void sendToEsp(const String &cmd);

  // Select the AiCam detection mode
  void setAiCamMode(String cmd);

  // Process serial data (call repeatedly in loop())
  void readEspSerial();
  void readUsbSerial();

  // Data access
  int getFaceX();
  int getFaceY();
  String getColor();
  String getQrCode();
  String getCard();
  bool isFaceValid();
  int getLineValid();
  int getLineOffset();
  int getLineAngle();

private:
  uint8_t _rxPin, _txPin;

  // Common serial member (type depends on the platform)
  AiCamSerial _espSerial;

  // Internal data
  EspData _data;
  String _espLine;   // Receive buffer
  String _usbLine;   // USB command buffer

  // Internal helper functions
  bool parseEspResponse(const String &strData, String &mode, String &data);
  void updateEspData(const String &mode, const String &data);
};

#endif