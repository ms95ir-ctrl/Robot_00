#include <Arduino.h>
#include <WiFi.h>

#include "config.h"
#include "haptic.h"
#include "hermes_client.h"
#include "ui.h"
#include "ui_strings.h"

static void connectWifi() {
  ui::setState(UiState::Connecting);
  ui::redraw();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(LABIBA_DEVICE_NAME);
  WiFi.begin(LABIBA_WIFI_SSID, LABIBA_WIFI_PASS);

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 25000) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[wifi] failed");
    ui::setState(UiState::Offline);
    ui::setError(str::kStateOffline);
    return;
  }

  Serial.printf("[wifi] ok %s\n", WiFi.localIP().toString().c_str());

  hermes::begin();
  if (hermes::healthCheck()) {
    Serial.println("[hermes] health ok");
    ui::setState(UiState::Idle);
  } else {
    Serial.println("[hermes] health failed — check API_SERVER_HOST=0.0.0.0 and LAN IP");
    ui::setState(UiState::Offline);
    ui::setError(str::kHermesFailAr);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("=== Labiba (لبيبة) ===");
  Serial.println("Board: Freenove FNK0104B");
  Serial.printf("Hermes target: http://%s:%d\n", LABIBA_HERMES_HOST, LABIBA_HERMES_PORT);

  haptic::init();
  ui::begin();
  connectWifi();
}

void loop() {
  ui::loop();

  // Periodic reconnect / health (quiet)
  static uint32_t lastHealth = 0;
  if (millis() - lastHealth > 15000) {
    lastHealth = millis();
    if (WiFi.status() != WL_CONNECTED) {
      ui::setState(UiState::Offline);
    } else if (ui::state() == UiState::Offline || ui::state() == UiState::Error) {
      if (hermes::healthCheck(1500)) {
        ui::setState(UiState::Idle);
      }
    }
  }
}
