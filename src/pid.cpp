#include "pid.h"

#include <cmath>

void PidController::setGains(float kp, float ki, float kd) {
  kp_ = kp;
  ki_ = ki;
  kd_ = kd;
}

void PidController::reset() {
  integral_ = 0.0f;
  lastError_ = 0.0f;
}

float PidController::compute(float error, float dtSec, float outMin, float outMax) {
  if (dtSec <= 0.0f || !std::isfinite(dtSec)) {
    return std::fmin(std::fmax(0.0f, outMin), outMax);
  }

  integral_ += error * dtSec;

  const float p = kp_ * error;
  const float i = ki_ * integral_;
  const float d = kd_ * (error - lastError_) / dtSec;
  lastError_ = error;

  float u = p + i + d;

  if (u > outMax) {
    u = outMax;
    integral_ -= error * dtSec;
  } else if (u < outMin) {
    u = outMin;
    integral_ -= error * dtSec;
  }

  return u;
}
