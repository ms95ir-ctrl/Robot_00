#pragma once

#include "sensor.h"

enum class SafetyMode : uint8_t { Normal = 0, Failsafe };

struct SafetyResult {
  SafetyMode mode;
  bool tecEnable;
  float tecDutyPercent;  // forced 0 in failsafe
  float fanCpuPercent;
  float fanGpuPercent;
};

SafetyResult evaluateSafety(const SensorReading& reading, float pidTecDutyPercent);
