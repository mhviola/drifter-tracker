/*
 * gps.cpp - GPS/GNSS Handling Functions Implementation
 */

#include "gps.h"
#include "config.h"
#include "storage.h"
#include <sys/time.h>

// Include TinyGSM BEFORE declaring extern - template classes need full definition
#define TINY_GSM_MODEM_SIM7600
#include <TinyGsmClient.h>
#include <TinyGPSPlus.h>

// External references to hardware objects (defined in main.cpp)
extern HardwareSerial sim7670Serial;
extern TinyGsm modem;
extern TinyGPSPlus gps;

// External state variables
extern GPSData gpsData;
extern bool gpsTimeValid;
extern bool gnssEnabled;
extern bool cellularConnected;
extern bool sdCardReady;
extern bool filenameSet;
extern String dataFileName;

// ========== URL ENCODING HELPER ==========

String urlEncode(String str) {
  String encoded = "";
  char c;
  for (size_t i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (c == ' ') {
      encoded += '+';
    } else if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else {
      encoded += '%';
      char hex[3];
      sprintf(hex, "%02X", c);
      encoded += hex;
    }
  }
  return encoded;
}

// ========== GNSS INITIALIZATION ==========

void initGNSS() {
  Serial.println("=== GNSS Initialization ===");
  Serial.println("Starting GNSS (before cellular)...");
  
  // Send GNSS initialization AT commands
  sim7670Serial.println("AT");  // Wake up modem
  delay(500);
  
  // CGNSSPWR: 0=off, 1=on - Power on the GNSS receiver
  sim7670Serial.println("AT+CGNSSPWR=1");
  delay(1000);
  
  // CGNSSMODE: 1=GPS+GLONASS+Galileo+Beidou (all constellations)
  sim7670Serial.println("AT+CGNSSMODE=1");
  delay(500);
  
  // CGNSSTST: 0=stop, 1=start - Start NMEA sentence output
  sim7670Serial.println("AT+CGNSSTST=1");
  delay(500);
  
  gnssEnabled = true;
  Serial.println("✓ GNSS Started (will get fix in background)\n");
}

// ========== TIME FUNCTIONS ==========

void setSystemTimeFromGPS() {
  if (!gpsData.valid || gpsData.dateStr.length() < 6 || gpsData.timeStr.length() < 6) {
    return;
  }
  
  // Parse date (DDMMYY)
  int day = gpsData.dateStr.substring(0, 2).toInt();
  int month = gpsData.dateStr.substring(2, 4).toInt();
  int year = 2000 + gpsData.dateStr.substring(4, 6).toInt();
  
  // Parse time (HHMMSS)
  int hour = gpsData.timeStr.substring(0, 2).toInt();
  int minute = gpsData.timeStr.substring(2, 4).toInt();
  int second = gpsData.timeStr.substring(4, 6).toInt();
  
  struct tm timeinfo;
  timeinfo.tm_year = year - 1900;
  timeinfo.tm_mon = month - 1;
  timeinfo.tm_mday = day;
  timeinfo.tm_hour = hour;
  timeinfo.tm_min = minute;
  timeinfo.tm_sec = second;
  timeinfo.tm_isdst = 0;
  
  time_t t = mktime(&timeinfo);
  struct timeval tv;
  tv.tv_sec = t;
  tv.tv_usec = 0;
  settimeofday(&tv, NULL);
  
  Serial.println("✓ System time set from GPS");
}

// ========== GNSS PARSING ==========

void parseGNSSInfo(String response) {
  if (!response.startsWith("+CGNSSINFO:")) return;
  
  response = response.substring(12);
  
  int fieldIndex = 0;
  int lastComma = -1;
  const int MAX_FIELDS = 20;
  String fields[MAX_FIELDS];
  
  // Parse comma-separated fields with bounds checking
  for (size_t i = 0; i < response.length(); i++) {
    if (response.charAt(i) == ',' || i == response.length() - 1) {
      if (i == response.length() - 1) i++;
      if (fieldIndex >= MAX_FIELDS) break;  // Bounds check BEFORE assignment
      fields[fieldIndex++] = response.substring(lastComma + 1, i);
      lastComma = i;
    }
  }
  
  // GNSS fix status: 0=no fix, 1=1D, 2=2D fix, 3=3D fix
  // Need at least 2D fix (status >= 2) for valid lat/lon
  int status = fields[0].toInt();
  if (status < 2) {
    gpsData.valid = false;
    return;
  }
  
  if (fields[5].length() > 0 && fields[7].length() > 0) {
    gpsData.latitude = fields[5].toFloat();
    if (fields[6] == "S") gpsData.latitude = -gpsData.latitude;
    
    gpsData.longitude = fields[7].toFloat();
    if (fields[8] == "W") gpsData.longitude = -gpsData.longitude;
  }
  
  if (fields[9].length() >= 6) {
    gpsData.dateStr = fields[9];
  }
  
  if (fields[10].length() >= 6) {
    gpsData.timeStr = fields[10].substring(0, 6);
  }
  
  if (fields[11].length() > 0) {
    gpsData.altitude = fields[11].toFloat();
  }
  
  gpsData.satellites = fields[1].toInt();
  gpsData.valid = true;
  
  if (!gpsTimeValid) {
    Serial.println("\n✓✓✓ GPS TIME LOCK ACQUIRED! ✓✓✓");
    Serial.printf("Location: %.6f, %.6f\n", gpsData.latitude, gpsData.longitude);
    
    String day = gpsData.dateStr.substring(0, 2);
    String month = gpsData.dateStr.substring(2, 4);
    String year = "20" + gpsData.dateStr.substring(4, 6);
    Serial.printf("DateTime: %s-%s-%s %s:%s:%s UTC\n", 
                  year.c_str(), month.c_str(), day.c_str(),
                  gpsData.timeStr.substring(0, 2).c_str(),
                  gpsData.timeStr.substring(2, 4).c_str(),
                  gpsData.timeStr.substring(4, 6).c_str());
    Serial.printf("Satellites: %d\n", gpsData.satellites);
    
    setSystemTimeFromGPS();
    
    if (!filenameSet && sdCardReady) {
      String yy = gpsData.dateStr.substring(4, 6);
      String mm = gpsData.dateStr.substring(2, 4);
      String dd = gpsData.dateStr.substring(0, 2);
      dataFileName = "/log_" + yy + mm + dd + "_" + gpsData.timeStr + ".txt";
      filenameSet = true;
      Serial.printf("Log file: %s\n", dataFileName.c_str());
    }
    
    Serial.println("Now logging data!\n");
    gpsTimeValid = true;
  }
}

// ========== GNSS DATA PROCESSING ==========

void processGNSSData() {
  static String lineBuffer = "";
  
  while (sim7670Serial.available() > 0) {
    char c = sim7670Serial.read();
    gps.encode(c);
    
    if (c == '\n' || c == '\r') {
      if (lineBuffer.length() > 0) {
        if (lineBuffer.startsWith("+CGNSSINFO:")) {
          parseGNSSInfo(lineBuffer);
        }
        lineBuffer = "";
      }
    } else {
      lineBuffer += c;
    }
  }
  
  if (gps.time.isValid() && gps.date.isValid() && !gpsTimeValid) {
    Serial.println("\n✓✓✓ GPS TIME LOCK (NMEA)! ✓✓✓");
    
    struct tm timeinfo;
    timeinfo.tm_year = gps.date.year() - 1900;
    timeinfo.tm_mon = gps.date.month() - 1;
    timeinfo.tm_mday = gps.date.day();
    timeinfo.tm_hour = gps.time.hour();
    timeinfo.tm_min = gps.time.minute();
    timeinfo.tm_sec = gps.time.second();
    timeinfo.tm_isdst = 0;
    
    time_t t = mktime(&timeinfo);
    struct timeval tv;
    tv.tv_sec = t;
    tv.tv_usec = 0;
    settimeofday(&tv, NULL);
    Serial.println("✓ System time set from GPS (NMEA)");
    
    if (!filenameSet && sdCardReady) {
      char filename[40];
      sprintf(filename, "/log_%02d%02d%02d_%02d%02d%02d.txt",
              gps.date.year() % 100, gps.date.month(), gps.date.day(),
              gps.time.hour(), gps.time.minute(), gps.time.second());
      dataFileName = String(filename);
      filenameSet = true;
      Serial.printf("Log file: %s\n", dataFileName.c_str());
    }
    
    gpsTimeValid = true;
  }
}

void requestGNSSInfo() {
  static int requestCount = 0;
  requestCount++;
  
  // Use modem.sendAT if cellular is connected, otherwise direct serial
  if (cellularConnected) {
    modem.sendAT("+CGNSSINFO");
    String response = "";
    if (modem.waitResponse(1000, response) == 1) {
      // Debug: show we got a response every 10th request
      if (requestCount % 10 == 0) {
        Serial.printf("[GPS] Request #%d - Response received\n", requestCount);
      }
      
      // Parse the response directly
      if (response.indexOf("+CGNSSINFO:") >= 0) {
        int startIdx = response.indexOf("+CGNSSINFO:");
        int endIdx = response.indexOf('\n', startIdx);
        if (endIdx == -1) endIdx = response.length();
        if (endIdx > startIdx) {
          String gnssLine = response.substring(startIdx, endIdx);
          gnssLine.trim();
          
          // Debug: show GPS line every 10th request
          if (requestCount % 10 == 0) {
            Serial.println("[GPS] Data: " + gnssLine.substring(0, min(80, (int)gnssLine.length())));
          }
          
          parseGNSSInfo(gnssLine);
        }
      } else if (requestCount % 10 == 0) {
        Serial.println("[GPS] No CGNSSINFO in response");
      }
    } else if (requestCount % 10 == 0) {
      Serial.println("[GPS] No response from modem");
    }
  } else {
    sim7670Serial.println("AT+CGNSSINFO");
    delay(200);
  }
}

// ========== STATUS FUNCTIONS ==========

String getCurrentDateTime() {
  if (gpsData.valid && gpsData.dateStr.length() >= 6 && gpsData.timeStr.length() >= 6) {
    String day = gpsData.dateStr.substring(0, 2);
    String month = gpsData.dateStr.substring(2, 4);
    String year = "20" + gpsData.dateStr.substring(4, 6);
    
    String formatted = year + "-" + month + "-" + day + " " +
                      gpsData.timeStr.substring(0, 2) + ":" +
                      gpsData.timeStr.substring(2, 4) + ":" +
                      gpsData.timeStr.substring(4, 6);
    return formatted;
  }
  
  if (gps.time.isValid() && gps.date.isValid()) {
    char buffer[30];
    sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
            gps.date.year(), gps.date.month(), gps.date.day(),
            gps.time.hour(), gps.time.minute(), gps.time.second());
    return String(buffer);
  }
  
  return "NO_GPS_FIX";
}

String getGPSStatus() {
  String status = "DateTime: " + getCurrentDateTime() + " | ";
  
  if (gpsData.valid) {
    status += "Sats: " + String(gpsData.satellites) + " | ";
    status += "Lat: " + String(gpsData.latitude, 6) + ", ";
    status += "Lon: " + String(gpsData.longitude, 6);
    status += ", Alt: " + String(gpsData.altitude, 1) + "m";
  } else if (gps.location.isValid()) {
    if (gps.satellites.isValid()) {
      status += "Sats: " + String(gps.satellites.value()) + " | ";
    }
    status += "Lat: " + String(gps.location.lat(), 6) + ", ";
    status += "Lon: " + String(gps.location.lng(), 6);
    if (gps.altitude.isValid()) {
      status += ", Alt: " + String(gps.altitude.meters(), 1) + "m";
    }
  } else {
    status += "Sats: N/A | Location: Waiting for fix...";
  }
  
  return status;
}

