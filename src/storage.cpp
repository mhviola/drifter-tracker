/*
 * storage.cpp - SD Card Storage Functions Implementation
 */

#include "storage.h"
#include "config.h"
#include "gps.h"
#include "SD_MMC.h"
#include <TinyGPSPlus.h>

// External state
extern bool sdCardReady;
extern GPSData gpsData;
extern String dataFileName;
extern TinyGPSPlus gps;

// ========== SD CARD INITIALIZATION ==========

void initSDCard() {
  Serial.println("\n=== SD Card Initialization ===");
  
  pinMode(SD_CD_PIN, INPUT_PULLUP);
  SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
  
  if (SD_MMC.begin("/sdcard", true)) {
    uint8_t cardType = SD_MMC.cardType();
    if (cardType == CARD_NONE) {
      Serial.println("✗ No SD card detected\n");
      sdCardReady = false;
      return;
    }
    
    uint64_t cardSize = SD_MMC.cardSize() / (1024 * 1024);
    Serial.printf("✓ SD Card: %lluMB\n", cardSize);
    
    sdCardReady = true;
  } else {
    Serial.println("✗ SD init failed\n");
    sdCardReady = false;
  }
}

// ========== DATA LOGGING ==========

void saveDataToSD() {
  String datetime = getCurrentDateTime();
  
  // Build display line for serial (human-readable)
  String displayLine = datetime + " | ";
  
  // Build CSV line for file (comma-separated)
  String csvLine = datetime + ",";
  
  if (gpsData.valid) {
    displayLine += "Lat: " + String(gpsData.latitude, 6) + " | ";
    displayLine += "Lon: " + String(gpsData.longitude, 6) + " | ";
    displayLine += "Alt: " + String(gpsData.altitude, 2) + "m | ";
    displayLine += "Sats: " + String(gpsData.satellites) + " | ";
    
    csvLine += String(gpsData.latitude, 6) + ",";
    csvLine += String(gpsData.longitude, 6) + ",";
    csvLine += String(gpsData.altitude, 2) + ",";
    csvLine += String(gpsData.satellites) + ",";
  } else {
    if (gps.location.isValid()) {
      displayLine += "Lat: " + String(gps.location.lat(), 6) + " | ";
      displayLine += "Lon: " + String(gps.location.lng(), 6) + " | ";
      csvLine += String(gps.location.lat(), 6) + ",";
      csvLine += String(gps.location.lng(), 6) + ",";
    } else {
      csvLine += ",,";
    }
    
    if (gps.altitude.isValid()) {
      displayLine += "Alt: " + String(gps.altitude.meters(), 2) + "m | ";
      csvLine += String(gps.altitude.meters(), 2) + ",";
    } else {
      csvLine += ",";
    }
    
    if (gps.satellites.isValid()) {
      displayLine += "Sats: " + String(gps.satellites.value()) + " | ";
      csvLine += String(gps.satellites.value()) + ",";
    } else {
      csvLine += ",";
    }
  }
  
  displayLine += "Status: OK";
  csvLine += "OK";
  
  Serial.println("📝 " + displayLine);
  
  if (sdCardReady) {
    bool fileExists = SD_MMC.exists(dataFileName);
    
    File dataFile = SD_MMC.open(dataFileName, FILE_APPEND);
    
    if (dataFile) {
      if (!fileExists) {
        dataFile.println("DateTime,Latitude,Longitude,Altitude_m,Satellites,Status");
      }
      
      dataFile.println(csvLine);
      dataFile.close();
      Serial.println("   ✓ Saved to SD: " + String(dataFileName));
    } else {
      Serial.println("   ✗ Failed to write to SD");
    }
  }
}

