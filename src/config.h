#pragma once

#include <Arduino.h>

// --- Pins (change for your wiring) ---
// TEC: PWM into N-MOSFET gate driver (low-side or per your schematic).
static constexpr int PIN_TEC_PWM = 25;
// Two separate fans, two separate "P" wires — one GPIO each (do not tie both P to one pin).
static constexpr int PIN_FAN_CPU_PWM = 26;  // CPU fan connector: wire P → this GPIO
static constexpr int PIN_FAN_GPU_PWM = 27;  // GPU fan connector: wire P → this GPIO
// NTC thermistor: mid-node of divider (series resistor to 3V3, NTC to GND).
static constexpr int PIN_NTC_ADC = 34;  // ADC1, input-only

// --- PWM ---
static constexpr uint32_t TEC_PWM_FREQ_HZ = 20000;
static constexpr uint32_t FAN_PWM_FREQ_HZ = 25000;
static constexpr uint8_t PWM_RESOLUTION_BITS = 12;  // 0..4095

// LEDC channel assignment
static constexpr uint8_t LEDC_CH_TEC = 0;
static constexpr uint8_t LEDC_CH_FAN_CPU = 1;
static constexpr uint8_t LEDC_CH_FAN_GPU = 2;

// --- Control loop ---
static constexpr uint32_t CONTROL_PERIOD_MS = 200;
static constexpr float DEFAULT_SETPOINT_C = 20.0f;

// --- PID defaults (output 0..100 % TEC duty) ---
static constexpr float DEFAULT_KP = 8.0f;
static constexpr float DEFAULT_KI = 0.15f;
static constexpr float DEFAULT_KD = 2.0f;

// --- NTC divider (10k NTC @ 25°C, 10k series to 3V3 is common) ---
static constexpr float NTC_R0_OHMS = 10000.0f;
static constexpr float NTC_T0_K = 298.15f;  // 25°C
static constexpr float NTC_BETA = 3950.0f;
static constexpr float NTC_SERIES_OHMS = 10000.0f;
static constexpr float ADC_VREF = 3.3f;

// --- Safety ---
static constexpr float TEMP_SENSOR_MIN_VALID_C = -40.0f;
static constexpr float TEMP_SENSOR_MAX_VALID_C = 85.0f;
static constexpr float TEMP_HOT_CUTOUT_C = 65.0f;   // hot side / fault: TEC off, fans full
static constexpr float TEMP_COLD_FLOOR_C = 2.0f;    // optional: avoid excessive cooling

static constexpr uint8_t FAN_FULL_PERCENT = 100;
static constexpr uint8_t FAN_MIN_PERCENT = 15;
