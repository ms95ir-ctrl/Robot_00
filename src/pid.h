#pragma once

class PidController {
 public:
  PidController() = default;
  void setGains(float kp, float ki, float kd);
  void reset();
  // error = measurement - setpoint; output clamped to [outMin, outMax]
  float compute(float error, float dtSec, float outMin, float outMax);

 private:
  float kp_ = 0.0f;
  float ki_ = 0.0f;
  float kd_ = 0.0f;
  float integral_ = 0.0f;
  float lastError_ = 0.0f;
};
