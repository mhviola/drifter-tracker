/*
 * led.cpp - RGB LED Status Functions Implementation
 */

#include "led.h"
#include "config.h"
#include <Adafruit_NeoPixel.h>

// LED object (defined here, declared extern in config.h)
Adafruit_NeoPixel rgbLED(1, RGB_LED_PIN, NEO_GRB + NEO_KHZ800);

void initLED() {
  rgbLED.begin();
  ledOff();
}

void setLED(uint8_t r, uint8_t g, uint8_t b) {
  rgbLED.setPixelColor(0, rgbLED.Color(r, g, b));
  rgbLED.show();
}

void ledYellow() {
  setLED(255, 200, 0);  // Yellow = connecting
}

void ledGreen() {
  setLED(0, 255, 0);    // Green = connected
}

void ledRed() {
  setLED(255, 0, 0);    // Red = error/disconnected
}

void ledOff() {
  setLED(0, 0, 0);      // Off
}

void flashRed(int times) {
  for (int i = 0; i < times; i++) {
    ledRed();
    delay(200);
    ledOff();
    delay(200);
  }
}

