#include <Arduino.h>

#include <cmath>
#include <cstring>

#include "config.h"
#include "outputs.h"
#include "pid.h"
#include "safety.h"
#include "sensor.h"

static PidController pid;
static float setpointC = DEFAULT_SETPOINT_C;
static float kp = DEFAULT_KP;
static float ki = DEFAULT_KI;
static float kd = DEFAULT_KD;
static uint32_t lastControlMs = 0;

static void printHelp() {
  Serial.println(F("Commands (newline-terminated):"));
  Serial.println(F("  help"));
  Serial.println(F("  s <degC>          set temperature setpoint"));
  Serial.println(F("  p <kp> <ki> <kd>  set PID gains"));
  Serial.println(F("  r                 reset PID integral"));
  Serial.println(F("  status            print setpoint, temp, TEC%, mode"));
}

static void handleLine(const char* line) {
  while (*line == ' ' || *line == '\t') {
    ++line;
  }
  if (line[0] == '\0' || line[0] == '\r') {
    return;
  }

  char cmd[16]{};
  float a = 0.0f, b = 0.0f, c = 0.0f;
  const int n = sscanf(line, "%15s %f %f %f", cmd, &a, &b, &c);

  if (strcasecmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
    printHelp();
    return;
  }
  if (strcasecmp(cmd, "s") == 0 && n >= 2) {
    setpointC = a;
    pid.reset();
    Serial.printf("setpoint = %.2f C\n", setpointC);
    return;
  }
  if (strcasecmp(cmd, "p") == 0 && n >= 4) {
    kp = a;
    ki = b;
    kd = c;
    pid.setGains(kp, ki, kd);
    pid.reset();
    Serial.printf("PID: kp=%.4f ki=%.4f kd=%.4f\n", kp, ki, kd);
    return;
  }
  if (strcasecmp(cmd, "r") == 0) {
    pid.reset();
    Serial.println(F("PID reset"));
    return;
  }
  if (strcasecmp(cmd, "status") == 0) {
    const SensorReading sr = readColdSideTempC();
    if (sr.valid) {
      Serial.printf("setpoint=%.2f C  temp=%.2f C  valid=1\n", setpointC, sr.tempC);
    } else {
      Serial.printf("setpoint=%.2f C  temp=n/a  valid=0\n", setpointC);
    }
    return;
  }

  Serial.println(F("Unknown command. Type: help"));
}

static void processSerial() {
  static char buf[96];
  static size_t len = 0;

  while (Serial.available() > 0) {
    const int ch = Serial.read();
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      buf[len] = '\0';
      handleLine(buf);
      len = 0;
      continue;
    }
    if (len < sizeof(buf) - 1) {
      buf[len++] = static_cast<char>(ch);
    } else {
      len = 0;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("ESP32 Peltier cooler — closed loop (NTC cold side)"));
  sensorInit();
  outputsInit();
  pid.setGains(kp, ki, kd);
  printHelp();
  lastControlMs = millis();
}

void loop() {
  processSerial();

  const uint32_t now = millis();
  const uint32_t dt = now - lastControlMs;
  if (dt < CONTROL_PERIOD_MS) {
    return;
  }
  lastControlMs = now;
  const float dtSec = static_cast<float>(dt) / 1000.0f;

  const SensorReading sr = readColdSideTempC();
  float tecDuty = 0.0f;

  if (sr.valid) {
    // Cold side: increase TEC duty when measured temp is above setpoint.
    const float error = sr.tempC - setpointC;
    tecDuty = pid.compute(error, dtSec, 0.0f, 100.0f);

    // Optional floor: if already colder than target band, back off (clamp).
    if (sr.tempC < TEMP_COLD_FLOOR_C && setpointC > TEMP_COLD_FLOOR_C) {
      tecDuty = std::fmin(tecDuty, 30.0f);
    }
  } else {
    pid.reset();
  }

  const SafetyResult safe = evaluateSafety(sr, tecDuty);

  setTecDutyPercent(safe.tecDutyPercent);
  setFanCpuDutyPercent(safe.fanCpuPercent);
  setFanGpuDutyPercent(safe.fanGpuPercent);

  static uint32_t lastPrint = 0;
  if (now - lastPrint >= 1000) {
    lastPrint = now;
    Serial.printf("[ctl] temp=%.2f sp=%.2f TEC%%=%.1f fans=%.0f/%.0f mode=%s\n",
                  sr.valid ? sr.tempC : NAN, setpointC, safe.tecDutyPercent, safe.fanCpuPercent,
                  safe.fanGpuPercent, safe.mode == SafetyMode::Failsafe ? "FAILSAFE" : "OK");
  }
}
