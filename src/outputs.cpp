#include "outputs.h"

#include "config.h"

static uint32_t percentToDuty12(float percent) {
  if (percent <= 0.0f) {
    return 0;
  }
  if (percent >= 100.0f) {
    return (1u << PWM_RESOLUTION_BITS) - 1u;
  }
  const uint32_t maxDuty = (1u << PWM_RESOLUTION_BITS) - 1u;
  return static_cast<uint32_t>((percent / 100.0f) * static_cast<float>(maxDuty) + 0.5f);
}

void outputsInit() {
  ledcSetup(LEDC_CH_TEC, TEC_PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
  ledcAttachPin(PIN_TEC_PWM, LEDC_CH_TEC);

  ledcSetup(LEDC_CH_FAN_CPU, FAN_PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
  ledcAttachPin(PIN_FAN_CPU_PWM, LEDC_CH_FAN_CPU);

  ledcSetup(LEDC_CH_FAN_GPU, FAN_PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
  ledcAttachPin(PIN_FAN_GPU_PWM, LEDC_CH_FAN_GPU);

  setTecDutyPercent(0.0f);
  setFanCpuDutyPercent(static_cast<float>(FAN_MIN_PERCENT));
  setFanGpuDutyPercent(static_cast<float>(FAN_MIN_PERCENT));
}

void setTecDutyPercent(float percent) {
  ledcWrite(LEDC_CH_TEC, percentToDuty12(percent));
}

void setFanCpuDutyPercent(float percent) {
  ledcWrite(LEDC_CH_FAN_CPU, percentToDuty12(percent));
}

void setFanGpuDutyPercent(float percent) {
  ledcWrite(LEDC_CH_FAN_GPU, percentToDuty12(percent));
}
