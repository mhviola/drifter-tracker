#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// RGB LED is on Pin 38 (per Waveshare documentation)
#define RGB_LED_PIN 38
#define NUM_PIXELS 1

// Initialize the NeoPixel object
Adafruit_NeoPixel pixels(NUM_PIXELS, RGB_LED_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  delay(100);
  
  Serial.println("System Starting...");

  // Initialize the LED
  pixels.begin();
  pixels.setBrightness(50); // Keep brightness moderate (0-255)
}

void loop() {
  Serial.println("Blinking Red...");
  pixels.setPixelColor(0, pixels.Color(255, 0, 0)); // Red
  pixels.show();
  delay(500);

  Serial.println("Blinking Green...");
  pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // Green
  pixels.show();
  delay(500);

  Serial.println("Blinking Blue...");
  pixels.setPixelColor(0, pixels.Color(0, 0, 255)); // Blue
  pixels.show();
  delay(500);

  Serial.println("LED Off...");
  pixels.setPixelColor(0, pixels.Color(0, 0, 0));   // Off
  pixels.show();
  delay(1000);
}