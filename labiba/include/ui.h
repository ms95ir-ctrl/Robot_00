#pragma once
#include <Arduino.h>

// Interaction / connection states. User-facing labels are Arabic (ui_strings).
enum class UiState : uint8_t {
  Boot,
  Connecting,
  Offline,
  Idle,
  Listening,
  Transcribing,
  Thinking,
  Speaking,
  Error,
};

enum class Screen : uint8_t {
  Home,
  Menu,
  Talk,
  Chat,
  History,
  Settings,
};

const char* uiStateLabelAr(UiState s);
const char* screenTitleEn(Screen s);

namespace ui {
void begin();
void setState(UiState s);
UiState state();
void setScreen(Screen s);
Screen screen();
void setStatusHint(const String& hintAr);
void setError(const String& errAr);
void appendChat(const String& role, const String& text);  // conversation language as-is
void redraw();
void loop();  // touch + light animation ticks
}  // namespace ui
