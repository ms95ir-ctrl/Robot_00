#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "board_pins.h"

// Minimal FT6336U reader — VERIFIED pins from Freenove Sketch_11/12.
namespace touch {

inline bool begin() {
  Wire.begin(LABIBA_I2C_SDA, LABIBA_I2C_SCL, LABIBA_I2C_HZ);
  pinMode(LABIBA_TOUCH_RST, OUTPUT);
  digitalWrite(LABIBA_TOUCH_RST, LOW);
  delay(10);
  digitalWrite(LABIBA_TOUCH_RST, HIGH);
  delay(50);
  return true;
}

struct Point {
  bool pressed = false;
  uint16_t x = 0;
  uint16_t y = 0;
};

inline Point read() {
  Point p;
  Wire.beginTransmission(0x38);
  Wire.write(0x02);  // TD_STATUS
  if (Wire.endTransmission(false) != 0) return p;
  if (Wire.requestFrom((uint8_t)0x38, (uint8_t)5) < 5) return p;
  uint8_t n = Wire.read() & 0x0F;
  if (n == 0) return p;
  uint8_t xh = Wire.read();
  uint8_t xl = Wire.read();
  uint8_t yh = Wire.read();
  uint8_t yl = Wire.read();
  p.x = ((xh & 0x0F) << 8) | xl;
  p.y = ((yh & 0x0F) << 8) | yl;
  // Portrait 240x320 — clamp
  if (p.x >= LABIBA_SCREEN_W) p.x = LABIBA_SCREEN_W - 1;
  if (p.y >= LABIBA_SCREEN_H) p.y = LABIBA_SCREEN_H - 1;
  p.pressed = true;
  return p;
}

}  // namespace touch
