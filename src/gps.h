/*
 * gps.h - GPS/GNSS Handling Functions
 * 
 * Handles:
 *   - GNSS initialization
 *   - Parsing CGNSSINFO responses
 *   - Processing NMEA data
 *   - Time synchronization from GPS
 */

#ifndef GPS_H
#define GPS_H

#include <Arduino.h>
#include "config.h"

// Initialize GNSS (sends AT commands to start GPS)
void initGNSS();

// Process incoming GNSS data from serial
void processGNSSData();

// Request current GNSS info from modem
void requestGNSSInfo();

// Parse CGNSSINFO response string
// Response format: +CGNSSINFO: mode,satellites,,,lat,N/S,lon,E/W,date,time,altitude,...
void parseGNSSInfo(String response);

// Set system time from GPS data
void setSystemTimeFromGPS();

// Get formatted current date/time string (YYYY-MM-DD HH:MM:SS)
String getCurrentDateTime();

// Get formatted GPS status string
String getGPSStatus();

// URL encode a string (for GPS coordinates in URLs)
String urlEncode(String str);

#endif // GPS_H

