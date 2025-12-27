/*
 * cellular.cpp - Cellular and MQTT Functions Implementation
 */

#include "cellular.h"
#include "config.h"
#include "led.h"
#include "gps.h"
#include "storage.h"

// Include TinyGSM BEFORE declaring extern - template classes need full definition
#define TINY_GSM_MODEM_SIM7600
#define TINY_GSM_RX_BUFFER 1024
#include <TinyGsmClient.h>
#include <PubSubClient.h>
#include <TinyGPSPlus.h>
#include "SD_MMC.h"

// External hardware references (defined in main.cpp)
extern HardwareSerial sim7670Serial;
extern TinyGsm modem;
extern TinyGsmClient gsmClient;
extern PubSubClient mqtt;
extern TinyGPSPlus gps;

// External configuration
extern const char APN[];
extern const char MANUAL_OPERATOR[];
extern const char MQTT_SERVER[];

// External state
extern bool cellularConnected;
extern bool mqttEnabled;
extern bool sdCardReady;
extern bool gpsTimeValid;
extern GPSData gpsData;
extern String topic_listen;
extern String topic_speak;
extern String topic_speak_map;
extern String dataFileName;

// ========== MQTT UPLOAD ==========

void uploadLogFile() {
  if (!sdCardReady || !mqtt.connected()) {
    Serial.println("Cannot upload: SD or MQTT not ready");
    mqtt.publish(topic_speak.c_str(), "ERROR: Cannot upload log file");
    return;
  }
  
  Serial.println("=== Log Upload ===");
  mqtt.publish(topic_speak.c_str(), "Starting upload...");
  
  // Check if the current log file exists
  if (!SD_MMC.exists(dataFileName)) {
    // File doesn't exist, try to find any log files
    Serial.printf("File %s not found, searching...\n", dataFileName.c_str());
    
    File root = SD_MMC.open("/");
    File file = root.openNextFile();
    String foundFile = "";
    
    while (file) {
      String fname = String(file.name());
      if (fname.startsWith("/log_") && fname.endsWith(".txt")) {
        foundFile = fname;
        Serial.println("Found: " + foundFile);
        break;
      }
      file = root.openNextFile();
    }
    
    if (foundFile.length() > 0) {
      dataFileName = foundFile;
    } else {
      Serial.println("No log files found on SD card");
      mqtt.publish(topic_speak.c_str(), "ERROR: No log files found");
      return;
    }
  }
  
  Serial.println("Uploading: " + dataFileName);
  File logFile = SD_MMC.open(dataFileName, FILE_READ);
  if (!logFile) {
    Serial.println("Failed to open file");
    mqtt.publish(topic_speak.c_str(), "ERROR: Cannot open file");
    return;
  }
  
  int lineCount = 0;
  String line = "";
  
  while (logFile.available()) {
    char c = logFile.read();
    if (c == '\n') {
      if (line.length() > 0) {
        String payload = "LOG: " + line;
        mqtt.publish(topic_speak.c_str(), payload.c_str());
        lineCount++;
        if (lineCount % 10 == 0) {
          Serial.printf("Sent %d lines...\n", lineCount);
        }
        delay(100); // Prevent flooding
      }
      line = "";
    } else {
      line += c;
    }
  }
  
  // Send last line if exists
  if (line.length() > 0) {
    String payload = "LOG: " + line;
    mqtt.publish(topic_speak.c_str(), payload.c_str());
    lineCount++;
  }
  
  logFile.close();
  
  String summary = "Upload complete: " + String(lineCount) + " lines";
  mqtt.publish(topic_speak.c_str(), summary.c_str());
  Serial.println(summary);
}

// ========== MQTT CALLBACK ==========

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.println("\n📱 Command: " + message);
  
  // GET_LOC command - send current GPS location with Google Maps link
  if (message == "GET_LOC") {
    if (gpsData.valid) {
      // Create Google Maps URL
      String latStr = String(gpsData.latitude, 6);
      String lonStr = String(gpsData.longitude, 6);
      String mapsUrl = "https://www.google.com/maps?q=";
      mapsUrl += urlEncode(latStr) + "," + urlEncode(lonStr);
      
      // Send the maps link first
      mqtt.publish(topic_speak_map.c_str(), mapsUrl.c_str());
      mqtt.loop();  // Process MQTT to ensure message is sent
      delay(100);   // Give cellular network time to transmit
      
      // Then send detailed info
      String details = "Alt: " + String(gpsData.altitude, 1) + "m";
      details += " | Sats: " + String(gpsData.satellites);
      details += " | " + getCurrentDateTime();
      mqtt.publish(topic_speak.c_str(), details.c_str());
      mqtt.loop();  // Process MQTT to ensure message is sent
      
      Serial.println("✓ Location sent: " + mapsUrl);
    } else if (gps.location.isValid()) {
      // Create Google Maps URL
      String latStr = String(gps.location.lat(), 6);
      String lonStr = String(gps.location.lng(), 6);
      String mapsUrl = "https://www.google.com/maps?q=";
      mapsUrl += urlEncode(latStr) + "," + urlEncode(lonStr);
      
      // Send the maps link first
      mqtt.publish(topic_speak_map.c_str(), mapsUrl.c_str());
      mqtt.loop();  // Process MQTT to ensure message is sent
      delay(100);   // Give cellular network time to transmit
      
      // Then send detailed info
      String details = "";
      if (gps.altitude.isValid()) {
        details += "Alt: " + String(gps.altitude.meters(), 1) + "m | ";
      }
      if (gps.satellites.isValid()) {
        details += "Sats: " + String(gps.satellites.value());
      }
      
      if (details.length() > 0) {
        mqtt.publish(topic_speak.c_str(), details.c_str());
        mqtt.loop();  // Process MQTT to ensure message is sent
      }
      
      Serial.println("✓ Location sent: " + mapsUrl);
    } else {
      mqtt.publish(topic_speak.c_str(), "No GPS fix yet");
      Serial.println("⚠️  No GPS fix");
    }
  }
  
  // LOG_NOW command - save current location to SD card
  if (message == "LOG_NOW") {
    if (gpsTimeValid && gpsData.valid) {
      saveDataToSD();
      mqtt.publish(topic_speak.c_str(), "Data logged to SD");
      Serial.println("✓ Data logged");
    } else {
      mqtt.publish(topic_speak.c_str(), "No GPS fix - cannot log");
      Serial.println("⚠️  No GPS fix");
    }
  }
  
  // LAST_CHANCE command - upload all log data
  if (message == "LAST_CHANCE") {
    Serial.println("🚨 LAST_CHANCE - Uploading all data");
    mqtt.publish(topic_speak.c_str(), "LAST_CHANCE: Starting upload...");
    mqtt.loop();  // Process MQTT
    delay(100);   // Give cellular network time to transmit
    
    String status = "Status: " + getGPSStatus();
    mqtt.publish(topic_speak.c_str(), status.c_str());
    mqtt.loop();  // Process MQTT
    delay(100);   // Give cellular network time to transmit
    
    uploadLogFile();
    Serial.println("✓ Upload complete");
  }
}

// ========== MQTT RECONNECTION ==========

void reconnectMQTT() {
  if (!cellularConnected) return;
  
  while (!mqtt.connected()) {
    unsigned long mqttStart = millis();
    Serial.print("MQTT connecting...");
    
    // Use simple generic client ID
    String clientId = "Floater-" + String(random(0xffff), HEX);
    
    if (mqtt.connect(clientId.c_str())) {
      Serial.printf(" ✓ [%lums]\n", millis() - mqttStart);
      Serial.println("Client ID: " + clientId);
      Serial.println("Listen: " + topic_listen);
      Serial.println("Speak: " + topic_speak);
      
      mqtt.subscribe(topic_listen.c_str());
      
      // Send quick online message only (location will be sent in main loop)
      mqtt.publish(topic_speak.c_str(), "Online");
      
      mqttEnabled = true;
      ledGreen();  // GREEN = Connected!
    } else {
      Serial.print(" ✗ (rc=");
      Serial.print(mqtt.state());
      Serial.println(")");
      delay(5000);
    }
  }
}

// ========== CELLULAR INITIALIZATION ==========

void initCellular() {
  Serial.println("\n=== Cellular Connection ===");
  unsigned long startTime = millis();
  unsigned long stepTime = startTime;
  
  delay(1000);  // Give modem 1s to settle after power-up
  Serial.printf("[%lums] Initial delay\n", millis() - stepTime);
  
  stepTime = millis();
  if (!modem.init()) {
    Serial.println("✗ Modem init failed");
    cellularConnected = false;
    return;
  }
  Serial.printf("✓ Modem initialized [%lums]\n", millis() - stepTime);
  
  // Set network mode: 2=Auto, 13=GSM, 38=LTE only, 51=GSM+LTE
  stepTime = millis();
  modem.setNetworkMode(38);  // LTE only for best speed
  delay(2000);
  Serial.printf("[%lums] Network mode set\n", millis() - stepTime);
  
  // Enable roaming
  stepTime = millis();
  modem.sendAT("+CQMTROAMING=1");
  modem.waitResponse();
  Serial.printf("[%lums] Roaming enabled\n", millis() - stepTime);
  
  // Check SIM status: 1=ready, 3=ready (alternate response)
  stepTime = millis();
  int simStatus = modem.getSimStatus();
  if (simStatus != 1 && simStatus != 3) {
    Serial.println("✗ SIM card not ready");
    cellularConnected = false;
    return;
  }
  Serial.printf("✓ SIM ready [%lums]\n", millis() - stepTime);
  
  // Get IMSI
  stepTime = millis();
  String imsi = modem.getIMSI();
  if (imsi.length() > 0) {
    Serial.printf("IMSI: %s [%lums]\n", imsi.c_str(), millis() - stepTime);
  }
  
  // Check if manual operator specified
  bool registered = false;
  const char* carriers[] = {CARRIER_TMOBILE, CARRIER_VERIZON};
  const char* carrierNames[] = {"T-Mobile", "Verizon"};
  int numCarriers = 2;
  
  stepTime = millis();
  if (strlen(MANUAL_OPERATOR) > 0) {
    Serial.printf("Connecting to network %s...\n", MANUAL_OPERATOR);
    // COPS=1,2 means manual selection with numeric format (MCC+MNC)
    modem.sendAT(GF("+COPS=1,2,\""), MANUAL_OPERATOR, GF("\""));
    modem.waitResponse(30000L);  // 30s timeout for carrier selection
    delay(1500);
    Serial.printf("[%lums] Carrier selection\n", millis() - stepTime);
    registered = true; // Will check registration below
  } else {
    // Try carriers in order: T-Mobile first, then Verizon fallback
    for (int carrierIdx = 0; carrierIdx < numCarriers && !registered; carrierIdx++) {
      unsigned long carrierStart = millis();
      Serial.printf("Trying %s (%s)...\n", carrierNames[carrierIdx], carriers[carrierIdx]);
      modem.sendAT("+COPS=1,2,\"", carriers[carrierIdx], "\"");
      modem.waitResponse(30000L);  // 30s timeout for carrier selection
      delay(1500);  // Allow network selection to complete
      
      // Wait for network registration (up to 25 seconds per carrier)
      // Registration status: 0=not registered, 1=home, 2=searching, 3=denied, 5=roaming
      Serial.print("Registering");
      for (int i = 0; i < 25; i++) {
        RegStatus status = modem.getRegistrationStatus();
        
        if (status == REG_OK_HOME || status == REG_OK_ROAMING) {
          Serial.printf(" ✓ [%lums]\n", millis() - carrierStart);
          String cop = modem.getOperator();
          if (cop.length() > 0) {
            Serial.println("Network: " + cop);
          }
          registered = true;
          break;
        }
        
        if (status == REG_DENIED) {
          Serial.printf(" ✗ denied [%lums]\n", millis() - carrierStart);
          Serial.printf("   %s blocked this SIM\n", carrierNames[carrierIdx]);
          break;  // Try next carrier
        }
        
        Serial.print(".");
        delay(1000);
      }
      
      if (!registered) {
        if (carrierIdx < numCarriers - 1) {
          Serial.printf(" timeout [%lums], trying next carrier...\n", millis() - carrierStart);
        } else {
          Serial.printf(" ✗ timeout [%lums]\n", millis() - carrierStart);
        }
      }
    }
  }
  
  // If manual operator or fallback succeeded, do final registration check
  if (strlen(MANUAL_OPERATOR) > 0 || registered) {
    if (strlen(MANUAL_OPERATOR) > 0) {
      // For manual operator, still need to wait for registration
      stepTime = millis();
      Serial.print("Registering");
      for (int i = 0; i < 45; i++) {
        RegStatus status = modem.getRegistrationStatus();
        
        if (status == REG_OK_HOME || status == REG_OK_ROAMING) {
          Serial.printf(" ✓ [%lums]\n", millis() - stepTime);
          String cop = modem.getOperator();
          if (cop.length() > 0) {
            Serial.println("Network: " + cop);
          }
          registered = true;
          break;
        }
        
        if (status == REG_DENIED) {
          Serial.printf(" ✗ denied [%lums]\n", millis() - stepTime);
          Serial.println("⚠️  Network refusing registration");
          Serial.println("   Check SIM roaming is enabled");
          break;
        }
        
        Serial.print(".");
        delay(1000);
      }
    }
  }
  
  if (!registered) {
    Serial.println("✗ Failed to register on any network");
    cellularConnected = false;
    return;
  }
  
  // Connect to GPRS
  stepTime = millis();
  Serial.print("Connecting to ");
  Serial.print(APN);
  Serial.print("...");
  
  if (!modem.gprsConnect(APN)) {
    Serial.println(" ✗");
    cellularConnected = false;
    return;
  }
  
  Serial.printf(" ✓ [%lums]\n", millis() - stepTime);
  
  stepTime = millis();
  if (modem.isGprsConnected()) {
    String ipAddress = modem.getLocalIP();
    Serial.printf("IP: %s [%lums]\n", ipAddress.c_str(), millis() - stepTime);
    cellularConnected = true;
  } else {
    Serial.println("✗ GPRS not connected");
    cellularConnected = false;
    return;
  }
  
  // Setup MQTT
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  
  Serial.printf("✓ Cellular ready [Total: %lums]\n\n", millis() - startTime);
}

// ========== MQTT PROCESSING ==========

void processMQTT() {
  if (cellularConnected) {
    if (!mqtt.connected()) {
      if (mqttEnabled) {
        // MQTT just dropped!
        Serial.println("⚠️  MQTT disconnected!");
        flashRed();  // Flash red to indicate disconnect
        mqttEnabled = false;
      }
      reconnectMQTT();
      if (mqttEnabled) {
        ledGreen();  // Back to green when reconnected
      }
    }
    mqtt.loop(); // Process incoming MQTT messages
  }
}

