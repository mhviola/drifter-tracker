/*
 * GPS/GNSS Diagnostic Test
 * Tests ONLY the GPS functionality - no cellular, no MQTT
 * 
 * HARDWARE CHECKLIST BEFORE RUNNING:
 * 1. GPS antenna connected to GNSS socket (white connector)
 * 2. 4G DIP switch ON (back of board - powers the SIM7670G)
 * 3. Device powered via USB-C
 * 4. GPS antenna placed OUTDOORS or by window (GPS doesn't work indoors!)
 * 
 * This test will:
 * - Send AT commands to enable GNSS
 * - Show all raw NMEA data from GPS
 * - Show parsed GPS coordinates when available
 * - Display diagnostic info every 5 seconds
 */

#include <Arduino.h>
#include <TinyGPSPlus.h>
#include <Adafruit_NeoPixel.h>

// Pin Configuration
#define RGB_LED_PIN 38
#define SIM7670_RX_PIN 17
#define SIM7670_TX_PIN 18
#define SIM7670_BAUD 115200

// Hardware objects
Adafruit_NeoPixel rgbLED(1, RGB_LED_PIN, NEO_GRB + NEO_KHZ800);
HardwareSerial sim7670Serial(1);
TinyGPSPlus gps;

// Timing
unsigned long lastStatusPrint = 0;
unsigned long lastGNSSRequest = 0;
unsigned long startTime = 0;
const unsigned long statusInterval = 5000;  // Print status every 5 seconds
const unsigned long gnssRequestInterval = 2000;  // Request GNSS info every 2 seconds

// Status tracking
int nmeaSentencesReceived = 0;
int cgnssInfoReceived = 0;
bool gnssEnabled = false;
String lastError = "";

// ========== LED FUNCTIONS ==========

void setLED(uint8_t r, uint8_t g, uint8_t b) {
  rgbLED.setPixelColor(0, rgbLED.Color(r, g, b));
  rgbLED.show();
}

void ledBlue() {
  setLED(0, 0, 255);  // Blue = searching for GPS
}

void ledGreen() {
  setLED(0, 255, 0);  // Green = GPS locked
}

void ledRed() {
  setLED(255, 0, 0);  // Red = error/no data
}

void ledYellow() {
  setLED(255, 200, 0);  // Yellow = initializing
}

// ========== AT COMMAND FUNCTIONS ==========

void sendATCommand(String command, int timeout = 2000, bool showResponse = true) {
  Serial.println("\n>> SENDING: " + command);
  sim7670Serial.println(command);
  
  unsigned long start = millis();
  String response = "";
  
  while (millis() - start < timeout) {
    while (sim7670Serial.available()) {
      char c = sim7670Serial.read();
      response += c;
      if (showResponse) {
        Serial.print(c);
      }
    }
    delay(10);
  }
  
  if (response.length() == 0) {
    Serial.println("<< NO RESPONSE (this might be a problem!)");
    lastError = "No response to: " + command;
  } else if (response.indexOf("ERROR") >= 0) {
    Serial.println("<< ERROR RECEIVED");
    lastError = "Error on: " + command;
  } else {
    Serial.println("<< Response received OK");
  }
  Serial.println();
}

void initGNSS() {
  Serial.println("\n========================================");
  Serial.println("  INITIALIZING GNSS");
  Serial.println("========================================\n");
  
  ledYellow();
  
  // Test basic communication
  Serial.println("Step 1: Testing modem communication...");
  sendATCommand("AT");
  delay(500);
  
  // Check if GNSS is already powered
  Serial.println("Step 2: Checking GNSS power status...");
  sendATCommand("AT+CGNSSPWR?");
  delay(500);
  
  // Power on GNSS
  Serial.println("Step 3: Powering on GNSS...");
  sendATCommand("AT+CGNSSPWR=1", 3000);
  delay(1000);
  
  // Enable AGPS (Assisted GPS for faster fix)
  Serial.println("Step 4: Enabling AGPS...");
  sendATCommand("AT+CAGPS=1", 2000);
  delay(500);
  
  // Set GNSS mode (GPS + GLONASS + Galileo + Beidou)
  Serial.println("Step 5: Setting GNSS mode (all satellites)...");
  sendATCommand("AT+CGNSSMODE=1", 2000);
  delay(500);
  
  // Enable GNSS auto-start
  Serial.println("Step 6: Enabling GNSS auto-start...");
  sendATCommand("AT+CGPSAUTO=1", 2000);
  delay(500);
  
  // Start GNSS data output
  Serial.println("Step 7: Starting GNSS data stream...");
  sendATCommand("AT+CGNSSTST=1", 3000);
  delay(500);
  
  // Request first GNSS info
  Serial.println("Step 8: Requesting GNSS info...");
  sendATCommand("AT+CGNSSINFO", 2000);
  
  gnssEnabled = true;
  ledBlue();  // Blue = searching
  
  Serial.println("\n========================================");
  Serial.println("  GNSS INITIALIZED");
  Serial.println("  Now listening for GPS data...");
  Serial.println("  LED: Blue = Searching for satellites");
  Serial.println("  LED: Green = GPS locked!");
  Serial.println("========================================\n");
}

// ========== GPS DATA PROCESSING ==========

void processGPSData() {
  static String lineBuffer = "";
  static unsigned long lastRawOutput = 0;
  
  while (sim7670Serial.available() > 0) {
    char c = sim7670Serial.read();
    
    // Feed to TinyGPS parser
    if (gps.encode(c)) {
      nmeaSentencesReceived++;
    }
    
    // Build line buffer to detect AT responses
    if (c == '\n' || c == '\r') {
      if (lineBuffer.length() > 0) {
        
        // Show all NMEA sentences (for debugging)
        if (lineBuffer.startsWith("$")) {
          if (millis() - lastRawOutput > 10000) {  // Only show every 10 sec to avoid spam
            Serial.println("RAW NMEA: " + lineBuffer);
            lastRawOutput = millis();
          }
        }
        
        // Count CGNSSINFO responses
        if (lineBuffer.startsWith("+CGNSSINFO:")) {
          cgnssInfoReceived++;
          Serial.println("CGNSSINFO: " + lineBuffer);
        }
        
        lineBuffer = "";
      }
    } else {
      lineBuffer += c;
    }
  }
}

void printStatusReport() {
  unsigned long uptime = (millis() - startTime) / 1000;
  
  Serial.println("\n╔════════════════════════════════════════════════════════════╗");
  Serial.println("║               GPS DIAGNOSTIC STATUS REPORT                ║");
  Serial.println("╠════════════════════════════════════════════════════════════╣");
  Serial.printf("║ Uptime: %lu seconds\n", uptime);
  Serial.printf("║ NMEA sentences received: %d\n", nmeaSentencesReceived);
  Serial.printf("║ CGNSSINFO responses: %d\n", cgnssInfoReceived);
  
  if (lastError.length() > 0) {
    Serial.println("║ Last Error: " + lastError);
  }
  
  Serial.println("╠════════════════════════════════════════════════════════════╣");
  Serial.println("║ GPS STATUS:");
  
  if (gps.location.isValid()) {
    Serial.println("║ ✓✓✓ GPS LOCK ACQUIRED! ✓✓✓");
    Serial.printf("║ Latitude:  %.6f\n", gps.location.lat());
    Serial.printf("║ Longitude: %.6f\n", gps.location.lng());
    
    if (gps.altitude.isValid()) {
      Serial.printf("║ Altitude:  %.1f meters\n", gps.altitude.meters());
    }
    
    if (gps.satellites.isValid()) {
      Serial.printf("║ Satellites: %d\n", gps.satellites.value());
    }
    
    if (gps.hdop.isValid()) {
      Serial.printf("║ HDOP (accuracy): %.2f\n", gps.hdop.hdop());
    }
    
    if (gps.date.isValid() && gps.time.isValid()) {
      Serial.printf("║ GPS Time: %04d-%02d-%02d %02d:%02d:%02d UTC\n",
                    gps.date.year(), gps.date.month(), gps.date.day(),
                    gps.time.hour(), gps.time.minute(), gps.time.second());
    }
    
    ledGreen();  // GREEN = Success!
    
  } else {
    Serial.println("║ ⏳ Waiting for GPS fix...");
    
    if (gps.satellites.isValid()) {
      Serial.printf("║ Satellites visible: %d\n", gps.satellites.value());
      if (gps.satellites.value() > 0) {
        Serial.println("║ → Satellites detected! Fix coming soon...");
      }
    } else {
      Serial.println("║ Satellites: No data yet");
    }
    
    if (nmeaSentencesReceived > 0) {
      Serial.printf("║ → Receiving NMEA data (%d sentences)\n", nmeaSentencesReceived);
    } else {
      Serial.println("║ ⚠️  NO NMEA DATA RECEIVED");
      Serial.println("║ → Check: Is 4G DIP switch ON?");
      Serial.println("║ → Check: Is GPS antenna connected?");
    }
    
    if (cgnssInfoReceived > 0) {
      Serial.printf("║ → Receiving CGNSSINFO (%d responses)\n", cgnssInfoReceived);
    }
    
    if (uptime > 120 && nmeaSentencesReceived == 0) {
      Serial.println("║ ⚠️  WARNING: No GPS data after 2 minutes");
      Serial.println("║ → Likely HARDWARE issue");
      ledRed();
    } else {
      ledBlue();  // Blue = still searching
    }
  }
  
  Serial.println("╠════════════════════════════════════════════════════════════╣");
  Serial.println("║ TROUBLESHOOTING TIPS:");
  Serial.println("║ • GPS needs clear view of sky (won't work indoors!)");
  Serial.println("║ • Place antenna by window or outdoors");
  Serial.println("║ • First fix can take 1-5 minutes");
  Serial.println("║ • Check 4G DIP switch is ON (powers SIM7670G)");
  Serial.println("║ • GPS antenna should be connected to white GNSS port");
  Serial.println("╚════════════════════════════════════════════════════════════╝\n");
}

// ========== MAIN PROGRAM ==========

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n\n");
  Serial.println("╔════════════════════════════════════════════════════════════╗");
  Serial.println("║          GPS/GNSS DIAGNOSTIC TEST PROGRAM                 ║");
  Serial.println("║          Waveshare ESP32-S3-SIM7670G                      ║");
  Serial.println("╚════════════════════════════════════════════════════════════╝");
  Serial.println();
  Serial.println("BEFORE RUNNING THIS TEST, VERIFY:");
  Serial.println("☐ GPS antenna connected to GNSS socket (white connector)");
  Serial.println("☐ 4G DIP switch is ON (back of board)");
  Serial.println("☐ Device is powered via USB-C");
  Serial.println("☐ GPS antenna is OUTDOORS or by window");
  Serial.println();
  Serial.println("Starting in 3 seconds...");
  Serial.println();
  
  delay(3000);
  
  // Initialize LED
  rgbLED.begin();
  ledYellow();
  
  // Initialize serial to SIM7670G
  sim7670Serial.begin(SIM7670_BAUD, SERIAL_8N1, SIM7670_RX_PIN, SIM7670_TX_PIN);
  delay(1000);
  
  // Initialize GNSS
  initGNSS();
  
  startTime = millis();
  lastStatusPrint = millis();
  lastGNSSRequest = millis();
  
  Serial.println("✓ Setup complete. Monitoring GPS...\n");
}

void loop() {
  // Process incoming GPS data
  processGPSData();
  
  unsigned long currentTime = millis();
  
  // Request GNSS info periodically
  if (currentTime - lastGNSSRequest >= gnssRequestInterval) {
    sim7670Serial.println("AT+CGNSSINFO");
    lastGNSSRequest = currentTime;
  }
  
  // Print status report periodically
  if (currentTime - lastStatusPrint >= statusInterval) {
    printStatusReport();
    lastStatusPrint = currentTime;
  }
  
  delay(10);
}

