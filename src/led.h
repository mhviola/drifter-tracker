/*
 * led.h - RGB LED Status Functions
 * 
 * LED Color Meanings:
 *   Yellow = Connecting/Initializing
 *   Green  = Connected and working
 *   Red    = Error/Disconnected
 *   Off    = Idle/Sleep
 */

#ifndef LED_H
#define LED_H

#include <Arduino.h>

// Initialize the RGB LED
void initLED();

// Set LED to specific RGB color
void setLED(uint8_t r, uint8_t g, uint8_t b);

// Predefined status colors
void ledYellow();  // Yellow = connecting/initializing
void ledGreen();   // Green = connected and working
void ledRed();     // Red = error/disconnected
void ledOff();     // Turn LED off

// Flash patterns
void flashRed(int times = 3);  // Flash red for errors

#endif // LED_H

