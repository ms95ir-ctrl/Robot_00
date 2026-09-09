#pragma once
// Runtime config for Labiba.
// Secrets live in secrets.h (gitignored). Copy secrets.example.h → secrets.h.

#include "board_pins.h"

// --- Hermes Agent API (Nous Research official defaults) ---
// VERIFIED from https://hermes-agent.nousresearch.com/docs/user-guide/features/api-server
// ASSUMPTION until confirmed against the user's working PC config:
//   host/port/key must match the Linux PC on the iPhone hotspot LAN.
#ifndef LABIBA_HERMES_PORT
#define LABIBA_HERMES_PORT 8642
#endif

#ifndef LABIBA_HERMES_MODEL
#define LABIBA_HERMES_MODEL "hermes-agent"
#endif

// Path is the OpenAI-compatible chat completions endpoint (VERIFIED docs).
#define LABIBA_HERMES_CHAT_PATH "/v1/chat/completions"
#define LABIBA_HERMES_HEALTH_PATH "/health"

// Session continuity header (VERIFIED Hermes API docs).
#define LABIBA_HERMES_SESSION_HEADER "X-Hermes-Session-Id"

// Wi-Fi / Hermes host come from secrets.h
#if __has_include("secrets.h")
#include "secrets.h"
#else
#warning "labiba/include/secrets.h missing — copy secrets.example.h"
#define LABIBA_WIFI_SSID "YOUR_HOTSPOT_SSID"
#define LABIBA_WIFI_PASS "YOUR_HOTSPOT_PASSWORD"
#define LABIBA_HERMES_HOST "172.20.10.2"
#define LABIBA_HERMES_API_KEY "change-me-local-dev"
#endif

#ifndef LABIBA_DEVICE_NAME
#define LABIBA_DEVICE_NAME "Labiba"
#endif

#ifndef LABIBA_SESSION_ID
#define LABIBA_SESSION_ID "labiba-device-1"
#endif

// Haptic: compile-time gate. Off until user confirms GPIO wiring.
#ifndef LABIBA_HAPTIC_ENABLE
#define LABIBA_HAPTIC_ENABLE 0
#endif

// Talk STT bridge URL — UNKNOWN / not invented.
// Leave empty: Talk UI runs state machine + mic capture stub; Chat does Hermes text.
#ifndef LABIBA_STT_URL
#define LABIBA_STT_URL ""
#endif
