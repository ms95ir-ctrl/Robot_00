#include "hermes_client.h"
#include "config.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <vector>

namespace hermes {
namespace {

struct Turn {
  String role;  // "user" | "assistant"
  String content;
};

std::vector<Turn> g_history;
constexpr size_t kMaxTurns = 24;

String escapeJson(const String& in) {
  String out;
  out.reserve(in.length() + 8);
  for (size_t i = 0; i < in.length(); ++i) {
    char c = in[i];
    switch (c) {
      case '\\': out += "\\\\"; break;
      case '"': out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<uint8_t>(c) < 0x20) {
          char buf[8];
          snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
          out += buf;
        } else {
          out += c;
        }
    }
  }
  return out;
}

String extractAssistantContent(const String& body) {
  // Minimal parse for choices[0].message.content — no full JSON lib required.
  // Sacred path: OpenAI-compatible Hermes response shape (VERIFIED docs).
  const char* key = "\"content\"";
  int from = 0;
  while (true) {
    int idx = body.indexOf(key, from);
    if (idx < 0) return String();
    int colon = body.indexOf(':', idx + 9);
    if (colon < 0) return String();
    int q1 = body.indexOf('"', colon + 1);
    if (q1 < 0) return String();
    // Skip if this content is inside a tool call / refusal-looking nested field:
    // prefer the last message.content near "assistant".
    int assistant = body.lastIndexOf("\"assistant\"", q1);
    if (assistant >= 0 && assistant < q1) {
      String out;
      for (int i = q1 + 1; i < (int)body.length(); ++i) {
        char c = body[i];
        if (c == '\\' && i + 1 < (int)body.length()) {
          char n = body[i + 1];
          if (n == 'n') { out += '\n'; i++; continue; }
          if (n == 'r') { out += '\r'; i++; continue; }
          if (n == 't') { out += '\t'; i++; continue; }
          if (n == '"' || n == '\\') { out += n; i++; continue; }
          out += n;
          i++;
          continue;
        }
        if (c == '"') break;
        out += c;
      }
      return out;
    }
    from = q1 + 1;
  }
}

String buildPayload(const String& userText) {
  String json = "{";
  json += "\"model\":\"";
  json += LABIBA_HERMES_MODEL;
  json += "\",";
  json += "\"messages\":[";
  json += "{\"role\":\"system\",\"content\":\"You are Labiba (لبيبة), a cute handheld companion. Be warm, concise, and helpful. Reply in the user's language.\"},";
  for (const auto& t : g_history) {
    json += "{\"role\":\"";
    json += t.role;
    json += "\",\"content\":\"";
    json += escapeJson(t.content);
    json += "\"},";
  }
  json += "{\"role\":\"user\",\"content\":\"";
  json += escapeJson(userText);
  json += "\"}";
  json += "]}";
  return json;
}

}  // namespace

bool begin() {
  g_history.clear();
  g_history.reserve(kMaxTurns);
  return true;
}

bool healthCheck(uint32_t timeoutMs) {
  if (WiFi.status() != WL_CONNECTED) return false;
  HTTPClient http;
  String url = String("http://") + LABIBA_HERMES_HOST + ":" + String(LABIBA_HERMES_PORT) + LABIBA_HERMES_HEALTH_PATH;
  http.setTimeout(timeoutMs);
  if (!http.begin(url)) return false;
  int code = http.GET();
  http.end();
  return code > 0 && code < 400;
}

Reply chat(const String& userText, uint32_t timeoutMs) {
  Reply r;
  if (WiFi.status() != WL_CONNECTED) {
    r.error = "wifi";
    return r;
  }

  HTTPClient http;
  String url = String("http://") + LABIBA_HERMES_HOST + ":" + String(LABIBA_HERMES_PORT) + LABIBA_HERMES_CHAT_PATH;
  http.setTimeout(timeoutMs);
  if (!http.begin(url)) {
    r.error = "begin";
    return r;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + LABIBA_HERMES_API_KEY);
  http.addHeader(LABIBA_HERMES_SESSION_HEADER, LABIBA_SESSION_ID);

  String payload = buildPayload(userText);
  r.httpCode = http.POST(payload);
  String body = http.getString();
  http.end();

  if (r.httpCode <= 0) {
    r.error = "http_fail";
    return r;
  }
  if (r.httpCode >= 400) {
    r.error = String("http_") + r.httpCode;
    return r;
  }

  r.content = extractAssistantContent(body);
  if (r.content.isEmpty()) {
    r.error = "parse";
    return r;
  }

  g_history.push_back({"user", userText});
  g_history.push_back({"assistant", r.content});
  while (g_history.size() > kMaxTurns) {
    g_history.erase(g_history.begin());
  }
  r.ok = true;
  return r;
}

void clearHistory() { g_history.clear(); }

size_t historyCount() { return g_history.size(); }

String historyLine(size_t index) {
  if (index >= g_history.size()) return String();
  const auto& t = g_history[index];
  return (t.role == "user" ? String("U: ") : String("A: ")) + t.content;
}

}  // namespace hermes
