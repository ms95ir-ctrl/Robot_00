#include "haptic.h"
#include "config.h"
#include <Arduino.h>

namespace haptic {
namespace {
bool g_enabled = true;
bool g_inited = false;
}

void init() {
  pinMode(LABIBA_HAPTIC_GPIO, OUTPUT);
  digitalWrite(LABIBA_HAPTIC_GPIO, LOW);
  g_inited = true;
#if !LABIBA_HAPTIC_ENABLE
  g_enabled = false;
  Serial.println("[haptic] compiled disabled (LABIBA_HAPTIC_ENABLE=0) — GPIO reserved only");
#else
  Serial.printf("[haptic] init GPIO %d (ASSUMPTION — confirm MOSFET wiring)\n", LABIBA_HAPTIC_GPIO);
#endif
}

void setEnabled(bool enabled) {
#if LABIBA_HAPTIC_ENABLE
  g_enabled = enabled;
  if (!enabled) {
    digitalWrite(LABIBA_HAPTIC_GPIO, LOW);
  }
#else
  (void)enabled;
  g_enabled = false;
#endif
}

bool isEnabled() { return g_enabled && g_inited; }

void pulse(uint16_t ms) {
  if (!isEnabled()) return;
  if (ms > 80) ms = 80;  // subtle only — no constant buzz
  digitalWrite(LABIBA_HAPTIC_GPIO, HIGH);
  delay(ms);
  digitalWrite(LABIBA_HAPTIC_GPIO, LOW);
}

void pattern(uint8_t id) {
  if (!isEnabled()) return;
  switch (id) {
    case 1:  // tap
      pulse(18);
      break;
    case 2:  // success
      pulse(16);
      delay(60);
      pulse(22);
      break;
    case 3:  // error
      pulse(12);
      delay(40);
      pulse(12);
      delay(40);
      pulse(12);
      break;
    default:
      break;
  }
}

}  // namespace haptic
