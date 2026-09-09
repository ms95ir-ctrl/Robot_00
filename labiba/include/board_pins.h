#pragma once
// Labiba board pins for Freenove ESP32-S3 Display FNK0104B (touch / ILI9341).
// VERIFIED against Freenove_ESP32_S3_Display vendor sources (TFT_eSPI_Setups
// FNK0104AB_2.8_240x320_ILI9341.h + Tutorial_With_Touch sketches).
// Do not substitute a generic ESP32 pinout.

#define LABIBA_BOARD_FNK0104B 1

// Display — TFT_eSPI FNK0104AB setup (VERIFIED)
#define LABIBA_TFT_BL   45
#define LABIBA_TFT_MISO 13
#define LABIBA_TFT_MOSI 11
#define LABIBA_TFT_SCLK 12
#define LABIBA_TFT_CS   10
#define LABIBA_TFT_DC   46
#define LABIBA_TFT_RST  -1

#define LABIBA_SCREEN_W 240
#define LABIBA_SCREEN_H 320

// Capacitive touch FT6336U on shared I2C (VERIFIED Sketch_11/12)
#define LABIBA_I2C_SDA    16
#define LABIBA_I2C_SCL    15
#define LABIBA_TOUCH_RST  18
#define LABIBA_TOUCH_INT  17
#define LABIBA_I2C_HZ     400000

// ES8311 audio path (VERIFIED Sketch_07.2_Echo FNK0104AB branch)
#define LABIBA_I2S_MCK     4
#define LABIBA_I2S_BCK     5
#define LABIBA_I2S_DINT    6
#define LABIBA_I2S_DOUT    8
#define LABIBA_I2S_WS      7
#define LABIBA_AP_ENABLE   1

// microSD MMC (VERIFIED)
#define LABIBA_SD_CLK  38
#define LABIBA_SD_CMD  40
#define LABIBA_SD_D0   39
#define LABIBA_SD_D1   41
#define LABIBA_SD_D2   48
#define LABIBA_SD_D3   47

// Misc onboard (VERIFIED)
#define LABIBA_BAT_ADC_PIN 9
#define LABIBA_WS2812_PIN  42
#define LABIBA_KEY_PIN     0

// Haptic MOSFET gate control — ASSUMPTION / user wiring
// GPIO 2 is unused by Freenove FNK0104AB display/audio/SD/touch defines above.
// Confirm against your J50 + MOSFET harness before enabling LABIBA_HAPTIC_ENABLE.
#ifndef LABIBA_HAPTIC_GPIO
#define LABIBA_HAPTIC_GPIO 2
#endif
