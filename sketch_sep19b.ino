#include <TinyGPS++.h>
#include <HardwareSerial.h>

// Create GPS object
TinyGPSPlus gps;

// Use UART1 for GPS (ESP32 pins: RX=16, TX=17)
HardwareSerial gpsSerial(1);

void setup() {
  Serial.begin(115200);                // Serial Monitor
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17); // GPS baud rate & pins

  Serial.println("⏳ Initializing GPS Module...");
}

void loop() {
  // Read data from GPS module
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // Check if location is valid
  if (gps.location.isValid()) {
    Serial.print("📍 Latitude: ");
    Serial.println(gps.location.lat(), 6);
    Serial.print("📍 Longitude: ");
    Serial.println(gps.location.lng(), 6);

    // Show Google Maps Link
    Serial.print("🔗 Google Maps: https://maps.google.com/?q=");
    Serial.print(gps.location.lat(), 6);
    Serial.print(",");
    Serial.println(gps.location.lng(), 6);

    Serial.print("🛰️ Satellites: ");
    Serial.println(gps.satellites.value());

    Serial.print("⏱️ Time (UTC): ");
    if (gps.time.isValid()) {
      Serial.printf("%02d:%02d:%02d\n", gps.time.hour(), gps.time.minute(), gps.time.second());
    } else {
      Serial.println("Invalid");
    }
    Serial.println("---------------------------");
  } else {
    Serial.println("📡 Waiting for GPS signal...");
  }

  delay(1000);
}
