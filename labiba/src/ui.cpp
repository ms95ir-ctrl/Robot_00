#include "ui.h"
#include "ui_strings.h"
#include "ar_glyphs.h"
#include "board_pins.h"
#include "config.h"
#include "haptic.h"
#include "hermes_client.h"
#include "touch.h"

#include <TFT_eSPI.h>
#include <WiFi.h>
#include <vector>

namespace ui {
namespace {

TFT_eSPI tft;
UiState g_state = UiState::Boot;
Screen g_screen = Screen::Home;
String g_hint;
String g_error;
String g_draft;
std::vector<String> g_chatLines;
uint8_t g_brightness = 200;
uint32_t g_animMs = 0;
bool g_dirty = true;
bool g_touchLatch = false;

constexpr uint16_t COL_BG = 0x18C3;      // deep teal-ink
constexpr uint16_t COL_BG2 = 0x2104;
constexpr uint16_t COL_FG = 0xEF7D;
constexpr uint16_t COL_ACCENT = 0xFCA8;  // warm coral (not purple)
constexpr uint16_t COL_MUTED = 0x7BEF;
constexpr uint16_t COL_OK = 0x3D8C;
constexpr uint16_t COL_ERR = 0xE8C4;

void drawGlyph(const ArGlyph& g, int16_t x, int16_t y, uint16_t color) {
  for (uint16_t row = 0; row < g.h; ++row) {
    for (uint16_t col = 0; col < g.w; ++col) {
      uint8_t a = pgm_read_byte(g.data + row * g.w + col);
      if (a > 40) {
        tft.drawPixel(x + col, y + row, color);
      }
    }
  }
}

void drawGlyphCentered(const ArGlyph& g, int16_t cy, uint16_t color) {
  int16_t x = (LABIBA_SCREEN_W - (int)g.w) / 2;
  if (x < 0) x = 0;
  drawGlyph(g, x, cy, color);
}

const ArGlyph& glyphForState(UiState s) {
  switch (s) {
    case UiState::Boot: return AR_BOOT;
    case UiState::Connecting: return AR_CONNECTING;
    case UiState::Offline: return AR_OFFLINE;
    case UiState::Idle: return AR_IDLE;
    case UiState::Listening: return AR_LISTENING;
    case UiState::Transcribing: return AR_TRANSCRIBING;
    case UiState::Thinking: return AR_THINKING;
    case UiState::Speaking: return AR_SPEAKING;
    case UiState::Error: return AR_ERROR;
  }
  return AR_IDLE;
}

void fillAtmosphere() {
  // Soft vertical gradient — not flat, not purple.
  for (int y = 0; y < LABIBA_SCREEN_H; ++y) {
    uint8_t t = (uint8_t)((y * 40) / LABIBA_SCREEN_H);
    uint16_t c = tft.color565(12 + t, 28 + t / 2, 36 + t / 3);
    tft.drawFastHLine(0, y, LABIBA_SCREEN_W, c);
  }
}

void drawHeaderBar(const char* enTitle) {
  tft.fillRect(0, 0, LABIBA_SCREEN_W, 28, COL_BG2);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(COL_ACCENT, COL_BG2);
  tft.drawString(enTitle, 8, 8, 2);
  // status arabic glyph rightish
  const ArGlyph& st = glyphForState(g_state);
  int16_t x = LABIBA_SCREEN_W - st.w - 6;
  if (x < 80) x = 80;
  drawGlyph(st, x, 4, COL_FG);
}

bool hit(int16_t x, int16_t y, int16_t bx, int16_t by, int16_t bw, int16_t bh) {
  return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

struct Btn {
  int16_t x, y, w, h;
  const char* label;
};

void drawBtn(const Btn& b, bool primary = false) {
  uint16_t bg = primary ? COL_ACCENT : COL_BG2;
  uint16_t fg = primary ? COL_BG : COL_FG;
  tft.fillRoundRect(b.x, b.y, b.w, b.h, 6, bg);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(fg, bg);
  tft.drawString(b.label, b.x + b.w / 2, b.y + b.h / 2, 2);
}

void drawHome() {
  fillAtmosphere();
  // Brand-first hero
  drawGlyphCentered(AR_BRAND, 70, COL_ACCENT);
  drawGlyphCentered(AR_GREETING, 120, COL_FG);
  drawGlyphCentered(AR_TAP_MENU, 180, COL_MUTED);
  // gentle presence pulse ring
  int r = 28 + (int)((g_animMs / 30) % 12);
  tft.drawCircle(LABIBA_SCREEN_W / 2, 250, r, COL_ACCENT);
  tft.drawCircle(LABIBA_SCREEN_W / 2, 250, r - 4, COL_MUTED);
}

void drawMenu() {
  fillAtmosphere();
  drawHeaderBar("MENU");
  const Btn items[4] = {
      {20, 48, 200, 48, str::kMenuTalk},
      {20, 108, 200, 48, str::kMenuChat},
      {20, 168, 200, 48, str::kMenuHistory},
      {20, 228, 200, 48, str::kMenuSettings},
  };
  for (const auto& b : items) drawBtn(b, &b == &items[0]);
}

void drawTalk() {
  fillAtmosphere();
  drawHeaderBar(str::kMenuTalk);
  drawGlyphCentered(glyphForState(g_state), 50, COL_FG);
  drawGlyphCentered(AR_TALK_HINT, 100, COL_MUTED);

  const char* stt = LABIBA_STT_URL;
  if (stt == nullptr || stt[0] == '\0') {
    drawGlyphCentered(AR_TALK_NO_STT, 140, COL_ERR);
  }

  Btn mic{70, 200, 100, 70, "MIC"};
  drawBtn(mic, g_state == UiState::Listening);
  Btn back{10, 286, 70, 28, "BACK"};
  drawBtn(back, false);
}

void drawChat() {
  fillAtmosphere();
  drawHeaderBar(str::kMenuChat);
  tft.fillRect(6, 34, 228, 150, COL_BG2);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(COL_FG, COL_BG2);
  int y = 38;
  size_t start = g_chatLines.size() > 8 ? g_chatLines.size() - 8 : 0;
  for (size_t i = start; i < g_chatLines.size(); ++i) {
    String line = g_chatLines[i];
    if (line.length() > 36) line = line.substring(0, 36) + "…";
    tft.drawString(line, 10, y, 1);
    y += 16;
  }

  // draft box
  tft.fillRect(6, 190, 228, 24, COL_BG);
  tft.drawRect(6, 190, 228, 24, COL_MUTED);
  tft.setTextColor(COL_FG, COL_BG);
  String d = g_draft;
  if (d.isEmpty()) {
    drawGlyph(AR_CHAT_HINT, 10, 192, COL_MUTED);
  } else {
    if (d.length() > 34) d = d.substring(d.length() - 34);
    tft.drawString(d, 10, 196, 1);
  }

  // compact keyboard rows
  static const char* rows[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
  int ky = 220;
  for (int r = 0; r < 3; ++r) {
    int n = strlen(rows[r]);
    int kw = 22;
    int startX = (LABIBA_SCREEN_W - n * kw) / 2;
    for (int i = 0; i < n; ++i) {
      char buf[2] = {rows[r][i], 0};
      tft.fillRect(startX + i * kw, ky, kw - 2, 18, COL_BG2);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(COL_FG, COL_BG2);
      tft.drawString(buf, startX + i * kw + (kw - 2) / 2, ky + 9, 1);
    }
    ky += 20;
  }
  Btn sp{40, 282, 90, 28, "SPACE"};
  Btn send{140, 282, 60, 28, "SEND"};
  Btn back{8, 282, 28, 28, "<"};
  drawBtn(sp, false);
  drawBtn(send, true);
  drawBtn(back, false);
}

void drawHistory() {
  fillAtmosphere();
  drawHeaderBar(str::kMenuHistory);
  size_t n = hermes::historyCount();
  if (n == 0) {
    drawGlyphCentered(AR_EMPTY_HISTORY, 120, COL_MUTED);
  } else {
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_FG, COL_BG);
    int y = 40;
    size_t start = n > 12 ? n - 12 : 0;
    for (size_t i = start; i < n; ++i) {
      String line = hermes::historyLine(i);
      if (line.length() > 38) line = line.substring(0, 38) + "…";
      tft.drawString(line, 8, y, 1);
      y += 18;
    }
  }
  Btn back{10, 286, 70, 28, "BACK"};
  drawBtn(back, false);
}

void drawSettings() {
  fillAtmosphere();
  drawHeaderBar(str::kMenuSettings);
  drawGlyph(AR_LANG, 20, 50, COL_FG);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(COL_MUTED, COL_BG);
  tft.drawString("AR chrome / EN menu", 20, 78, 1);

  drawGlyph(AR_VOICE, 20, 100, COL_FG);
  tft.drawString(LABIBA_STT_URL[0] ? "STT configured" : "STT not set", 20, 128, 1);

  drawGlyph(AR_BRIGHT, 20, 150, COL_FG);
  tft.drawString(String("PWM ") + g_brightness, 20, 178, 1);

  drawGlyph(AR_WIFI, 20, 200, COL_FG);
  tft.drawString(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "—", 20, 228, 1);

  drawGlyph(AR_ABOUT, 20, 248, COL_FG);
  drawGlyph(AR_ABOUT_BODY, 20, 270, COL_MUTED);

  Btn back{10, 294, 70, 22, "BACK"};
  drawBtn(back, false);
}

void paint() {
  switch (g_screen) {
    case Screen::Home: drawHome(); break;
    case Screen::Menu: drawMenu(); break;
    case Screen::Talk: drawTalk(); break;
    case Screen::Chat: drawChat(); break;
    case Screen::History: drawHistory(); break;
    case Screen::Settings: drawSettings(); break;
  }
  g_dirty = false;
}

void onMic() {
  haptic::pattern(1);
  if (g_state == UiState::Listening) {
    setState(UiState::Idle);
    const char* stt = LABIBA_STT_URL;
    if (stt == nullptr || stt[0] == '\0') {
      setStatusHint(str::kTalkNoSttAr);
      // Soft-route: Talk without STT does not invent a backend.
      return;
    }
    setState(UiState::Transcribing);
    // STT URL present but client not implemented here — leave explicit.
    setError(str::kTalkNoSttAr);
    setState(UiState::Error);
    return;
  }
  setState(UiState::Listening);
}

void sendDraft() {
  if (g_draft.isEmpty()) return;
  haptic::pattern(1);
  String msg = g_draft;
  g_draft = "";
  appendChat("U", msg);
  setState(UiState::Thinking);
  redraw();
  auto reply = hermes::chat(msg);
  if (!reply.ok) {
    setError(str::kHermesFailAr);
    setState(UiState::Error);
    haptic::pattern(3);
    appendChat("!", reply.error);
  } else {
    appendChat("A", reply.content);
    setState(UiState::Speaking);
    haptic::pattern(2);
    // Optional speaker playback deferred — text is primary.
    setState(UiState::Idle);
  }
  g_dirty = true;
}

void handleTouch(uint16_t x, uint16_t y) {
  switch (g_screen) {
    case Screen::Home:
      setScreen(Screen::Menu);
      haptic::pattern(1);
      break;
    case Screen::Menu:
      if (hit(x, y, 20, 48, 200, 48)) setScreen(Screen::Talk);
      else if (hit(x, y, 20, 108, 200, 48)) setScreen(Screen::Chat);
      else if (hit(x, y, 20, 168, 200, 48)) setScreen(Screen::History);
      else if (hit(x, y, 20, 228, 200, 48)) setScreen(Screen::Settings);
      haptic::pattern(1);
      break;
    case Screen::Talk:
      if (hit(x, y, 70, 200, 100, 70)) onMic();
      else if (hit(x, y, 10, 286, 70, 28)) setScreen(Screen::Menu);
      break;
    case Screen::Chat: {
      if (hit(x, y, 8, 282, 28, 28)) {
        setScreen(Screen::Menu);
        break;
      }
      if (hit(x, y, 140, 282, 60, 28)) {
        sendDraft();
        break;
      }
      if (hit(x, y, 40, 282, 90, 28)) {
        g_draft += ' ';
        g_dirty = true;
        break;
      }
      static const char* rows[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
      int ky = 220;
      for (int r = 0; r < 3; ++r) {
        int n = strlen(rows[r]);
        int kw = 22;
        int startX = (LABIBA_SCREEN_W - n * kw) / 2;
        for (int i = 0; i < n; ++i) {
          if (hit(x, y, startX + i * kw, ky, kw - 2, 18)) {
            g_draft += rows[r][i];
            g_dirty = true;
            haptic::pulse(10);
            return;
          }
        }
        ky += 20;
      }
      break;
    }
    case Screen::History:
    case Screen::Settings:
      if (hit(x, y, 10, 280, 70, 40)) setScreen(Screen::Menu);
      break;
  }
}

}  // namespace

const char* uiStateLabelAr(UiState s) {
  switch (s) {
    case UiState::Boot: return str::kStateBoot;
    case UiState::Connecting: return str::kStateConnecting;
    case UiState::Offline: return str::kStateOffline;
    case UiState::Idle: return str::kStateIdle;
    case UiState::Listening: return str::kStateListening;
    case UiState::Transcribing: return str::kStateTranscribing;
    case UiState::Thinking: return str::kStateThinking;
    case UiState::Speaking: return str::kStateSpeaking;
    case UiState::Error: return str::kStateError;
  }
  return str::kStateIdle;
}

const char* screenTitleEn(Screen s) {
  switch (s) {
    case Screen::Home: return "HOME";
    case Screen::Menu: return "MENU";
    case Screen::Talk: return str::kMenuTalk;
    case Screen::Chat: return str::kMenuChat;
    case Screen::History: return str::kMenuHistory;
    case Screen::Settings: return str::kMenuSettings;
  }
  return "LABIBA";
}

void begin() {
  pinMode(LABIBA_TFT_BL, OUTPUT);
  analogWrite(LABIBA_TFT_BL, g_brightness);
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(COL_BG);
  touch::begin();
  g_screen = Screen::Home;
  g_state = UiState::Boot;
  g_dirty = true;
  paint();
}

void setState(UiState s) {
  g_state = s;
  g_dirty = true;
}

UiState state() { return g_state; }

void setScreen(Screen s) {
  g_screen = s;
  g_dirty = true;
}

Screen screen() { return g_screen; }

void setStatusHint(const String& hintAr) {
  g_hint = hintAr;
  g_dirty = true;
}

void setError(const String& errAr) {
  g_error = errAr;
  g_state = UiState::Error;
  g_dirty = true;
}

void appendChat(const String& role, const String& text) {
  g_chatLines.push_back(role + ": " + text);
  if (g_chatLines.size() > 40) {
    g_chatLines.erase(g_chatLines.begin());
  }
  g_dirty = true;
}

void redraw() {
  g_dirty = true;
  paint();
}

void loop() {
  g_animMs = millis();
  auto p = touch::read();
  if (p.pressed && !g_touchLatch) {
    g_touchLatch = true;
    handleTouch(p.x, p.y);
  } else if (!p.pressed) {
    g_touchLatch = false;
  }

  // Home presence animation refresh ~8 Hz
  if (g_screen == Screen::Home && (g_animMs % 120) < 20) {
    g_dirty = true;
  }
  if (g_dirty) paint();
}

}  // namespace ui
