/*
 * config.h - Configuration and Pin Definitions
 * Waveshare ESP32-S3-SIM7670G GNSS Data Logger
 * 
 * ========== AT COMMAND VALUE REFERENCE ==========
 * Source: SIM767XX Series AT Command Manual V1.01
 * https://files.waveshare.com/wiki/SIM7670G-LTE-Cat-1-GNSS-HAT/
 *
 * Network Mode (AT+CNMP):
 *   2  = Automatic
 *   13 = GSM only
 *   38 = LTE only
 *   51 = GSM/LTE only
 *
 * GNSS Fix Status (CGNSSINFO field 0):
 *   0 = No fix
 *   1 = 1D fix (time only)
 *   2 = 2D fix (lat/lon)
 *   3 = 3D fix (lat/lon/altitude)
 *
 * Registration Status (AT+CREG):
 *   0 = Not registered, not searching
 *   1 = Registered (home network)
 *   2 = Searching
 *   3 = Registration denied
 *   4 = Unknown
 *   5 = Registered (roaming)
 *   8 = Emergency services only
 *
 * SIM Status (getSimStatus):
 *   1 = SIM ready
 *   3 = SIM ready (alternate)
 *
 * Operator Status (AT+COPS=?):
 *   0 = Unknown, 1 = Available, 2 = Current, 3 = Forbidden
 *
 * Access Technology:
 *   0 = GSM, 2 = UTRAN (3G), 7 = LTE, 8 = LTE-M, 9 = NB-IoT
 *
 * IMEI: Standard length is exactly 15 digits (3GPP TS 23.003)
 * ================================================
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==================== PIN CONFIGURATION ====================

// RGB LED
#define RGB_LED_PIN 38

// SIM7670G Module UART
#define SIM7670_RX_PIN 17
#define SIM7670_TX_PIN 18
#define SIM7670_BAUD 115200

// SD Card (SD_MMC mode)
#define SD_MMC_CLK 5
#define SD_MMC_CMD 4
#define SD_MMC_D0 6
#define SD_CD_PIN 46

// ==================== TIMING CONFIGURATION ====================

// How often to save GPS data (milliseconds)
const unsigned long SAVE_INTERVAL = 5000;

// How often to request GNSS info (milliseconds)
const unsigned long GNSS_REQUEST_INTERVAL = 2000;

// ==================== NETWORK CONFIGURATION ====================

// Cellular APN - Change to match your carrier
// Common APNs:
//   Telenor NO: "telenor.smart" or "telenor"
//   eIOT Club: "data.eiotclub.com"
//   Hologram: "hologram"
//   T-Mobile US: "fast.t-mobile.com"
//   AT&T US: "broadband"
extern const char APN[];

// Manual Carrier Selection (leave empty for automatic network scan)
// Examples: "310410" (AT&T), "310260" (T-Mobile), "311480" (Verizon)
extern const char MANUAL_OPERATOR[];

// MQTT Broker Settings
extern const char MQTT_SERVER[];
const int MQTT_PORT = 1883;

// ==================== LOGGING CONFIGURATION ====================

// Set to false = only log when commanded via MQTT
// Set to true = auto-log every SAVE_INTERVAL milliseconds
extern const bool AUTO_LOG_GPS;

// ==================== US CARRIER CODES (MCC+MNC) ====================

#define CARRIER_TMOBILE   "310260"
#define CARRIER_ATT       "310410"
#define CARRIER_VERIZON   "311480"

// ==================== GPS DATA STRUCTURE ====================

struct GPSData {
  String dateStr = "";
  String timeStr = "";
  float latitude = 0.0;
  float longitude = 0.0;
  float altitude = 0.0;
  int satellites = 0;
  bool valid = false;
};

// ==================== SHARED STATE (extern declarations) ====================
// Note: Hardware object externs are declared in their respective .cpp files
// to avoid issues with template class forward declarations

// Status flags
extern bool sdCardReady;
extern bool gpsTimeValid;
extern bool gnssEnabled;
extern bool mqttEnabled;
extern bool cellularConnected;

// GPS data
extern GPSData gpsData;

// File handling
extern String dataFileName;
extern bool filenameSet;

// MQTT topics
extern String topic_listen;
extern String topic_speak;

#endif // CONFIG_H

