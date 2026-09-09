#pragma once
#include <Arduino.h>

namespace haptic {

// Thin actuator control for J50 via MOSFET gate GPIO.
// Electrical design (voltage/current) is user-owned — firmware only pulses the GPIO.

void init();
void setEnabled(bool enabled);
bool isEnabled();
void pulse(uint16_t ms);
void pattern(uint8_t id);  // 0=none, 1=tap, 2=success, 3=error

}  // namespace haptic
