#include "safety.h"

#include "config.h"

#include <cmath>

SafetyResult evaluateSafety(const SensorReading& reading, float pidTecDutyPercent) {
  SafetyResult r{};
  r.tecDutyPercent = pidTecDutyPercent;
  r.fanCpuPercent = static_cast<float>(FAN_MIN_PERCENT);
  r.fanGpuPercent = static_cast<float>(FAN_MIN_PERCENT);
  r.tecEnable = true;

  if (!reading.valid) {
    r.mode = SafetyMode::Failsafe;
    r.tecEnable = false;
    r.tecDutyPercent = 0.0f;
    r.fanCpuPercent = static_cast<float>(FAN_FULL_PERCENT);
    r.fanGpuPercent = static_cast<float>(FAN_FULL_PERCENT);
    return r;
  }

  if (reading.tempC >= TEMP_HOT_CUTOUT_C) {
    r.mode = SafetyMode::Failsafe;
    r.tecEnable = false;
    r.tecDutyPercent = 0.0f;
    r.fanCpuPercent = static_cast<float>(FAN_FULL_PERCENT);
    r.fanGpuPercent = static_cast<float>(FAN_FULL_PERCENT);
    return r;
  }

  r.mode = SafetyMode::Normal;
  // Scale fan speed with TEC thermal load (simple monotonic map).
  const float load = std::fmin(std::fmax(pidTecDutyPercent, 0.0f), 100.0f);
  const float span = static_cast<float>(FAN_FULL_PERCENT - FAN_MIN_PERCENT);
  const float fan = static_cast<float>(FAN_MIN_PERCENT) + (load / 100.0f) * span;
  r.fanCpuPercent = fan;
  r.fanGpuPercent = fan;

  return r;
}
