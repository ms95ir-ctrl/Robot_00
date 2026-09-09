#pragma once
// UI chrome = Arabic. Menu labels = English (per Labiba handoff).
// Chat transcript follows conversation language — do not force-translate.

namespace str {

// Brand / home
constexpr const char* kBrandAr = "لبيبة";
constexpr const char* kBrandEn = "Labiba";
constexpr const char* kGreetingAr = "مرحباً، أنا لبيبة";
constexpr const char* kTapMenuAr = "المس للقائمة";

// Menu (English — fixed)
constexpr const char* kMenuTalk = "TALK";
constexpr const char* kMenuChat = "CHAT";
constexpr const char* kMenuHistory = "HISTORY";
constexpr const char* kMenuSettings = "SETTINGS";

// States (Arabic chrome)
constexpr const char* kStateBoot = "تشغيل…";
constexpr const char* kStateConnecting = "جارٍ الاتصال…";
constexpr const char* kStateOffline = "غير متصل";
constexpr const char* kStateIdle = "جاهزة";
constexpr const char* kStateListening = "أستمع…";
constexpr const char* kStateTranscribing = "تحويل الصوت…";
constexpr const char* kStateThinking = "أفكر…";
constexpr const char* kStateSpeaking = "أتحدث…";
constexpr const char* kStateError = "خطأ";

// Talk / Chat hints
constexpr const char* kTalkHintAr = "المس للتحدث";
constexpr const char* kTalkNoSttAr = "الصوت غير مهيأ — استخدمي الدردشة";
constexpr const char* kChatHintAr = "اكتبي رسالتك";
constexpr const char* kSendAr = "إرسال";
constexpr const char* kBackAr = "رجوع";
constexpr const char* kEmptyHistoryAr = "لا يوجد سجل بعد";
constexpr const char* kSettingsLangAr = "اللغة";
constexpr const char* kSettingsVoiceAr = "الصوت";
constexpr const char* kSettingsBrightAr = "السطوع";
constexpr const char* kSettingsWifiAr = "الواي فاي";
constexpr const char* kSettingsAboutAr = "حول";
constexpr const char* kAboutBodyAr = "لبيبة · طرفية Hermes";
constexpr const char* kHermesOkAr = "Hermes متصل";
constexpr const char* kHermesFailAr = "تعذر الوصول إلى Hermes";

}  // namespace str
