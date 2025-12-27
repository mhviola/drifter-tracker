/*
 * cellular.h - Cellular and MQTT Functions Header
 * 
 * Handles:
 *   - Cellular modem initialization
 *   - Network registration
 *   - GPRS connection
 *   - MQTT connection and messaging
 */

#ifndef CELLULAR_H
#define CELLULAR_H

#include <Arduino.h>

// Initialize cellular modem and connect to network
void initCellular();

// Connect/reconnect to MQTT broker
void reconnectMQTT();

// MQTT callback for incoming commands
void mqttCallback(char* topic, byte* payload, unsigned int length);

// Upload log file via MQTT
void uploadLogFile();

// Process MQTT messages (call in loop)
void processMQTT();

#endif // CELLULAR_H

