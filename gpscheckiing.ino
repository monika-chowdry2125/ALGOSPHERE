#include <HardwareSerial.h>
#include <TinyGPS++.h>

// GPS UART Setup (UART2 on ESP32)
HardwareSerial gpsSerial(2);  // UART2 for GPS
TinyGPSPlus gps;              // TinyGPS++ parser object

// Timing for display updates
unsigned long lastUpdate = 0;
const unsigned long updateInterval = 1000;  // Update parsed info every 1 second

void setup() {
  // Start Serial Monitor for output (115200 baud)
  Serial.begin(115200);
  delay(1000);  // Wait for Serial to initialize
  
  // Print startup message
  Serial.println("=== ESP32 + NEO-6M V2 GPS Standalone Test ===");
  Serial.println("Hardware Check: VCC=3.3V, GND=GND, GPS TX=GPIO16, GPS RX=GPIO17 (optional)");
  Serial.println("Place GPS antenna outdoors for satellite lock (1-5 min).");
  Serial.println("Raw NMEA data will appear below. Look for $GPGGA sentences.");
  Serial.println("----------------------------------------");
  
  // Initialize GPS UART: 9600 baud (NEO-6M default), RX=GPIO16 (GPS TX), TX=GPIO17 (optional)
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  
  Serial.println("GPS UART started. Waiting for data from GPS TX...");
  Serial.println("If no raw data after 10s, check wiring/power.");
}

void loop() {
  // Read characters from GPS (non-blocking)
  while (gpsSerial.available() > 0) {
    char c = gpsSerial.read();
    
    // Print raw NMEA data to Serial Monitor (e.g., $GPGGA, $GPRMC)
    Serial.print(c);
    
    // Feed character to TinyGPS++ for parsing
    if (gps.encode(c)) {
      // A full NMEA sentence was processed – update display if interval reached
      if (millis() - lastUpdate >= updateInterval) {
        displayGPSInfo();
        lastUpdate = millis();
      }
    }
  }
  
  // Check for no data (after 5s startup)
  static unsigned long noDataTime = 0;
  if (gpsSerial.available() == 0 && millis() > 5000) {
    if (millis() - noDataTime > 5000) {  // Warn every 5s
      Serial.println("\n[WARNING] No GPS data received in 5s.");
      Serial.println("Possible issues: Loose TX wire (GPS TX to GPIO16), low power (check 3.3V),");
      Serial.println("or antenna obstructed (try outdoors). GPS LED should blink.");
      noDataTime = millis();
    }
  }
  
  delay(50);  // Small delay to prevent overwhelming the loop
}

void displayGPSInfo() {
  Serial.println("\n=== Parsed GPS Data ===");
  
  // Check for valid location fix
  if (gps.location.isValid()) {
    Serial.print("Latitude:  ");
    Serial.println(gps.location.lat(), 6);  // e.g., 37.774929
    Serial.print("Longitude: ");
    Serial.println(gps.location.lng(), 6);  // e.g., -122.419418
    Serial.println("Location: VALID");
  } else {
    Serial.println("Location: INVALID (Waiting for fix - need 4+ satellites)");
  }
  
  // Number of satellites
  Serial.print("Satellites in View: ");
  Serial.print(gps.satellites.value());
  if (gps.satellites.value() >= 4) {
    Serial.println(" (Good - Fix Possible!)");
  } else {
    Serial.println(" (Low - Move to open sky)");
  }
  
  // UTC Time (if available)
  if (gps.time.isValid()) {
    Serial.print("UTC Time: ");
    Serial.print(gps.time.hour()); Serial.print(":");
    if (gps.time.minute() < 10) Serial.print("0");
    Serial.print(gps.time.minute()); Serial.print(":");
    if (gps.time.second() < 10) Serial.print("0");
    Serial.println(gps.time.second());  // e.g., 14:30:25
  } else {
    Serial.println("UTC Time: INVALID");
  }
  
  // Altitude (meters above sea level)
  if (gps.altitude.isValid()) {
    Serial.print("Altitude: ");
    Serial.print(gps.altitude.meters());
    Serial.println(" m");
  } else {
    Serial.println("Altitude: INVALID");
  }
  
  // HDOP (Horizontal Dilution of Precision - lower is better accuracy)
  if (gps.hdop.isValid()) {
    Serial.print("HDOP (Accuracy): ");
    Serial.println(gps.hdop.hdop());  // e.g., 1.2 (good <2.0)
  } else {
    Serial.println("HDOP: INVALID");
  }
  
  // Overall status
  if (gps.location.isValid() && gps.satellites.value() >= 4) {
    Serial.println("=== STATUS: GPS HARDWARE WORKING! Valid Fix Achieved ===");
  } else {
    Serial.println("=== STATUS: Searching for Satellites... (Normal during startup) ===");
  }
  
  Serial.println("----------------------------------------");
  
  // Stats on processed data
  Serial.print("Characters Processed: ");
  Serial.print(gps.charsProcessed());
  Serial.print(" | Sentences: ");
  Serial.print(gps.sentencesWithFix());
  Serial.println(" with Fix");
}