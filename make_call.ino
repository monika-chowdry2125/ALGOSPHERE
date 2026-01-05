#include <Wire.h>
#include <HardwareSerial.h>

// MPU6050 I2C address
#define MPU6050_ADDR 0x68

// Updated UART2 pins for SIM900 per your wiring
#define GSM_RX_PIN 16  // ESP32 RX2 connected to GSM TX
#define GSM_TX_PIN 17  // ESP32 TX2 connected to GSM RX

// Alert pins updated per your wiring
#define BUZZER_PIN 25  // ESP32 GPIO25
#define BULB_PIN 26    // ESP32 GPIO26

HardwareSerial gsmSerial(2);  // Using UART2

const char phoneNumber[] = "+916381502231";  // Replace with your phone number including country code

// Accident detection threshold (in g)
const float ACCIDENT_THRESHOLD = 2.5;

// MPU6050 registers
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Accident Detection System Starting...");

  // Initialize buzzer and bulb pins as outputs and turn them off
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BULB_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(BULB_PIN, LOW);

  // Initialize I2C for MPU6050
  Wire.begin();
  mpu6050WakeUp();

  // Initialize SIM900 UART with updated pins
  gsmSerial.begin(9600, SERIAL_8N1, GSM_RX_PIN, GSM_TX_PIN);
  delay(2000);

  // Initialize SIM900 module
  sendCommand("AT", 2000);
  sendCommand("ATE0", 2000);       // Disable echo
  sendCommand("AT+CMGF=1", 2000);  // Set SMS text mode
  waitForNetworkRegistration();

  sendCommand("AT+CSQ", 2000);     // Signal quality
  sendCommand("AT+CCID", 2000);    // SIM card ID

  Serial.println("Setup complete. Monitoring acceleration...");
}

void loop() {
  float ax, ay, az;
  readAcceleration(ax, ay, az);

  // Calculate acceleration magnitude
  float magnitude = sqrt(ax * ax + ay * ay + az * az);

  Serial.print("Accel (g): X=");
  Serial.print(ax, 2);
  Serial.print(" Y=");
  Serial.print(ay, 2);
  Serial.print(" Z=");
  Serial.print(az, 2);
  Serial.print(" | Magnitude=");
  Serial.println(magnitude, 2);

  if (magnitude > ACCIDENT_THRESHOLD) {
    Serial.println("Accident detected! Sending SMS and activating alerts...");

    // Turn ON buzzer and bulb
    digitalWrite(BUZZER_PIN, HIGH);
    digitalWrite(BULB_PIN, HIGH);

    // Prepare SMS message
    String message = "EMERGENCY ALERT!\nAccident detected at RMK Engineering College.\nLatitude: 13.356876, Longitude: 80.142066\nPlease take immediate action!";

    // Print SMS message to Serial Monitor
    Serial.println("SMS Message:");
    Serial.println(message);

    // Send SMS
    sendSMS(phoneNumber, message.c_str());

    // Make alert call
    makeCall(phoneNumber);

    // Keep buzzer and bulb ON for 10 seconds
    delay(10000);

    // Turn OFF buzzer and bulb
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(BULB_PIN, LOW);

    // Wait 30 seconds before next detection to avoid multiple SMS/calls
    delay(30000);
  }

  delay(500);
}

// Wake up MPU6050 by clearing sleep bit
void mpu6050WakeUp() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(MPU6050_PWR_MGMT_1);
  Wire.write(0);
  Wire.endTransmission();
  delay(100);
}

// Read raw acceleration data and convert to g
void readAcceleration(float &ax, float &ay, float &az) {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(MPU6050_ACCEL_XOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU6050_ADDR, 6, true);

  int16_t rawAx = (Wire.read() << 8) | Wire.read();
  int16_t rawAy = (Wire.read() << 8) | Wire.read();
  int16_t rawAz = (Wire.read() << 8) | Wire.read();

  // Convert raw values to g (assuming default sensitivity 16384 LSB/g)
  ax = rawAx / 16384.0;
  ay = rawAy / 16384.0;
  az = rawAz / 16384.0;
}

// Send AT command and print response to Serial Monitor
void sendCommand(const char* cmd, unsigned long delayTime) {
  Serial.print("Sending command: ");
  Serial.println(cmd);
  gsmSerial.println(cmd);
  delay(delayTime);
  while (gsmSerial.available()) {
    String resp = gsmSerial.readStringUntil('\n');
    resp.trim();
    if (resp.length() > 0) {
      Serial.println("SIM900: " + resp);
    }
  }
}

// Wait until SIM900 registers to network
void waitForNetworkRegistration() {
  Serial.println("Waiting for network registration...");
  while (true) {
    gsmSerial.println("AT+CREG?");
    delay(2000);
    while (gsmSerial.available()) {
      String resp = gsmSerial.readStringUntil('\n');
      resp.trim();
      if (resp.length() > 0) {
        Serial.println("SIM900: " + resp);
        if (resp.indexOf("+CREG: 0,1") != -1 || resp.indexOf("+CREG: 0,5") != -1) {
          Serial.println("Network registered.");
          return;
        }
      }
    }
  }
}

// Send SMS message via SIM900
void sendSMS(const char* phone, const char* message) {
  Serial.println("Sending SMS...");

  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(phone);
  gsmSerial.println("\"");

  // Wait for '>' prompt from SIM900
  unsigned long start = millis();
  bool promptReceived = false;
  while (millis() - start < 5000) {
    if (gsmSerial.available()) {
      char c = gsmSerial.read();
      Serial.write(c);  // Print SIM900 response to Serial Monitor
      if (c == '>') {
        promptReceived = true;
        break;
      }
    }
  }

  if (!promptReceived) {
    Serial.println("Error: No prompt '>' received.");
    return;
  }

  gsmSerial.print(message);  // Send SMS text
  gsmSerial.write(26);       // Send Ctrl+Z to indicate end of message

  // Wait for SMS send confirmation
  start = millis();
  while (millis() - start < 10000) {
    if (gsmSerial.available()) {
      String resp = gsmSerial.readStringUntil('\n');
      resp.trim();
      if (resp.length() > 0) {
        Serial.println("SIM900: " + resp);
        if (resp.indexOf("OK") != -1 || resp.indexOf("+CMGS") != -1) {
          Serial.println("SMS sent successfully.");
          return;
        }
        if (resp.indexOf("ERROR") != -1) {
          Serial.println("SMS sending failed.");
          return;
        }
      }
    }
  }

  Serial.println("Timeout waiting for SMS confirmation.");
}

// Make a voice call via SIM900
void makeCall(const char* phone) {
  Serial.println("Making call...");
  gsmSerial.print("ATD");
  gsmSerial.print(phone);
  gsmSerial.println(";");  // Semicolon indicates voice call

  // Wait for some time to let the call ring or be answered
  unsigned long start = millis();
  while (millis() - start < 20000) {  // 20 seconds call duration
    if (gsmSerial.available()) {
      String resp = gsmSerial.readStringUntil('\n');
      resp.trim();
      if (resp.length() > 0) {
        Serial.println("SIM900: " + resp);
        // Optional: Add logic to detect call status here
      }
    }
  }

  // Hang up the call
  Serial.println("Ending call...");
  gsmSerial.println("ATH");  // Hang up command
  delay(2000);
}
