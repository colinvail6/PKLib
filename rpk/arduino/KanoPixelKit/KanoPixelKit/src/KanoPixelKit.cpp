#include "KanoPixelKit.h"
#include "soc/rtc_cntl_reg.h"
#include "esp_system.h"

#if !KPK_ARDUINO_V3
#define KPK_BUZZER_CHANNEL 4
#endif

static const uint8_t INPUT_PINS[KPK_INPUT_COUNT] = {
  KPK_JOY_UP_PIN, KPK_JOY_DOWN_PIN, KPK_JOY_LEFT_PIN, KPK_JOY_RIGHT_PIN,
  KPK_JOY_CLICK_PIN, KPK_BTN_A_PIN, KPK_BTN_B_PIN, KPK_BTN_RESET_PIN
};

KanoPixelKit::KanoPixelKit()
  : matrix(leds, KPK_WIDTH, KPK_HEIGHT, KPK_MATRIX_LAYOUT) {}

void KanoPixelKit::begin(uint8_t brightness, uint16_t maxMilliamps) {
  FastLED.addLeds<WS2812, KPK_LED_PIN, KPK_COLOR_ORDER>(leds, KPK_NUM_LEDS);
  if (maxMilliamps) FastLED.setMaxPowerInVoltsAndMilliamps(5, maxMilliamps);
  FastLED.setBrightness(brightness);
  FastLED.clear(true);

  matrix.setTextWrap(false);
  matrix.setTextSize(1);
  matrix.setTextColor(1);   // nonzero; real color comes from pass-through ink

  // GPIO34/35 are input-only and have no internal pull-ups (external ones assumed).
  for (uint8_t i = 0; i < KPK_INPUT_COUNT; i++) {
    pinMode(INPUT_PINS[i], INPUT_PINS[i] >= 34 ? INPUT : INPUT_PULLUP);
  }

#if KPK_ARDUINO_V3
  ledcAttach(KPK_BUZZER_PIN, 2000, 8);
#else
  ledcSetup(KPK_BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(KPK_BUZZER_PIN, KPK_BUZZER_CHANNEL);
#endif
  buzzerOff();
}

// ---- LEDs ------------------------------------------------------------------
void KanoPixelKit::setPixel(int16_t x, int16_t y, CRGB color) {
  if (x < 0 || x >= KPK_WIDTH || y < 0 || y >= KPK_HEIGHT) return;
  leds[indexFromCoordinate(x, y)] = color;
}

CRGB KanoPixelKit::hsvToRgb(float hue, float sat, float val) {
  hue = fmodf(hue, 360.0f);
  if (hue < 0) hue += 360.0f;
  sat = constrain(sat, 0.0f, 1.0f);
  val = constrain(val, 0.0f, 1.0f);
  CRGB out = CHSV((uint8_t)(hue / 360.0f * 255.0f),
                  (uint8_t)(sat * 255.0f), (uint8_t)(val * 255.0f));
  return out;
}

void KanoPixelKit::setPixelHSV(int16_t x, int16_t y, float hue, float sat, float val) {
  setPixel(x, y, hsvToRgb(hue, sat, val));
}

void KanoPixelKit::setBackground(CRGB color) { fill_solid(leds, KPK_NUM_LEDS, color); }
void KanoPixelKit::clear() { fill_solid(leds, KPK_NUM_LEDS, CRGB::Black); }
void KanoPixelKit::setBrightness(uint8_t b) { FastLED.setBrightness(b); }
void KanoPixelKit::setBrightnessFraction(float f) {
  FastLED.setBrightness((uint8_t)(constrain(f, 0.0f, 1.0f) * 255.0f));
}
void KanoPixelKit::render() { FastLED.show(); }

// ---- Shapes / text ---------------------------------------------------------
// FastLED_NeoMatrix normally takes RGB565. Pass-through mode draws every pixel in
// one full 24-bit color instead, so the color argument passed to GFX is just "1".
void KanoPixelKit::_ink(CRGB c) { matrix.setPassThruColor(_pack(c)); }
void KanoPixelKit::_endInk()    { matrix.setPassThruColor(); }

void KanoPixelKit::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, CRGB c) {
  _ink(c); matrix.fillRect(x, y, w, h, 1); _endInk();
}
void KanoPixelKit::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, CRGB c) {
  _ink(c); matrix.drawRect(x, y, w, h, 1); _endInk();
}
void KanoPixelKit::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, CRGB c) {
  _ink(c); matrix.drawLine(x0, y0, x1, y1, 1); _endInk();
}
void KanoPixelKit::drawCircle(int16_t cx, int16_t cy, int16_t r, CRGB c) {
  _ink(c); matrix.drawCircle(cx, cy, r, 1); _endInk();
}
void KanoPixelKit::fillCircle(int16_t cx, int16_t cy, int16_t r, CRGB c) {
  _ink(c); matrix.fillCircle(cx, cy, r, 1); _endInk();
}

void KanoPixelKit::drawText(int16_t x, int16_t y, const char* text, CRGB c) {
  _ink(c);
  matrix.setCursor(x, y);
  matrix.print(text);
  _endInk();
}

void KanoPixelKit::scroll(const char* text, CRGB color, CRGB background, uint16_t intervalMs) {
  int16_t x1, y1;
  uint16_t w, h;
  matrix.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  for (int16_t x = KPK_WIDTH; x >= -(int16_t)w; x--) {
    setBackground(background);
    drawText(x, 0, text, color);
    render();
    update();
    delay(intervalMs);
  }
}

// ---- Controls --------------------------------------------------------------
void KanoPixelKit::update() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < KPK_INPUT_COUNT; i++) {
    bool down = (digitalRead(INPUT_PINS[i]) == LOW);   // active low
    if (down != _down[i] && (now - _lastChange[i]) >= debounceMs) {
      _down[i] = down;
      _lastChange[i] = now;
      if (down) {
        _pressed[i] = true;
        if (_cb[i]) _cb[i]();
      }
    }
  }
  if (_onDial) {
    uint16_t v = dial();
    if (abs((int)v - (int)_dialLast) >= analogChangeThreshold) { _dialLast = v; _onDial(v); }
  }
  if (_onMic) {
    uint16_t v = microphone();
    if (abs((int)v - (int)_micLast) >= analogChangeThreshold) { _micLast = v; _onMic(v); }
  }
}

bool KanoPixelKit::wasPressed(KPKInput input) {
  bool p = _pressed[input];
  _pressed[input] = false;
  return p;
}

// ---- Buzzer ----------------------------------------------------------------
void KanoPixelKit::buzzerOn(uint16_t f) {
#if KPK_ARDUINO_V3
  ledcWriteTone(KPK_BUZZER_PIN, f);
#else
  ledcWriteTone(KPK_BUZZER_CHANNEL, f);
#endif
}

void KanoPixelKit::buzzerOff() {
#if KPK_ARDUINO_V3
  ledcWriteTone(KPK_BUZZER_PIN, 0);
#else
  ledcWriteTone(KPK_BUZZER_CHANNEL, 0);
#endif
}

void KanoPixelKit::beep(uint16_t frequency, uint16_t durationMs) {
  buzzerOn(frequency);
  delay(durationMs);
  buzzerOff();
}

// ---- Utility ---------------------------------------------------------------
void KanoPixelKit::rebootToDownloadMode() {
#if defined(RTC_CNTL_OPTION1_REG) && defined(RTC_CNTL_FORCE_DOWNLOAD_BOOT)
  REG_WRITE(RTC_CNTL_OPTION1_REG, RTC_CNTL_FORCE_DOWNLOAD_BOOT);
#endif
  esp_restart();
}
