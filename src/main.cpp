#include <Arduino.h>

// hello world for ESP32-S3 N16R8
// Onboard addressable RGB LED is on GPIO 48 on most S3 dev boards.
// If yours is elsewhere, change RGB_PIN below.

#define RGB_PIN 48

void setup() {
  Serial.begin(115200);
  delay(500);                 // give the USB CDC port a moment to come up
  Serial.println();
  Serial.println("Hello, world!");
  Serial.println("Board is alive. LED should be cycling colors.");
}

void loop() {
  static const uint8_t colors[][3] = {
    {255, 0, 0},   // red
    {0, 255, 0},   // green
    {0, 0, 255},   // blue
    {0, 0, 0},     // off
  };
  static int i = 0;

  const uint8_t *c = colors[i];
  // neopixelWrite is built into the Arduino-ESP32 core — no library needed.
  rgbLedWrite(RGB_PIN, c[0], c[1], c[2]);

  Serial.printf("color index %d -> R=%d G=%d B=%d\n", i, c[0], c[1], c[2]);

  i = (i + 1) % (sizeof(colors) / sizeof(colors[0]));
  delay(1000);
}