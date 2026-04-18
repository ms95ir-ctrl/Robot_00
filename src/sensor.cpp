#include "sensor.h"

#include "config.h"

#include <cmath>

void sensorInit() {
  analogSetPinAttenuation(PIN_NTC_ADC, ADC_11db);
}

static float adcVoltage(uint8_t pin) {
  const int raw = analogRead(pin);
  return (static_cast<float>(raw) / 4095.0f) * ADC_VREF;
}

SensorReading readColdSideTempC() {
  SensorReading out{};
  const float v = adcVoltage(PIN_NTC_ADC);
  // Divider: V = Vcc * Rntc / (Rseries + Rntc)  =>  Rntc = Rseries * v / (Vcc - v)
  if (v <= 0.02f || v >= ADC_VREF - 0.02f) {
    out.valid = false;
    return out;
  }
  const float rNtc = NTC_SERIES_OHMS * v / (ADC_VREF - v);
  if (rNtc <= 0.0f || !std::isfinite(rNtc)) {
    out.valid = false;
    return out;
  }
  // Beta parameter equation: 1/T = 1/T0 + (1/B)*ln(R/R0)
  const float invT = (1.0f / NTC_T0_K) + (1.0f / NTC_BETA) * std::log(rNtc / NTC_R0_OHMS);
  if (invT <= 0.0f || !std::isfinite(invT)) {
    out.valid = false;
    return out;
  }
  const float tK = 1.0f / invT;
  out.tempC = tK - 273.15f;
  if (out.tempC < TEMP_SENSOR_MIN_VALID_C || out.tempC > TEMP_SENSOR_MAX_VALID_C) {
    out.valid = false;
    return out;
  }
  out.valid = true;
  return out;
}
