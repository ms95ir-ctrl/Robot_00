#pragma once

#include <Arduino.h>

struct SensorReading {
  bool valid;
  float tempC;
};

void sensorInit();
SensorReading readColdSideTempC();
