#pragma once
#include <Arduino.h>

namespace hermes {

struct Reply {
  bool ok = false;
  int httpCode = 0;
  String content;
  String error;
};

bool begin();
bool healthCheck(uint32_t timeoutMs = 3000);
Reply chat(const String& userText, uint32_t timeoutMs = 120000);
void clearHistory();
size_t historyCount();
String historyLine(size_t index);  // "U: ..." / "A: ..."

}  // namespace hermes
