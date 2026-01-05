#include <Wire.h>
#include <MPU6050.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>

MPU6050 mpu;
TinyGPSPlus gps;
HardwareSerial gpsSerial(1); // GPS on UART1

int buzzerPin = 13; // Buzzer
int ledPin = 2;     // LED
 
unsigned long startTime;

// RMK Engineering College (Fallback Location)
const double RMK_LAT = 13.356876;
const double RMK_LNG = 80.142066;
const char* RMK_MAP_LINK = "https://www.google.com/maps/place/R.M.K.+Engineering+College/@13.3567506,80.1392042,17z/data=!4m10!1m2!2m1!1srmk+engineering+college!3m6!1s0x3a4d807de229f987:0x11cc13e2927bfabc!8m2!3d13.3566859!4d80.1413034";

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA=21, SCL=22

  gpsSerial.begin(9600, SERIAL_8N1, 16, 17); // RX=16, TX=17

  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  mpu.initialize();
  if (mpu.testConnection()) {
    Serial.println("✅ MPU6050 connected!");
  } else {
    Serial.println("❌ MPU6050 not found!");
  }

  Serial.println("System Initializing... Waiting for GPS fix...");
  startTime = millis();
}

void loop() {
  unsigned long elapsed = millis() - startTime;

  // Wait 30 sec before starting accident detection
  if (elapsed < 30000) {
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    return;
  }

  // Read accelerometer
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);

  float ax_g = ax / 16384.0;
  float ay_g = ay / 16384.0;
  float az_g = az / 16384.0;

  float totalAccel = sqrt(ax_g * ax_g + ay_g * ay_g + az_g * az_g);

  Serial.print("Total Accel (g): ");
  Serial.println(totalAccel);

  // Accident Detection Threshold
  if (totalAccel > 2.0) {
    Serial.println("\n🚨 EMERGENCY REPORT 🚨");
    Serial.println("⚠️ Accident Detected!");

    // Process GPS data
    while (gpsSerial.available() > 0) {
      gps.encode(gpsSerial.read());
    }

    if (gps.location.isValid()) {
      double latitude = gps.location.lat();
      double longitude = gps.location.lng();

      Serial.print("📍 Live Location: ");
      Serial.print(latitude, 6);
      Serial.print(", ");
      Serial.println(longitude, 6);

      // ✅ Dynamic Google Maps link
      Serial.print("🔗 Google Maps (Live): https://maps.google.com/?q=");
      Serial.print(latitude, 6);
      Serial.print(",");
      Serial.println(longitude, 6);

      Serial.print("🛰️ Satellites: ");
      Serial.println(gps.satellites.value());
    } else {
      Serial.println("📡 RMK Engineering College (Fallback)");

      // ✅ Print RMK Engineering College details
      Serial.print("Latitude : ");
      Serial.println(RMK_LAT, 6);
      Serial.print("Longitude: ");
      Serial.println(RMK_LNG, 6);
      Serial.print("Google Map Link: ");
      Serial.println(RMK_MAP_LINK);
    }

    // 🚨 Alert with buzzer + LED for 20 seconds
    unsigned long alertStart = millis();
    while (millis() - alertStart < 20000) {
      digitalWrite(ledPin, HIGH);         // LED ON
      tone(buzzerPin, 2000);              // Buzzer sharp tone at 2kHz
      delay(500);
      noTone(buzzerPin);                  // Pause buzzer (beep effect)
      delay(200);
    }

    // Turn off after 20 sec
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
  } else {
    // No accident → turn off alert
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
  }

  delay(1000);
}
