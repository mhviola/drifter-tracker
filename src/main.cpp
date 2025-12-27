/*
 * Waveshare ESP32-S3-SIM7670G GNSS Data Logger
 * Logs GPS data to SD card every 5 seconds with timestamps
 * 
 * Hardware Setup:
 * - GNSS Antenna: Connect to GNSS antenna socket
 * - 4G DIP Switch: Must be ON (powers SIM7670G module)
 * - SD Card: Insert into TF slot
 * 
 * File Structure:
 *   main.cpp     - Setup/loop and global definitions
 *   config.h     - Pin definitions and configuration
 *   led.h/cpp    - RGB LED status functions
 *   gps.h/cpp    - GPS/GNSS handling
 *   cellular.h/cpp - Cellular and MQTT functions
 *   storage.h/cpp  - SD card operations
 */

#include <Arduino.h>
#include "config.h"
#include "led.h"
#include "gps.h"
#include "cellular.h"
#include "storage.h"

// TinyGSM and related libraries
#define TINY_GSM_MODEM_SIM7600
#define TINY_GSM_RX_BUFFER 1024
#include <TinyGsmClient.h>
#include <PubSubClient.h>
#include <TinyGPSPlus.h>
#include <Adafruit_NeoPixel.h>

// ==================== CONFIGURATION VALUES ====================
// (Defined here, declared extern in config.h)

const char APN[] = "data.eiotclub.com";
// Other common APNs:
// Telenor NO: "telenor.smart" or "telenor"
// eIOT Club: "data.eiotclub.com"
// Hologram: "hologram"
// T-Mobile US: "fast.t-mobile.com"
// AT&T US: "broadband"

const char MANUAL_OPERATOR[] = "";
// Examples: "310410" (AT&T), "310260" (T-Mobile), "311480" (Verizon)
// Leave as "" to automatically scan and select best available network

const char MQTT_SERVER[] = "broker.hivemq.com";

const bool AUTO_LOG_GPS = true;
// Set to false = only log when commanded via MQTT
// Set to true = auto-log every SAVE_INTERVAL milliseconds

// ==================== HARDWARE OBJECTS ====================
// (Defined here, declared extern in config.h)

HardwareSerial sim7670Serial(1);
TinyGPSPlus gps;
TinyGsm modem(sim7670Serial);
TinyGsmClient gsmClient(modem);
PubSubClient mqtt(gsmClient);

// Note: rgbLED is defined in led.cpp

// ==================== STATE VARIABLES ====================
// (Defined here, declared extern in config.h)

// Timing
unsigned long lastSaveTime = 0;
unsigned long lastGNSSRequest = 0;

// File handling
String dataFileName = "/datalog.txt";
bool filenameSet = false;

// Status flags
bool sdCardReady = false;
bool gpsTimeValid = false;
bool gnssEnabled = false;
bool mqttEnabled = false;
bool cellularConnected = false;

// GPS data
GPSData gpsData;

// MQTT topics
String topic_listen = "floater/commands";
String topic_speak = "floater/status";
String topic_speak_map = "floater/status/link";

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n========================================");
  Serial.println("  Ocean Floater - GPS Logger");
  Serial.println("  with MQTT Remote Control");
  Serial.println("========================================\n");
  
  // Initialize RGB LED and set to YELLOW (connecting)
  initLED();
  ledYellow();  // Yellow = trying to connect
  Serial.println("LED: Yellow (connecting...)");
  
  // Initialize SD card first (independent of modem)
  initSDCard();
  
  // Initialize SIM7670 serial communication
  Serial.println("\n=== SIM7670G Serial Init ===");
  sim7670Serial.begin(SIM7670_BAUD, SERIAL_8N1, SIM7670_RX_PIN, SIM7670_TX_PIN);
  delay(1000);
  Serial.println("✓ Serial port ready\n");
  
  // Start GNSS BEFORE cellular (so it can get a fix first)
  initGNSS();
  
  // Now initialize cellular (TinyGSM will share the serial port)
  initCellular();
  
  if (cellularConnected) {
    reconnectMQTT();
  }
  
  // Print status summary
  Serial.println("========================================");
  Serial.println("  System Ready!");
  if (mqttEnabled) {
    Serial.println("  MQTT: Connected ✓");
    Serial.println("  Commands: GET_LOC, LOG_NOW, LAST_CHANCE");
    ledGreen();  // GREEN = Success!
    Serial.println("  LED: Green (connected)");
  } else {
    Serial.println("  MQTT: Not connected");
    flashRed();  // Flash RED = Failed
    ledYellow(); // Back to yellow (still trying)
    Serial.println("  LED: Yellow (no MQTT)");
  }
  
  if (AUTO_LOG_GPS) {
    Serial.println("  Mode: Auto-log every 5 sec");
  } else {
    Serial.println("  Mode: Command-only logging");
  }
  Serial.println("========================================\n");
}

// ==================== MAIN LOOP ====================

void loop() {
  // Handle MQTT connection and messages
  processMQTT();
  
  // Process incoming GNSS data
  processGNSSData();
  
  unsigned long currentTime = millis();
  
  // Request GNSS info periodically
  if (currentTime - lastGNSSRequest >= GNSS_REQUEST_INTERVAL) {
    requestGNSSInfo();
    lastGNSSRequest = currentTime;
  }
  
  // Auto-log GPS data if enabled
  if (AUTO_LOG_GPS && currentTime - lastSaveTime >= SAVE_INTERVAL) {
    Serial.println("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    Serial.println(getGPSStatus());
    
    if (gpsTimeValid) {
      saveDataToSD();
    } else {
      Serial.println("⏳ Waiting for GPS fix...");
      // Debug: show if we're getting ANY GPS data
      if (gpsData.satellites > 0) {
        Serial.printf("   → Satellites detected: %d\n", gpsData.satellites);
      }
    }
    
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    lastSaveTime = currentTime;
  }
  
  delay(10);
}
