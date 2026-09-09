#pragma once
// Copy this file to secrets.h and fill with your working hotspot + Hermes values.
// Do NOT commit secrets.h.
//
// Topology (from Labiba handoff): iPhone Personal Hotspot (~172.20.10.x),
// Hermes on Linux PC joined to that hotspot, ESP32 as Wi-Fi client.

#define LABIBA_WIFI_SSID "YOUR_IPHONE_HOTSPOT_SSID"
#define LABIBA_WIFI_PASS "YOUR_HOTSPOT_PASSWORD"

// IP of the Linux PC running Hermes on the hotspot LAN (NOT the iPhone).
#define LABIBA_HERMES_HOST "172.20.10.2"

// Must match API_SERVER_KEY on the Hermes PC.
// Hermes must listen on LAN: API_SERVER_HOST=0.0.0.0 (not only 127.0.0.1).
#define LABIBA_HERMES_API_KEY "change-me-local-dev"
