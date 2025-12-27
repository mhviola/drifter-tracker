/*
 * storage.h - SD Card Storage Functions
 * 
 * Handles:
 *   - SD card initialization
 *   - GPS data logging to CSV files
 */

#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>

// Initialize SD card
void initSDCard();

// Save current GPS data to SD card (CSV format)
void saveDataToSD();

#endif // STORAGE_H

