#include <ArduinoJson.h>
#include <AudioFileSourceHTTPStream.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>
#include <HTTPClient.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>

#include <math.h>
#include <stdio.h>

#include <vector>

// ---------------------------------------------------------------------------
// Theme and layout
// ---------------------------------------------------------------------------

namespace Theme {
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

constexpr uint16_t bg = rgb(7, 19, 29);
constexpr uint16_t panel = rgb(14, 32, 43);
constexpr uint16_t panelAlt = rgb(20, 46, 60);
constexpr uint16_t border = rgb(36, 66, 81);
constexpr uint16_t text = rgb(232, 244, 250);
constexpr uint16_t muted = rgb(127, 163, 179);
constexpr uint16_t dim = rgb(65, 96, 111);
constexpr uint16_t accent = rgb(53, 212, 244);
constexpr uint16_t accentDark = rgb(8, 89, 110);
constexpr uint16_t accentDim = rgb(24, 122, 145);
constexpr uint16_t good = rgb(74, 222, 128);
constexpr uint16_t warn = rgb(251, 191, 36);
constexpr uint16_t bad = rgb(251, 113, 133);
}  // namespace Theme

namespace Layout {
constexpr int width = 135;
constexpr int height = 240;
constexpr int statusHeight = 18;
constexpr int footerY = 222;
constexpr int margin = 8;
constexpr int contentWidth = width - 2 * margin;
constexpr int vinylCx = 67;
constexpr int vinylCy = 70;
constexpr int vinylRadius = 30;
}  // namespace Layout

const lgfx::IFont* const kFontTiny = &fonts::Font0;
const lgfx::IFont* const kFontSmall = &fonts::FreeSans9pt7b;
const lgfx::IFont* const kFontBold = &fonts::FreeSansBold9pt7b;
const lgfx::IFont* const kFontBig = &fonts::FreeSansBold12pt7b;
const lgfx::IFont* const kFontHuge = &fonts::FreeSansBold18pt7b;

constexpr char kVersion[] = "1.1.0";
constexpr char kPortalHtml[] PROGMEM = R"HTML(<!doctype html>
<html lang="pl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Cardputer Music - konfiguracja</title>
<style>
  :root{color-scheme:dark;--bg:#07131d;--panel:#0e202b;--panel2:#142e3c;--line:#244251;--text:#e8f4fa;--muted:#7fa3b3;--accent:#35d4f4;--good:#4ade80}
  *{box-sizing:border-box}
  body{margin:0;min-height:100vh;font:16px/1.55 system-ui,sans-serif;color:var(--text);background:
    radial-gradient(900px 500px at 100% -10%,rgba(53,212,244,.18),transparent 60%),
    radial-gradient(700px 400px at -10% 100%,rgba(74,222,128,.10),transparent 60%),var(--bg);
    display:flex;align-items:center;justify-content:center;padding:24px}
  .wrap{width:100%;max-width:560px}
  .brand{display:flex;align-items:center;gap:12px;margin:0 0 18px}
  .disc{width:38px;height:38px;border-radius:50%;background:radial-gradient(circle at 35% 30%,#5ce4ff,#0b6d86 60%,#062a35);box-shadow:0 0 0 5px rgba(53,212,244,.10);position:relative}
  .disc::after{content:"";position:absolute;inset:15px;border-radius:50%;background:var(--bg);box-shadow:0 0 0 3px rgba(53,212,244,.35)}
  h1{font-size:1.35rem;margin:0;letter-spacing:.02em}
  .sub{color:var(--muted);margin:2px 0 0;font-size:.9rem}
  .card{background:linear-gradient(180deg,rgba(20,46,60,.92),rgba(14,32,43,.96));border:1px solid var(--line);border-radius:18px;padding:22px;box-shadow:0 24px 60px rgba(0,0,0,.35)}
  .pill{display:inline-flex;align-items:center;gap:7px;border:1px solid rgba(53,212,244,.35);background:rgba(53,212,244,.08);color:var(--accent);border-radius:999px;padding:5px 11px;font-size:.78rem;font-weight:600;letter-spacing:.04em;text-transform:uppercase}
  label{display:block;font-size:.85rem;color:var(--muted);margin:16px 0 6px;font-weight:600}
  input,button{font:inherit}
  input{width:100%;padding:12px 13px;border-radius:11px;border:1px solid var(--line);background:#091923;color:var(--text);outline:none;transition:border-color .15s,box-shadow .15s}
  input:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(53,212,244,.15)}
  .row{display:grid;grid-template-columns:1fr 130px;gap:12px}
  .hint{color:var(--muted);font-size:.8rem;margin:6px 0 0}
  .scan-row{display:flex;gap:10px;align-items:flex-end;margin-top:16px}
  .scan-row .grow{flex:1}
  button{border:0;border-radius:11px;padding:12px 16px;font-weight:700;cursor:pointer}
  .ghost{background:var(--panel2);color:var(--text);border:1px solid var(--line)}
  .ghost:hover{border-color:var(--accent)}
  .primary{width:100%;margin-top:22px;background:linear-gradient(135deg,#35d4f4,#00bde8);color:#04131a;font-size:1rem;padding:14px 18px;box-shadow:0 10px 26px rgba(53,212,244,.25)}
  .primary:hover{filter:brightness(1.06)}
  .status{font-size:.8rem;color:var(--muted);min-height:1.2em;margin-top:8px}
  .status.ok{color:var(--good)}
  .status.bad{color:#fb7185}
  .check{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:.85rem;margin-top:10px;font-weight:400}
  .check input{width:auto}
  .ap{margin-top:18px;padding:13px 15px;border-radius:12px;background:rgba(7,19,29,.55);border:1px dashed var(--line);font-size:.84rem;color:var(--muted)}
  .ap b{color:var(--text)}
  code{color:#8deaff}
  .foot{color:var(--muted);text-align:center;font-size:.78rem;margin-top:16px}
</style>
</head>
<body>
<div class="wrap">
  <div class="brand">
    <div class="disc"></div>
    <div>
      <h1>Cardputer Music</h1>
      <p class="sub">Konfiguracja Wi-Fi i serwera</p>
    </div>
  </div>
  <div class="card">
    <span class="pill">Tryb konfiguracji</span>
    <form method="post" action="/save" autocomplete="off">
      <label for="ssid">Nazwa sieci Wi-Fi (SSID)</label>
      <div class="scan-row">
        <div class="grow">
          <input id="ssid" name="ssid" list="networks" required maxlength="32" value="%SSID%" placeholder="Wybierz lub wpisz recznie">
          <datalist id="networks"></datalist>
        </div>
        <button class="ghost" type="button" id="scan">Skanuj</button>
      </div>
      <div class="status" id="scan-status">Szukam sieci...</div>

      <label for="password">Haslo Wi-Fi</label>
      <input id="password" name="password" type="password" maxlength="64" placeholder="Pozostaw puste, aby zachowac obecne">
      <label class="check"><input type="checkbox" id="show-pass"> Pokaz haslo</label>

      <label for="host">Adres IP lub nazwa hosta Raspberry Pi</label>
      <input id="host" name="host" required maxlength="64" value="%HOST%" placeholder="np. 192.168.1.50">

      <div class="row">
        <div>
          <label for="port">Port serwera</label>
          <input id="port" name="port" type="number" min="1" max="65535" required value="%PORT%">
        </div>
        <div>
          <label>&nbsp;</label>
          <input value="MP3" disabled>
        </div>
      </div>

      <button class="primary" type="submit">Zapisz i uruchom ponownie</button>
    </form>
    <div class="ap">Punkt dostepu: <b>Cardputer-Music</b> &middot; haslo <code>musicsetup</code><br>Po zapisie urzadzenie zrestartuje sie i polaczy z wybrana siecia.</div>
  </div>
  <p class="foot">Cardputer Music %VERSION% &middot; serwer MP3 na Raspberry Pi</p>
</div>
<script>
  const scanBtn = document.getElementById('scan');
  const status = document.getElementById('scan-status');
  const networks = document.getElementById('networks');
  const password = document.getElementById('password');
  document.getElementById('show-pass').addEventListener('change', (event) => {
    password.type = event.target.checked ? 'text' : 'password';
  });
  async function scan() {
    scanBtn.disabled = true;
    status.className = 'status';
    status.textContent = 'Skanowanie...';
    try {
      const response = await fetch('/scan', { cache: 'no-store' });
      const items = await response.json();
      networks.innerHTML = '';
      for (const network of items) {
        const option = document.createElement('option');
        option.value = network.ssid;
        option.label = network.ssid + '  (' + network.rssi + ' dBm' + (network.secure ? ', zabezpieczona' : ', otwarta') + ')';
        networks.appendChild(option);
      }
      status.className = items.length ? 'status ok' : 'status bad';
      status.textContent = items.length ? 'Znaleziono ' + items.length + ' sieci.' : 'Brak sieci. Wpisz SSID recznie.';
    } catch (error) {
      status.className = 'status bad';
      status.textContent = 'Skanowanie niedostepne. Wpisz SSID recznie.';
    } finally {
      scanBtn.disabled = false;
    }
  }
  scanBtn.addEventListener('click', scan);
  scan();
</script>
</body>
</html>)HTML";

// ---------------------------------------------------------------------------
// Audio output
// ---------------------------------------------------------------------------

class CardputerAudioOutput : public AudioOutput {
 public:
  explicit CardputerAudioOutput(m5::Speaker_Class* speaker) : speaker_(speaker) {}

  bool begin() override { return speaker_ != nullptr; }

  bool ConsumeSample(int16_t sample[2]) override {
    if (bufferIndex_ == bufferLength_) flush();
    if (bufferIndex_ == bufferLength_) return false;

    const int32_t mixed = (static_cast<int32_t>(sample[0]) + sample[1]) / 2;
    buffers_[activeBuffer_][bufferIndex_++] = static_cast<int16_t>(mixed);
    const int32_t magnitude = mixed < 0 ? -mixed : mixed;
    if (magnitude > peak_) peak_ = magnitude;
    return true;
  }

  void flush() override {
    if (!speaker_ || bufferIndex_ == 0) return;
    // Wait until this channel releases its previous PCM buffer.
    while (speaker_->isPlaying(0) > 0) vTaskDelay(pdMS_TO_TICKS(1));
    speaker_->playRaw(buffers_[activeBuffer_], bufferIndex_, hertz, false, 1, 0);
    activeBuffer_ = (activeBuffer_ + 1) % 3;
    bufferIndex_ = 0;
    level_ = static_cast<uint8_t>(sqrtf(static_cast<float>(peak_) / 32767.0f) * 100.0f);
    peak_ = 0;
  }

  bool stop() override {
    flush();
    if (speaker_) speaker_->stop(0);
    return true;
  }

  uint8_t level() const { return level_; }

 private:
  static constexpr size_t bufferLength_ = 1536;
  m5::Speaker_Class* speaker_;
  int16_t buffers_[3][bufferLength_] = {};
  size_t bufferIndex_ = 0;
  size_t activeBuffer_ = 0;
  int32_t peak_ = 0;
  uint8_t level_ = 0;
};

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

enum Screen {
  SPLASH,
  CONNECTING,
  PLAYER,
  TRACK_LIST,
  HELP,
  ERROR_SCREEN,
  CONFIRM_PORTAL,
  CONFIG_PORTAL,
};

struct Track {
  String title;
  String album;
};

Screen screen = SPLASH;
std::vector<Track> tracks;
int selectedTrack = 0;
int listCursor = 0;
int listOffset = 0;
int setupField = 0;
size_t setupCursor[4] = {0, 0, 0, 4};

String statusText;
String errorDetail;
String baseUrl;
String wifiSsid;
String wifiPassword;
String serverHost;
uint16_t serverPort = 8080;
String serverPortInput = "8080";
uint8_t speakerVolume = 160;
uint8_t volumeBeforeMute = 160;
bool muted = false;

Preferences settings;
WebServer setupServer(80);
bool portalRoutesReady = false;

AudioFileSourceHTTPStream* audioSource = nullptr;
AudioGeneratorMP3* mp3 = nullptr;
CardputerAudioOutput* audioOutput = nullptr;

uint32_t trackStartedMs = 0;
uint32_t lastPlayerDynamic = 0;
uint32_t lastStatusDraw = 0;
uint32_t lastBatteryPoll = 0;
uint32_t lastPortalRefresh = 0;
uint32_t toastUntil = 0;
uint32_t volumeOverlayUntil = 0;
String toastText;
uint16_t toastColor = Theme::accent;

int32_t batteryLevel = -1;
bool batteryCharging = false;

float vuLevels[8] = {};
const float kVuShape[8] = {0.55f, 0.78f, 1.00f, 0.72f, 0.94f, 0.68f, 0.86f, 0.60f};

// Ambient RGB LED: a random hue drifts slowly, breathes, and reacts to the
// audio level. The same colour is reused as the UI highlight so the screen
// and the light always match.
uint16_t ambientColor = Theme::accent;
float ledHue = 190.0f;
float ledHueTarget = 190.0f;
float ledSat = 0.85f;
float ledSatTarget = 0.85f;
float ledValue = 0.35f;
float ledValTarget = 0.50f;
uint32_t lastAmbientUpdate = 0;
uint32_t lastAmbientHueChange = 0;

void startSetupPortal();

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

void textAt(const String& value, int x, int y, uint16_t fg, uint16_t bgColor,
            const lgfx::IFont* font = kFontTiny) {
  auto& display = M5Cardputer.Display;
  display.setFont(font);
  display.setTextColor(fg, bgColor);
  display.setCursor(x, y);
  display.print(value);
}

int textW(const String& value, const lgfx::IFont* font = kFontTiny) {
  auto& display = M5Cardputer.Display;
  display.setFont(font);
  return display.textWidth(value);
}

String toAscii(const String& input) {
  String out;
  out.reserve(input.length());
  for (size_t i = 0; i < input.length();) {
    const uint8_t first = static_cast<uint8_t>(input[i]);
    if (first < 0x80) {
      out += static_cast<char>(first);
      ++i;
      continue;
    }
    if (i + 1 >= input.length()) {
      out += '?';
      ++i;
      continue;
    }
    const uint16_t pair = (static_cast<uint16_t>(first) << 8) | static_cast<uint8_t>(input[i + 1]);
    switch (pair) {
      case 0xC485: out += 'a'; break;  // ą
      case 0xC484: out += 'A'; break;  // Ą
      case 0xC487: out += 'c'; break;  // ć
      case 0xC486: out += 'C'; break;  // Ć
      case 0xC499: out += 'e'; break;  // ę
      case 0xC498: out += 'E'; break;  // Ę
      case 0xC582: out += 'l'; break;  // ł
      case 0xC581: out += 'L'; break;  // Ł
      case 0xC584: out += 'n'; break;  // ń
      case 0xC583: out += 'N'; break;  // Ń
      case 0xC3B3: out += 'o'; break;  // ó
      case 0xC393: out += 'O'; break;  // Ó
      case 0xC59B: out += 's'; break;  // ś
      case 0xC59A: out += 'S'; break;  // Ś
      case 0xC5BA: out += 'z'; break;  // ź
      case 0xC5B9: out += 'Z'; break;  // Ź
      case 0xC5BC: out += 'z'; break;  // ż
      case 0xC5BB: out += 'Z'; break;  // Ż
      default: out += '?'; break;
    }
    i += 2;
  }
  return out;
}

String ellipsize(const String& value, int maxWidth, const lgfx::IFont* font = kFontTiny) {
  auto& display = M5Cardputer.Display;
  display.setFont(font);
  if (display.textWidth(value) <= maxWidth) return value;
  String result = value;
  while (result.length() > 0 && display.textWidth(result + "...") > maxWidth) {
    result.remove(result.length() - 1);
  }
  return result + "...";
}

String formatTime(uint32_t seconds) {
  char buffer[12];
  if (seconds >= 3600) {
    snprintf(buffer, sizeof(buffer), "%lu:%02lu:%02lu", static_cast<unsigned long>(seconds / 3600),
             static_cast<unsigned long>((seconds / 60) % 60), static_cast<unsigned long>(seconds % 60));
  } else {
    snprintf(buffer, sizeof(buffer), "%02lu:%02lu", static_cast<unsigned long>(seconds / 60),
             static_cast<unsigned long>(seconds % 60));
  }
  return String(buffer);
}

String htmlEscape(const String& value) {
  String out;
  for (size_t i = 0; i < value.length(); ++i) {
    switch (value[i]) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += value[i]; break;
    }
  }
  return out;
}

String jsonEscape(const String& value) {
  String out;
  for (size_t i = 0; i < value.length(); ++i) {
    const uint8_t c = static_cast<uint8_t>(value[i]);
    if (c == '"' || c == '\\') {
      out += '\\';
      out += static_cast<char>(c);
    } else if (c < 0x20) {
      out += '?';
    } else {
      out += static_cast<char>(c);
    }
  }
  return out;
}

void drawWrapped(const String& value, int x, int y, int maxWidth, int lineHeight, uint16_t fg,
                 uint16_t bgColor, const lgfx::IFont* font = kFontTiny) {
  auto& display = M5Cardputer.Display;
  display.setFont(font);
  String remaining = value;
  while (remaining.length() > 0) {
    const int newline = remaining.indexOf('\n');
    String segment = newline >= 0 ? remaining.substring(0, newline) : remaining;
    remaining = newline >= 0 ? remaining.substring(newline + 1) : "";
    segment.trim();
    while (segment.length() > 0) {
      int cut = segment.length();
      while (cut > 1 && display.textWidth(segment.substring(0, cut)) > maxWidth) --cut;
      const int space = segment.lastIndexOf(' ', cut);
      if (space > 0) cut = space;
      String line = segment.substring(0, cut);
      line.trim();
      if (line.length() > 0) {
        textAt(line, x, y, fg, bgColor, font);
        y += lineHeight;
      }
      segment = segment.substring(cut);
      segment.trim();
    }
  }
}

void showToast(const String& message, uint16_t color) {
  toastText = message;
  toastColor = color;
  toastUntil = millis() + 1900;
}

uint8_t clampVolume(int value) {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

void textCentered(const String& value, int y, uint16_t fg, uint16_t bgColor,
                  const lgfx::IFont* font = kFontTiny) {
  textAt(value, (Layout::width - textW(value, font)) / 2, y, fg, bgColor, font);
}

uint16_t mix565(uint16_t a, uint16_t b, float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  const int ar = (a >> 11) & 0x1F;
  const int ag = (a >> 5) & 0x3F;
  const int ab = a & 0x1F;
  const int br = (b >> 11) & 0x1F;
  const int bg = (b >> 5) & 0x3F;
  const int bb = b & 0x1F;
  const int r = static_cast<int>(ar + (br - ar) * t + 0.5f);
  const int g = static_cast<int>(ag + (bg - ag) * t + 0.5f);
  const int bl = static_cast<int>(ab + (bb - ab) * t + 0.5f);
  return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

void hsvToRgb(float hue, float sat, float val, uint8_t& red, uint8_t& green, uint8_t& blue) {
  hue = fmodf(hue, 360.0f);
  if (hue < 0.0f) hue += 360.0f;
  const float c = val * sat;
  const float x = c * (1.0f - fabsf(fmodf(hue / 60.0f, 2.0f) - 1.0f));
  const float m = val - c;
  float r = 0.0f;
  float g = 0.0f;
  float b = 0.0f;
  if (hue < 60.0f) {
    r = c; g = x;
  } else if (hue < 120.0f) {
    r = x; g = c;
  } else if (hue < 180.0f) {
    g = c; b = x;
  } else if (hue < 240.0f) {
    g = x; b = c;
  } else if (hue < 300.0f) {
    r = x; b = c;
  } else {
    r = c; b = x;
  }
  red = static_cast<uint8_t>((r + m) * 255.0f);
  green = static_cast<uint8_t>((g + m) * 255.0f);
  blue = static_cast<uint8_t>((b + m) * 255.0f);
}

uint16_t hsv565(float hue, float sat, float val) {
  uint8_t red = 0;
  uint8_t green = 0;
  uint8_t blue = 0;
  hsvToRgb(hue, sat, val, red, green, blue);
  return Theme::rgb(red, green, blue);
}

void pickAmbientTarget() {
  ledHueTarget = static_cast<float>(esp_random() % 360);
  ledSatTarget = 0.62f + static_cast<float>(esp_random() % 36) / 100.0f;
  ledValTarget = 0.40f + static_cast<float>(esp_random() % 34) / 100.0f;
  lastAmbientHueChange = millis();
}

void initAmbientLed() {
  ledHue = static_cast<float>(esp_random() % 360);
  ledHueTarget = ledHue;
  ledSat = 0.78f;
  ledSatTarget = 0.78f;
  ledValue = 0.22f;
  ledValTarget = 0.48f;
  lastAmbientHueChange = millis();
  M5.Led.setBrightness(255);
}

void updateAmbientLed(bool force = false) {
  const uint32_t now = millis();
  if (!force && now - lastAmbientUpdate < 50) return;
  lastAmbientUpdate = now;

  if (lastAmbientHueChange == 0 || now - lastAmbientHueChange > 9000) {
    pickAmbientTarget();
  }

  float hueDelta = ledHueTarget - ledHue;
  while (hueDelta > 180.0f) hueDelta -= 360.0f;
  while (hueDelta < -180.0f) hueDelta += 360.0f;
  ledHue += hueDelta * 0.035f;
  ledSat += (ledSatTarget - ledSat) * 0.08f;

  const bool playing = mp3 != nullptr && mp3->isRunning();
  const float level = (playing && audioOutput != nullptr) ? audioOutput->level() / 100.0f : 0.0f;
  const float breath = 0.5f + 0.5f * sinf(now * 0.0017f);
  float value = ledValTarget * (0.78f + 0.22f * breath) + level * 0.42f;
  if (value > 1.0f) value = 1.0f;
  if (value < 0.07f) value = 0.07f;
  ledValue += (value - ledValue) * 0.22f;

  uint8_t red = 0;
  uint8_t green = 0;
  uint8_t blue = 0;
  hsvToRgb(ledHue, ledSat, ledValue, red, green, blue);
  M5.Led.setAllColor(red, green, blue);
  ambientColor = hsv565(ledHue, 0.72f, 0.98f);
}

// ---------------------------------------------------------------------------
// Status bar and little icons
// ---------------------------------------------------------------------------

void pollBattery() {
  if (lastBatteryPoll != 0 && millis() - lastBatteryPoll < 5000) return;
  lastBatteryPoll = millis();
  batteryLevel = M5.Power.getBatteryLevel();
  batteryCharging = M5.Power.isCharging() == m5::Power_Class::is_charging;
}

void drawBatteryIcon(int x, int y, int level, bool charging) {
  auto& display = M5Cardputer.Display;
  display.drawRoundRect(x, y, 14, 9, 2, Theme::border);
  display.fillRect(x + 14, y + 3, 2, 3, Theme::border);

  const int clamped = level < 0 ? 0 : (level > 100 ? 100 : level);
  const uint16_t color = charging ? Theme::good : (clamped <= 15 ? Theme::bad : (clamped <= 35 ? Theme::warn : Theme::accent));
  const int fillWidth = (clamped * 10) / 100;
  if (fillWidth > 0) display.fillRect(x + 2, y + 2, fillWidth, 5, color);

  if (charging) {
    display.drawLine(x + 7, y + 2, x + 4, y + 5, Theme::bg);
    display.drawLine(x + 4, y + 5, x + 8, y + 5, Theme::bg);
    display.drawLine(x + 7, y + 2, x + 7, y + 6, Theme::bg);
  }
}

void drawWifiBars(int x, int y, bool connected, int bars) {
  auto& display = M5Cardputer.Display;
  for (int i = 0; i < 4; ++i) {
    const int height = 3 + i * 2;
    display.fillRect(x + i * 4, y + 9 - height, 3, height,
                     (connected && i < bars) ? Theme::accent : Theme::dim);
  }
}

void drawStatusBar() {
  pollBattery();
  auto& display = M5Cardputer.Display;
  display.fillRect(0, 0, Layout::width, Layout::statusHeight, Theme::panel);
  display.drawLine(0, Layout::statusHeight - 1, Layout::width - 1, Layout::statusHeight - 1, Theme::border);

  display.fillCircle(9, 9, 4, ambientColor);
  display.fillCircle(9, 9, 1, Theme::panel);
  textAt("CP", 16, 5, Theme::muted, Theme::panel, kFontTiny);
  textAt("MUSIC", 31, 5, Theme::text, Theme::panel, kFontTiny);

  const bool apMode = WiFi.getMode() == WIFI_AP;
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (apMode) {
    textAt("AP", 78, 5, ambientColor, Theme::panel, kFontTiny);
  } else {
    int bars = 0;
    if (connected) {
      const int rssi = WiFi.RSSI();
      bars = rssi > -55 ? 4 : (rssi > -65 ? 3 : (rssi > -75 ? 2 : 1));
    }
    drawWifiBars(78, 5, connected, bars);
  }

  if (batteryLevel >= 0) {
    drawBatteryIcon(99, 5, batteryLevel, batteryCharging);
    const String percentage = String(static_cast<int>(batteryLevel));
    const uint16_t color = batteryLevel <= 15 ? Theme::bad : (batteryLevel <= 35 ? Theme::warn : Theme::text);
    textAt(percentage, 116, 5, color, Theme::panel, kFontTiny);
  }
}

void drawSpeakerIcon(int x, int y, uint8_t level, uint16_t color) {
  auto& display = M5Cardputer.Display;
  display.fillRect(x, y + 3, 3, 6, color);
  display.fillTriangle(x + 3, y + 3, x + 3, y + 9, x + 9, y + 1, color);
  if (level > 0) {
    display.drawArc(x + 9, y + 6, 3, 4, -45, 45, color);
    if (level > 130) display.drawArc(x + 9, y + 6, 6, 7, -45, 45, color);
  }
}

// ---------------------------------------------------------------------------
// Player screen
// ---------------------------------------------------------------------------

float currentProgress() {
  if (!audioSource) return 0.0f;
  const int32_t size = static_cast<int32_t>(audioSource->getSize());
  const int32_t position = static_cast<int32_t>(audioSource->getPos());
  if (size <= 0 || position <= 0) return 0.0f;
  const float value = static_cast<float>(position) / static_cast<float>(size);
  return value > 1.0f ? 1.0f : value;
}

void drawVinyl(int cx, int cy, int radius, uint32_t now) {
  auto& display = M5Cardputer.Display;
  const int halo = radius + 11;

  // Soft ambient halo. Concentric circles fake a radial gradient and pull the
  // latest random LED colour into the screen.
  display.fillRect(cx - halo, cy - halo, halo * 2 + 1, halo * 2 + 1, Theme::bg);
  for (int ring = 10; ring >= 1; --ring) {
    const float strength = 0.035f * static_cast<float>(11 - ring);
    display.fillCircle(cx, cy, radius + ring, mix565(Theme::bg, ambientColor, strength));
  }

  display.fillCircle(cx, cy, radius, Theme::panelAlt);
  display.drawCircle(cx, cy, radius, mix565(Theme::bg, ambientColor, 0.28f));
  display.drawCircle(cx, cy, radius - 3, Theme::panel);
  display.drawCircle(cx, cy, radius - 7, Theme::border);
  display.drawCircle(cx, cy, radius - 11, Theme::panel);

  const float angle = static_cast<float>((now / 16) % 360);
  display.drawArc(cx, cy, radius - 1, radius, angle, angle + 62, ambientColor);
  display.drawArc(cx, cy, radius - 7, radius - 6, angle + 150, angle + 205,
                  mix565(Theme::bg, ambientColor, 0.42f));

  display.fillCircle(cx, cy, 10, ambientColor);
  display.fillCircle(cx, cy, 7, mix565(Theme::bg, ambientColor, 0.35f));
  display.fillCircle(cx, cy, 2, Theme::bg);
}

void drawVuMeter(uint32_t now) {
  auto& display = M5Cardputer.Display;
  display.fillRect(6, 189, 123, 27, Theme::bg);
  const bool active = mp3 != nullptr && mp3->isRunning();
  const float level = (active && audioOutput) ? (audioOutput->level() / 100.0f) : 0.0f;
  const int baseY = 213;
  for (int i = 0; i < 8; ++i) {
    const float wave = 0.72f + 0.28f * sinf(now * 0.006f + i * 0.9f);
    const float target = level * kVuShape[i] * wave;
    vuLevels[i] += (target - vuLevels[i]) * 0.32f;
    if (vuLevels[i] < 0.0f) vuLevels[i] = 0.0f;
    const int height = 2 + static_cast<int>(vuLevels[i] * 20.0f);
    uint16_t color = mix565(Theme::panelAlt, ambientColor, 0.35f + vuLevels[i] * 0.65f);
    if (vuLevels[i] > 0.78f) color = mix565(Theme::warn, Theme::bad, 0.35f);
    display.fillRoundRect(8 + i * 15, baseY - height, 11, height, 3, color);
  }
}

void drawTitle() {
  auto& display = M5Cardputer.Display;
  display.fillRect(4, 111, 127, 32, Theme::bg);

  const String title = tracks.empty() ? String("Brak utworow") : toAscii(tracks[selectedTrack].title);
  display.setFont(kFontBold);
  display.setTextColor(Theme::text, Theme::bg);
  display.setClipRect(4, 112, 127, 16);
  const int width = display.textWidth(title);
  if (width <= 127) {
    display.setCursor((Layout::width - width) / 2, 112);
    display.print(title);
  } else {
    const int gap = 26;
    const int offset = static_cast<int>((millis() / 30) % static_cast<uint32_t>(width + gap));
    display.setCursor(6 - offset, 112);
    display.print(title);
    display.setCursor(6 - offset + width + gap, 112);
    display.print(title);
  }
  display.clearClipRect();

  String album = tracks.empty() ? String("Dodaj MP3 do ~/Music")
                                : (tracks[selectedTrack].album.length()
                                       ? toAscii(tracks[selectedTrack].album)
                                       : String("Biblioteka lokalna"));
  album = ellipsize(album, 121, kFontTiny);
  textCentered(album, 129, Theme::muted, Theme::bg, kFontTiny);
}

void drawProgressAndState() {
  auto& display = M5Cardputer.Display;
  display.fillRect(4, 143, 127, 44, Theme::bg);

  const float progress = currentProgress();
  display.fillRoundRect(8, 145, 119, 6, 3, Theme::panelAlt);
  const int fillWidth = static_cast<int>(119 * progress);
  if (fillWidth > 1) display.fillRoundRect(8, 145, fillWidth, 6, 3, ambientColor);
  if (progress > 0.0f) {
    const int knobX = 8 + static_cast<int>(118 * progress);
    display.fillCircle(knobX, 148, 3, Theme::text);
  }

  const uint32_t elapsed = (mp3 != nullptr && trackStartedMs != 0) ? (millis() - trackStartedMs) / 1000 : 0;
  textAt(formatTime(elapsed), 8, 154, Theme::muted, Theme::bg, kFontTiny);
  const String percentage = String(static_cast<int>(progress * 100.0f)) + "%";
  textAt(percentage, Layout::width - 8 - textW(percentage, kFontTiny), 154,
         Theme::muted, Theme::bg, kFontTiny);

  const bool playing = mp3 != nullptr && mp3->isRunning();
  if (playing) {
    display.fillTriangle(8, 169, 8, 180, 19, 174, Theme::good);
    textAt("ODTWARZANIE", 23, 171, Theme::good, Theme::bg, kFontTiny);
  } else {
    display.fillRoundRect(8, 170, 10, 10, 2, Theme::muted);
    textAt(tracks.empty() ? String("BRAK PLIKOW") : String("ZATRZYMANO"), 23, 171, Theme::muted, Theme::bg,
           kFontTiny);
  }

  const uint8_t volume = muted ? 0 : speakerVolume;
  drawSpeakerIcon(98, 169, volume, muted ? Theme::dim : Theme::muted);
  display.fillRoundRect(114, 172, 13, 4, 2, Theme::panelAlt);
  const int volumeWidth = (volume * 13) / 255;
  if (volumeWidth > 1) {
    display.fillRoundRect(114, 172, volumeWidth, 4, 2, muted ? Theme::dim : ambientColor);
  }
}

void drawOverlays() {
  auto& display = M5Cardputer.Display;
  const uint32_t now = millis();

  if (toastUntil != 0 && static_cast<int32_t>(toastUntil - now) > 0) {
    const String message = ellipsize(toastText, 107, kFontTiny);
    const int width = textW(message, kFontTiny) + 14;
    const int x = (Layout::width - width) / 2;
    display.fillRoundRect(x, 164, width, 22, 9, Theme::panelAlt);
    display.drawRoundRect(x, 164, width, 22, 9, toastColor);
    textAt(message, x + 7, 171, Theme::text, Theme::panelAlt, kFontTiny);
  }

  if (volumeOverlayUntil != 0 && static_cast<int32_t>(volumeOverlayUntil - now) > 0) {
    const int x = 16;
    const int y = 164;
    const int width = 103;
    const int height = 22;
    display.fillRoundRect(x, y, width, height, 9, Theme::panelAlt);
    display.drawRoundRect(x, y, width, height, 9, ambientColor);
    const uint8_t volume = muted ? 0 : speakerVolume;
    drawSpeakerIcon(x + 7, y + 7, volume, ambientColor);
    display.fillRoundRect(x + 26, y + 9, 66, 4, 2, Theme::panel);
    const int fill = (volume * 66) / 255;
    if (fill > 1) display.fillRoundRect(x + 26, y + 9, fill, 4, 2, ambientColor);
  }
}

void drawFooter(const String& hints) {
  auto& display = M5Cardputer.Display;
  display.fillRect(0, Layout::footerY, Layout::width, Layout::height - Layout::footerY, Theme::panel);
  display.drawLine(0, Layout::footerY, Layout::width - 1, Layout::footerY, Theme::border);
  textCentered(hints, Layout::footerY + 5, Theme::muted, Theme::panel, kFontTiny);
}

void drawFooterCycle() {
  if (tracks.empty()) {
    drawFooter("R odswiez  C Wi-Fi");
    return;
  }
  const int phase = (millis() / 4000) % 3;
  if (phase == 0) {
    drawFooter("ENTER graj  BS stop");
  } else if (phase == 1) {
    drawFooter("TAB lista  H pomoc");
  } else {
    drawFooter("Fn^v utwor  <> glos");
  }
}

void drawPlayerDynamic() {
  const uint32_t now = millis();
  drawVinyl(Layout::vinylCx, Layout::vinylCy, Layout::vinylRadius, now);
  drawVuMeter(now);
  drawTitle();
  drawProgressAndState();
  drawOverlays();
}

void drawPlayerStatic() {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();
  drawFooterCycle();

  textAt("TERAZ GRA", 8, 21, Theme::muted, Theme::bg, kFontTiny);
  const String counter = tracks.empty() ? String("0/0")
                                        : String(selectedTrack + 1) + "/" + String(tracks.size());
  textAt(counter, Layout::width - 8 - textW(counter, kFontTiny), 21, ambientColor, Theme::bg, kFontTiny);

  drawPlayerDynamic();
}

// ---------------------------------------------------------------------------
// Track list
// ---------------------------------------------------------------------------

void drawList() {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();

  textAt("PLAYLISTA", 8, 21, Theme::text, Theme::bg, kFontBold);
  const String counter = String(tracks.size()) + " utw.";
  textAt(counter, Layout::width - 8 - textW(counter, kFontTiny), 24, Theme::muted, Theme::bg, kFontTiny);

  constexpr int rows = 7;
  constexpr int rowHeight = 25;
  constexpr int listY = 38;

  if (tracks.empty()) {
    display.fillRoundRect(12, 78, 111, 74, 12, Theme::panel);
    display.drawRoundRect(12, 78, 111, 74, 12, Theme::border);
    textAt("Brak utworow", 30, 92, Theme::text, Theme::panel, kFontBold);
    textAt("MP3", 56, 107, Theme::muted, Theme::panel, kFontTiny);
    textAt("Wgraj pliki do", 25, 124, Theme::muted, Theme::panel, kFontTiny);
    textAt("~/Music na RPi", 24, 136, Theme::muted, Theme::panel, kFontTiny);
    drawFooter("R odswiez  BS wroc");
    return;
  }

  if (listCursor >= static_cast<int>(tracks.size())) listCursor = static_cast<int>(tracks.size()) - 1;
  if (listCursor < 0) listCursor = 0;
  if (listCursor < listOffset) listOffset = listCursor;
  if (listCursor >= listOffset + rows) listOffset = listCursor - rows + 1;
  int maxOffset = static_cast<int>(tracks.size()) - rows;
  if (maxOffset < 0) maxOffset = 0;
  if (listOffset > maxOffset) listOffset = maxOffset;
  if (listOffset < 0) listOffset = 0;

  for (int row = 0; row < rows; ++row) {
    const int index = listOffset + row;
    if (index >= static_cast<int>(tracks.size())) break;
    const int y = listY + row * rowHeight;
    const bool selected = index == listCursor;
    const bool playing = index == selectedTrack && mp3 != nullptr && mp3->isRunning();

    if (selected) {
      display.fillRoundRect(5, y, 125, 22, 6, Theme::panelAlt);
      display.fillRoundRect(5, y, 3, 22, 2, ambientColor);
    }

    char number[4];
    snprintf(number, sizeof(number), "%02d", index + 1);
    textAt(String(number), 11, y + 7, selected ? ambientColor : Theme::muted,
           selected ? Theme::panelAlt : Theme::bg, kFontTiny);

    if (playing) {
      display.fillTriangle(29, y + 6, 29, y + 16, 37, y + 11, Theme::good);
    } else if (index == selectedTrack) {
      display.fillRect(31, y + 9, 5, 5, Theme::dim);
    }

    const String title = ellipsize(toAscii(tracks[index].title), 88, kFontTiny);
    textAt(title, 41, y + 7, selected ? Theme::text : Theme::muted,
           selected ? Theme::panelAlt : Theme::bg, kFontTiny);
  }

  if (listOffset > 0) {
    display.fillTriangle(130, 44, 130, 36, 134, 40, Theme::muted);
  }
  if (listOffset + rows < static_cast<int>(tracks.size())) {
    display.fillTriangle(130, 208, 130, 216, 134, 212, Theme::muted);
  }

  drawFooter("Fn^v wybor  BS wroc");
}

// ---------------------------------------------------------------------------
// Help, error, confirmation and setup screens
// ---------------------------------------------------------------------------

void drawHelp() {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();
  textAt("STEROWANIE", 8, 21, Theme::text, Theme::bg, kFontBold);

  const char* keys[] = {
      "Fn^v", "Fn<>", "ENTER", "BACKSPACE", "TAB", "M", "R", "C", "H",
  };
  const char* descriptions[] = {
      "utwor - / +", "glosnosc", "graj / stop", "zatrzymaj", "playlista",
      "wycisz", "odswiez", "Wi-Fi", "pomoc",
  };

  constexpr int count = 9;
  for (int i = 0; i < count; ++i) {
    const int y = 38 + i * 19;
    if ((i & 1) == 0) {
      display.fillRoundRect(5, y - 3, 125, 16, 4, Theme::panel);
    }
    textAt(keys[i], 8, y, ambientColor, Theme::bg, kFontTiny);
    textAt(descriptions[i], 68, y, Theme::muted, Theme::bg, kFontTiny);
  }
  drawFooter("klawisz = powrot");
}

void drawError() {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();

  display.fillTriangle(67, 34, 92, 78, 42, 78, mix565(Theme::bg, Theme::warn, 0.22f));
  display.drawTriangle(67, 38, 88, 74, 46, 74, Theme::warn);
  textAt("!", 63, 48, Theme::warn, Theme::bg, kFontHuge);
  textCentered("BRAK POLACZENIA", 88, Theme::text, Theme::bg, kFontBold);
  drawWrapped(errorDetail, 8, 106, 119, 10, Theme::muted, Theme::bg, kFontTiny);

  textAt("R", 14, 174, ambientColor, Theme::bg, kFontTiny);
  textAt("ponow probe", 30, 174, Theme::muted, Theme::bg, kFontTiny);
  textAt("C", 14, 187, ambientColor, Theme::bg, kFontTiny);
  textAt("ustawienia Wi-Fi", 30, 187, Theme::muted, Theme::bg, kFontTiny);
  textAt("H", 14, 200, Theme::dim, Theme::bg, kFontTiny);
  textAt("pomoc", 30, 200, Theme::dim, Theme::bg, kFontTiny);

  drawFooter("R ponow  C Wi-Fi");
}

void drawConfirmPortal() {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();

  display.fillRoundRect(8, 34, 119, 164, 14, Theme::panel);
  display.drawRoundRect(8, 34, 119, 164, 14, Theme::border);
  textCentered("ZMIENIC", 46, Theme::text, Theme::panel, kFontBold);
  textCentered("USTAWIENIA?", 61, Theme::text, Theme::panel, kFontBold);
  drawWrapped("Cardputer rozlaczy sie z Wi-Fi i uruchomi punkt dostepu Cardputer-Music.", 16, 88, 103, 10,
              Theme::muted, Theme::panel, kFontTiny);

  display.fillRoundRect(20, 142, 95, 22, 6, Theme::good);
  textCentered("ENTER = TAK", 149, Theme::bg, Theme::good, kFontTiny);
  display.fillRoundRect(20, 170, 95, 22, 6, Theme::panelAlt);
  textCentered("BS = NIE", 177, Theme::text, Theme::panelAlt, kFontTiny);
  drawFooter("ENTER tak  BS nie");
}

void drawPortalHeader() {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();
  textAt("KONFIGURACJA", 8, 21, Theme::text, Theme::bg, kFontBold);
  textAt("AP Cardputer-Music", 8, 38, ambientColor, Theme::bg, kFontTiny);
  textAt("haslo: musicsetup", 8, 47, Theme::muted, Theme::bg, kFontTiny);
  textAt("http://192.168.4.1", 8, 56, Theme::good, Theme::bg, kFontTiny);
}

String* setupValue(int field) {
  switch (field) {
    case 0: return &wifiSsid;
    case 1: return &wifiPassword;
    case 2: return &serverHost;
    default: return &serverPortInput;
  }
}

void drawSetupEditor() {
  auto& display = M5Cardputer.Display;
  drawPortalHeader();

  const char* labels[] = {"SSID", "HASLO", "SERWER", "PORT"};
  const int rowY[] = {68, 96, 124, 152};
  constexpr int rowHeight = 26;
  display.setTextSize(1);

  for (int field = 0; field < 4; ++field) {
    const bool selected = field == setupField;
    const uint16_t rowColor = selected ? Theme::panelAlt : Theme::panel;
    display.fillRoundRect(6, rowY[field], 123, rowHeight, 6, rowColor);
    if (selected) display.drawRoundRect(6, rowY[field], 123, rowHeight, 6, ambientColor);

    textAt(labels[field], 10, rowY[field] + 2, selected ? ambientColor : Theme::muted, rowColor, kFontTiny);

    String value = *setupValue(field);
    if (field == 1) {
      String masked;
      for (size_t i = 0; i < value.length(); ++i) masked += '*';
      value = masked;
    }
    const size_t cursor = setupCursor[field] > value.length() ? value.length() : setupCursor[field];
    const size_t visibleStart = cursor > 15 ? cursor - 15 : 0;
    String visible = value.substring(visibleStart, visibleStart + 15);
    if (selected) {
      const size_t cursorInView = cursor - visibleStart;
      visible = visible.substring(0, cursorInView) + "_" + visible.substring(cursorInView);
    }
    textAt(visible, 10, rowY[field] + 11, selected ? Theme::text : Theme::muted, rowColor, kFontSmall);
  }

  if (!statusText.isEmpty()) {
    textAt(ellipsize(statusText, 119, kFontTiny), 8, 184, Theme::warn, Theme::bg, kFontTiny);
  }
  textAt("Fn^v pole  <> kursor", 8, 199, Theme::dim, Theme::bg, kFontTiny);
  textAt("ENTER dalej/zapisz", 8, 211, Theme::dim, Theme::bg, kFontTiny);
  textAt("BS kasuje Ctrl+BS=0", 8, 223, Theme::dim, Theme::bg, kFontTiny);
}

void drawConnecting(const String& title, const String& detail) {
  auto& display = M5Cardputer.Display;
  display.fillScreen(Theme::bg);
  drawStatusBar();

  const uint32_t now = millis();
  const int cx = Layout::vinylCx;
  const int cy = 76;
  const int angle = static_cast<int>((now / 4) % 360);
  display.drawArc(cx, cy, 22, 26, angle, angle + 92, ambientColor);
  display.drawArc(cx, cy, 13, 16, angle + 180, angle + 255, mix565(Theme::bg, ambientColor, 0.45f));
  display.fillCircle(cx, cy, 4, ambientColor);

  const String shown = ellipsize(title, 119, kFontBold);
  textCentered(shown, 114, Theme::text, Theme::bg, kFontBold);
  drawWrapped(detail, 8, 138, 119, 11, Theme::muted, Theme::bg, kFontTiny);

  const int dots = (now / 250) % 4;
  for (int i = 0; i < 4; ++i) {
    display.fillCircle(52 + i * 10, 192, 2, i < dots ? ambientColor : Theme::dim);
  }
  drawFooter("Prosze czekac...");
}

void drawSplashFrame() {
  auto& display = M5Cardputer.Display;
  const uint32_t now = millis();
  display.fillScreen(Theme::bg);

  drawVinyl(Layout::vinylCx, 68, 31, now);
  textCentered("CARDPUTER", 114, Theme::text, Theme::bg, kFontBig);
  textCentered("MUSIC", 133, ambientColor, Theme::bg, kFontHuge);
  textCentered("odtwarzacz z RPi", 168, Theme::muted, Theme::bg, kFontTiny);

  for (int i = 0; i < 10; ++i) {
    const int height = 2 + static_cast<int>((sinf(now * 0.008f + i * 0.7f) + 1.0f) * 6.0f);
    const uint16_t color = (i % 3 == 0) ? ambientColor : mix565(Theme::bg, ambientColor, 0.45f);
    display.fillRoundRect(30 + i * 8, 202 - height, 5, height, 2, color);
  }
  textAt(String("v") + kVersion, 8, 216, Theme::dim, Theme::bg, kFontTiny);
  textCentered("uruchamianie...", 228, Theme::dim, Theme::bg, kFontTiny);
}

// ---------------------------------------------------------------------------
// Network and playlist
// ---------------------------------------------------------------------------

void loadSettings() {
  settings.begin("music", true);
  wifiSsid = settings.getString("ssid", "");
  wifiPassword = settings.getString("password", "");
  serverHost = settings.getString("host", "");
  serverPort = static_cast<uint16_t>(settings.getUInt("port", 8080));
  settings.end();

  serverPortInput = String(serverPort);
  setupCursor[0] = wifiSsid.length();
  setupCursor[1] = wifiPassword.length();
  setupCursor[2] = serverHost.length();
  setupCursor[3] = serverPortInput.length();
}

bool refreshTracks() {
  HTTPClient request;
  const String url = baseUrl + "/api/tracks";
  if (!request.begin(url)) {
    statusText = "Nie mozna polaczyc z serwerem";
    return false;
  }
  request.setTimeout(5000);
  const int code = request.GET();
  if (code != HTTP_CODE_OK) {
    statusText = "Serwer nie odpowiada";
    request.end();
    return false;
  }

  JsonDocument document;
  const DeserializationError error = deserializeJson(document, request.getStream());
  request.end();
  if (error || !document.is<JsonArray>()) {
    statusText = "Niepoprawna playlista";
    return false;
  }

  tracks.clear();
  for (JsonObject item : document.as<JsonArray>()) {
    Track track;
    track.title = item["title"] | "(bez nazwy)";
    track.album = item["album"] | "";
    tracks.push_back(track);
  }

  if (tracks.empty()) {
    selectedTrack = 0;
  } else if (selectedTrack >= static_cast<int>(tracks.size())) {
    selectedTrack = static_cast<int>(tracks.size()) - 1;
  }
  return true;
}

void stopPlayback() {
  if (mp3) {
    if (mp3->isRunning()) mp3->stop();
    delete mp3;
    mp3 = nullptr;
  }
  if (audioSource) {
    audioSource->close();
    delete audioSource;
    audioSource = nullptr;
  }
  if (audioOutput) {
    audioOutput->stop();
    delete audioOutput;
    audioOutput = nullptr;
  }
  M5Cardputer.Speaker.stop(0);
  trackStartedMs = 0;
  for (int i = 0; i < 8; ++i) vuLevels[i] = 0.0f;
}

bool startTrack() {
  if (tracks.empty()) {
    showToast("Brak utworow MP3", Theme::warn);
    return false;
  }
  if (!WiFi.isConnected()) {
    showToast("Brak polaczenia z Wi-Fi", Theme::bad);
    return false;
  }

  stopPlayback();
  const String url = baseUrl + "/api/track?id=" + String(selectedTrack);
  audioSource = new AudioFileSourceHTTPStream(url.c_str());
  if (!audioSource) return false;
  audioSource->useHTTP10();
  audioOutput = new CardputerAudioOutput(&M5Cardputer.Speaker);
  audioOutput->SetGain(0.85f);
  mp3 = new AudioGeneratorMP3();

  if (!mp3->begin(audioSource, audioOutput)) {
    stopPlayback();
    showToast("Nie mozna odtworzyc MP3", Theme::bad);
    return false;
  }

  M5Cardputer.Speaker.setVolume(muted ? 0 : speakerVolume);
  trackStartedMs = millis();
  ledHueTarget = static_cast<float>(esp_random() % 360);
  lastAmbientHueChange = millis();
  statusText = "Odtwarzanie";
  showToast("Odtwarzanie: " + toAscii(tracks[selectedTrack].title), Theme::good);
  return true;
}

void drawErrorScreen(const String& message) {
  stopPlayback();
  errorDetail = message;
  screen = ERROR_SCREEN;
  drawError();
}

bool connectToNetwork() {
  loadSettings();
  if (wifiSsid.isEmpty() || serverHost.isEmpty()) {
    startSetupPortal();
    return false;
  }

  stopPlayback();
  screen = CONNECTING;
  drawConnecting("LACZENIE Z WI-FI", "Siec: " + toAscii(wifiSsid) + "\nCzekam na polaczenie...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());

  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    M5Cardputer.update();
    updateAmbientLed();
    drawConnecting("LACZENIE Z WI-FI", "Siec: " + toAscii(wifiSsid) + "\nCzekam na polaczenie...");
    delay(100);
  }

  if (!WiFi.isConnected()) {
    drawErrorScreen("Nie mozna polaczyc z Wi-Fi \"" + toAscii(wifiSsid) + "\".\nSprawdz nazwe sieci i haslo.");
    return false;
  }

  baseUrl = "http://" + serverHost + ":" + String(serverPort);
  drawConnecting("POBIERANIE LISTY", baseUrl + "\nLacze z serwerem MP3...");
  updateAmbientLed(true);
  if (!refreshTracks()) {
    drawErrorScreen("Serwer muzyki nie odpowiada.\n" + baseUrl +
                    "\nUruchom serwer na Raspberry Pi i sprawdz adres.");
    return false;
  }

  screen = PLAYER;
  selectedTrack = tracks.empty() ? 0 : selectedTrack;
  drawPlayerStatic();
  if (tracks.empty()) {
    showToast("Brak plikow MP3 na serwerze", Theme::warn);
  } else {
    showToast(String(tracks.size()) + " utworow gotowych", Theme::good);
  }
  return true;
}

void refreshPlaylist() {
  if (WiFi.status() != WL_CONNECTED) {
    showToast("Brak polaczenia z Wi-Fi", Theme::bad);
    return;
  }
  showToast("Odswiezanie playlisty...", ambientColor);
  if (refreshTracks()) {
    if (screen == PLAYER) drawPlayerStatic();
    if (screen == TRACK_LIST) drawList();
    showToast(String(tracks.size()) + " utworow", Theme::good);
  } else {
    showToast("Nie mozna pobrac listy", Theme::bad);
  }
}

// ---------------------------------------------------------------------------
// Configuration portal
// ---------------------------------------------------------------------------

void handlePortalScan() {
  const int found = WiFi.scanNetworks();
  String json = "[";
  bool first = true;
  for (int i = 0; i < found; ++i) {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    if (!first) json += ',';
    first = false;
    json += "{\"ssid\":\"";
    json += jsonEscape(ssid);
    json += "\",\"rssi\":";
    json += String(WiFi.RSSI(i));
    json += ",\"secure\":";
    json += WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? "true" : "false";
    json += '}';
  }
  json += ']';
  WiFi.scanDelete();
  setupServer.send(200, "application/json; charset=utf-8", json);
}

void handlePortalRoot() {
  String page = FPSTR(kPortalHtml);
  page.replace("%SSID%", htmlEscape(wifiSsid));
  page.replace("%HOST%", htmlEscape(serverHost));
  page.replace("%PORT%", htmlEscape(serverPortInput));
  page.replace("%VERSION%", kVersion);
  setupServer.send(200, "text/html; charset=utf-8", page);
}

void handlePortalSave() {
  String ssid = setupServer.arg("ssid");
  String password = setupServer.arg("password");
  String host = setupServer.arg("host");
  const long port = setupServer.arg("port").toInt();
  if (ssid.isEmpty() || host.isEmpty() || port < 1 || port > 65535) {
    setupServer.send(400, "text/plain; charset=utf-8", "Niepoprawne dane. Wroc i sprawdz formularz.");
    return;
  }
  if (password.isEmpty()) password = wifiPassword;

  wifiSsid = ssid;
  wifiPassword = password;
  serverHost = host;
  serverPort = static_cast<uint16_t>(port);
  serverPortInput = String(serverPort);

  settings.begin("music", false);
  settings.putString("ssid", wifiSsid);
  settings.putString("password", wifiPassword);
  settings.putString("host", serverHost);
  settings.putUInt("port", serverPort);
  settings.end();

  setupServer.send(200, "text/html; charset=utf-8",
                   "<!doctype html><meta charset=utf-8><title>Cardputer Music</title>"
                   "<style>body{font:16px system-ui;background:#07131d;color:#e8f4fa;display:grid;"
                   "place-items:center;height:100vh;margin:0}div{text-align:center;padding:28px;"
                   "border:1px solid #244251;border-radius:16px;background:#0e202b}h1{color:#35d4f4}</style>"
                   "<div><h1>Zapisano</h1><p>Cardputer uruchomi sie ponownie i polaczy z siecia "
                   "<b>" + htmlEscape(wifiSsid) + "</b>.</p></div>");
  delay(900);
  ESP.restart();
}

void startSetupPortal() {
  stopPlayback();
  screen = CONFIG_PORTAL;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Cardputer-Music", "musicsetup");

  if (!portalRoutesReady) {
    setupServer.on("/", HTTP_GET, handlePortalRoot);
    setupServer.on("/scan", HTTP_GET, handlePortalScan);
    setupServer.on("/save", HTTP_POST, handlePortalSave);
    portalRoutesReady = true;
  }
  setupServer.begin();

  if (serverPortInput.isEmpty()) serverPortInput = String(serverPort);
  for (int field = 0; field < 4; ++field) setupCursor[field] = setupValue(field)->length();
  setupField = 0;
  statusText = "";
  drawSetupEditor();
}

bool saveSetupValues() {
  const long parsedPort = serverPortInput.toInt();
  if (wifiSsid.isEmpty() || serverHost.isEmpty() || parsedPort < 1 || parsedPort > 65535) {
    statusText = "Wpisz SSID, serwer i port";
    drawSetupEditor();
    return false;
  }
  serverPort = static_cast<uint16_t>(parsedPort);
  settings.begin("music", false);
  settings.putString("ssid", wifiSsid);
  settings.putString("password", wifiPassword);
  settings.putString("host", serverHost);
  settings.putUInt("port", serverPort);
  settings.end();

  statusText = "Zapisano. Restart...";
  drawSetupEditor();
  delay(800);
  ESP.restart();
  return true;
}

void handleSetupKeys(const Keyboard_Class::KeysState& keys) {
  bool redraw = false;

  if (keys.fn) {
    for (char key : keys.word) {
      if (key == 'r' || key == 'R') ESP.restart();
    }
  }

  for (char key : keys.word) {
    if (keys.fn && key == ';') {
      setupField = (setupField + 3) % 4;
      redraw = true;
    } else if (keys.fn && key == '.') {
      setupField = (setupField + 1) % 4;
      redraw = true;
    } else if (keys.fn && key == ',') {
      if (setupCursor[setupField] > 0) --setupCursor[setupField];
      redraw = true;
    } else if (keys.fn && key == '/') {
      if (setupCursor[setupField] < setupValue(setupField)->length()) ++setupCursor[setupField];
      redraw = true;
    } else if (key >= 32 && key <= 126) {
      String* value = setupValue(setupField);
      const size_t limit = setupField == 1 || setupField == 2 ? 64 : (setupField == 3 ? 5 : 32);
      if (value->length() < limit) {
        const size_t cursor = setupCursor[setupField];
        *value = value->substring(0, cursor) + String(key) + value->substring(cursor);
        ++setupCursor[setupField];
      }
      statusText = "";
      redraw = true;
    }
  }

  if (keys.del) {
    String* value = setupValue(setupField);
    if (keys.ctrl) {
      *value = "";
      setupCursor[setupField] = 0;
    } else if (setupCursor[setupField] > 0) {
      const size_t cursor = setupCursor[setupField];
      *value = value->substring(0, cursor - 1) + value->substring(cursor);
      --setupCursor[setupField];
    }
    statusText = "";
    redraw = true;
  }

  if (keys.tab || keys.enter) {
    if (keys.ctrl || (keys.enter && setupField == 3)) {
      saveSetupValues();
      return;
    }
    setupField = (setupField + 1) % 4;
    redraw = true;
  }

  if (redraw) drawSetupEditor();
}

// ---------------------------------------------------------------------------
// Playback and key handling
// ---------------------------------------------------------------------------

void pumpAudio() {
  if (!mp3 || !mp3->isRunning()) return;
  if (mp3->loop()) return;

  const uint32_t playedFor = trackStartedMs == 0 ? 0 : millis() - trackStartedMs;
  stopPlayback();

  if (playedFor > 3000 && selectedTrack + 1 < static_cast<int>(tracks.size())) {
    ++selectedTrack;
    if (startTrack()) {
      if (screen == PLAYER) drawPlayerStatic();
      if (screen == TRACK_LIST) drawList();
      return;
    }
  }

  statusText = "Utwor zakonczony";
  showToast("Koniec playlisty", Theme::muted);
  if (screen == PLAYER) {
    drawPlayerStatic();
  } else if (screen == TRACK_LIST) {
    drawList();
  }
}

void adjustVolume(int delta) {
  if (muted && delta > 0) muted = false;
  speakerVolume = clampVolume(static_cast<int>(speakerVolume) + delta);
  if (speakerVolume == 0) {
    muted = true;
  } else if (!muted) {
    volumeBeforeMute = speakerVolume;
  }
  M5Cardputer.Speaker.setVolume(muted ? 0 : speakerVolume);
  volumeOverlayUntil = millis() + 1400;
  if (screen == PLAYER) drawPlayerDynamic();
}

void toggleMute() {
  if (muted) {
    muted = false;
    speakerVolume = volumeBeforeMute == 0 ? 160 : volumeBeforeMute;
    showToast("Dzwiek wlaczony", Theme::good);
  } else {
    volumeBeforeMute = speakerVolume;
    muted = true;
    showToast("Wyciszono", Theme::warn);
  }
  M5Cardputer.Speaker.setVolume(muted ? 0 : speakerVolume);
  volumeOverlayUntil = millis() + 1400;
  if (screen == PLAYER) drawPlayerDynamic();
}

void togglePlayback() {
  if (mp3 != nullptr && mp3->isRunning()) {
    stopPlayback();
    statusText = "Zatrzymano";
    showToast("Zatrzymano", Theme::muted);
  } else {
    startTrack();
  }
  if (screen == PLAYER) drawPlayerStatic();
}

void changeTrack(int delta) {
  if (tracks.empty()) {
    showToast("Brak utworow MP3", Theme::warn);
    if (screen == PLAYER) drawPlayerDynamic();
    return;
  }
  const int count = static_cast<int>(tracks.size());
  selectedTrack = (selectedTrack + delta + count) % count;

  if (mp3 != nullptr && mp3->isRunning()) {
    startTrack();
  } else {
    showToast("Wybrano: " + toAscii(tracks[selectedTrack].title), Theme::accent);
  }
  if (screen == PLAYER) drawPlayerStatic();
  if (screen == TRACK_LIST) {
    listCursor = selectedTrack;
    drawList();
  }
}

void openTrackList() {
  listCursor = selectedTrack;
  if (listCursor >= static_cast<int>(tracks.size())) listCursor = tracks.empty() ? 0 : static_cast<int>(tracks.size()) - 1;
  listOffset = 0;
  screen = TRACK_LIST;
  drawList();
}

void openHelp() {
  screen = HELP;
  drawHelp();
}

void openPortalConfirm() {
  screen = CONFIRM_PORTAL;
  drawConfirmPortal();
}

void handlePlayerKey(char key) {
  switch (key) {
    case 'w':
    case 'W':
      changeTrack(-1);
      break;
    case 's':
    case 'S':
      changeTrack(1);
      break;
    case 'a':
    case 'A':
      adjustVolume(-16);
      break;
    case 'd':
    case 'D':
      adjustVolume(16);
      break;
    case 'm':
    case 'M':
      toggleMute();
      break;
    case 'r':
    case 'R':
      refreshPlaylist();
      break;
    case 'h':
    case 'H':
      openHelp();
      break;
    case 'c':
    case 'C':
      openPortalConfirm();
      break;
    case 'p':
    case 'P':
      startTrack();
      drawPlayerStatic();
      break;
    case 'x':
    case 'X':
      stopPlayback();
      statusText = "Zatrzymano";
      showToast("Zatrzymano", Theme::muted);
      drawPlayerStatic();
      break;
    case 'l':
    case 'L':
      openTrackList();
      break;
    default:
      break;
  }
}

void handleMainKeys(const Keyboard_Class::KeysState& keys) {
  if (screen == PLAYER) {
    for (char key : keys.word) {
      if (keys.fn && key == ';') {
        changeTrack(-1);
      } else if (keys.fn && key == '.') {
        changeTrack(1);
      } else if (keys.fn && key == ',') {
        adjustVolume(-16);
      } else if (keys.fn && key == '/') {
        adjustVolume(16);
      } else if (keys.fn && (key == 'r' || key == 'R')) {
        openPortalConfirm();
      } else {
        handlePlayerKey(key);
      }
    }
    if (keys.tab) openTrackList();
    if (keys.enter) togglePlayback();
    if (keys.del) {
      stopPlayback();
      statusText = "Zatrzymano";
      showToast("Zatrzymano", Theme::muted);
      drawPlayerStatic();
    }
    return;
  }

  if (screen == TRACK_LIST) {
    for (char key : keys.word) {
      if (keys.fn && key == ';') {
        if (listCursor > 0) --listCursor;
        drawList();
      } else if (keys.fn && key == '.') {
        if (listCursor + 1 < static_cast<int>(tracks.size())) ++listCursor;
        drawList();
      } else if (key == 'w' || key == 'W') {
        if (listCursor > 0) --listCursor;
        drawList();
      } else if (key == 's' || key == 'S') {
        if (listCursor + 1 < static_cast<int>(tracks.size())) ++listCursor;
        drawList();
      } else if (key == 'p' || key == 'P') {
        if (!tracks.empty()) {
          selectedTrack = listCursor;
          startTrack();
        }
        screen = PLAYER;
        drawPlayerStatic();
      }
    }
    if (keys.enter && !tracks.empty()) {
      selectedTrack = listCursor;
      startTrack();
      screen = PLAYER;
      drawPlayerStatic();
    }
    if (keys.del || keys.tab) {
      screen = PLAYER;
      drawPlayerStatic();
    }
    return;
  }

  if (screen == HELP) {
    screen = PLAYER;
    drawPlayerStatic();
    return;
  }

  if (screen == ERROR_SCREEN) {
    for (char key : keys.word) {
      if (key == 'r' || key == 'R') {
        connectToNetwork();
        return;
      }
      if (key == 'c' || key == 'C') {
        startSetupPortal();
        return;
      }
      if (key == 'h' || key == 'H') {
        openHelp();
        return;
      }
    }
    return;
  }

  if (screen == CONFIRM_PORTAL) {
    if (keys.enter) {
      startSetupPortal();
    } else if (keys.del) {
      screen = PLAYER;
      drawPlayerStatic();
    }
    return;
  }
}

// ---------------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------------

void updateScreen() {
  const uint32_t now = millis();
  if (screen == PLAYER) {
    if (now - lastPlayerDynamic >= 100) {
      lastPlayerDynamic = now;
      drawPlayerDynamic();
    }
    if (now - lastStatusDraw >= 1000) {
      lastStatusDraw = now;
      drawStatusBar();
      drawFooterCycle();
    }
  } else if (screen == TRACK_LIST || screen == HELP || screen == ERROR_SCREEN ||
             screen == CONFIRM_PORTAL) {
    if (now - lastStatusDraw >= 1000) {
      lastStatusDraw = now;
      drawStatusBar();
    }
  }
}

void setup() {
  auto config = M5.config();
  M5Cardputer.begin(config);
  M5Cardputer.Display.setRotation(0);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Speaker.setVolume(speakerVolume);
  Serial.begin(115200);
  initAmbientLed();

  const uint32_t splashStarted = millis();
  while (millis() - splashStarted < 1500) {
    updateAmbientLed();
    drawSplashFrame();
    delay(45);
  }

  loadSettings();
  if (wifiSsid.isEmpty() || serverHost.isEmpty()) {
    startSetupPortal();
  } else {
    connectToNetwork();
  }
}

void loop() {
  M5Cardputer.update();
  updateAmbientLed();

  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    const auto keys = M5Cardputer.Keyboard.keysState();
    if (screen == CONFIG_PORTAL) {
      handleSetupKeys(keys);
    } else {
      handleMainKeys(keys);
    }
  }

  if (screen == CONFIG_PORTAL) {
    setupServer.handleClient();
    if (millis() - lastPortalRefresh > 2000) {
      lastPortalRefresh = millis();
      drawSetupEditor();
    }
    delay(2);
    return;
  }

  pumpAudio();
  updateScreen();
  delay(1);
}
