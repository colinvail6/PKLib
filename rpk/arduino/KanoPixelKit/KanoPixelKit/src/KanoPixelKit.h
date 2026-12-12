#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include <FastLED_NeoMatrix.h>

// ---------------------------------------------------------------------------
// Hardware constants (GPIO numbers; the CircuitPython "D" names are GPIO numbers,
// board.VP = GPIO36, board.VN = GPIO39). Override with build flags if needed.
// ---------------------------------------------------------------------------
#define KPK_WIDTH     16
#define KPK_HEIGHT    8
#define KPK_NUM_LEDS  (KPK_WIDTH * KPK_HEIGHT)

#ifndef KPK_LED_PIN
#define KPK_LED_PIN         4
#endif
#ifndef KPK_COLOR_ORDER
#define KPK_COLOR_ORDER     GRB   // CircuitPython neopixel default; verify on hardware
#endif
#ifndef KPK_DIAL_PIN
#define KPK_DIAL_PIN        36
#endif
#ifndef KPK_MIC_PIN
#define KPK_MIC_PIN         39
#endif
#ifndef KPK_JOY_UP_PIN
#define KPK_JOY_UP_PIN      35
#endif
#ifndef KPK_JOY_DOWN_PIN
#define KPK_JOY_DOWN_PIN    34
#endif
#ifndef KPK_JOY_LEFT_PIN
#define KPK_JOY_LEFT_PIN    26
#endif
#ifndef KPK_JOY_RIGHT_PIN
#define KPK_JOY_RIGHT_PIN   25
#endif
#ifndef KPK_JOY_CLICK_PIN
#define KPK_JOY_CLICK_PIN   27
#endif
#ifndef KPK_BTN_A_PIN
#define KPK_BTN_A_PIN       23
#endif
#ifndef KPK_BTN_B_PIN
#define KPK_BTN_B_PIN       18
#endif
#ifndef KPK_BTN_RESET_PIN
#define KPK_BTN_RESET_PIN   5
#endif
#ifndef KPK_BUZZER_PIN
#define KPK_BUZZER_PIN      22
#endif

// Pixel 0 = top-left, pixel 127 = bottom-right, rows left to right, NOT serpentine.
#define KPK_MATRIX_LAYOUT (NEO_MATRIX_TOP + NEO_MATRIX_LEFT + \
                           NEO_MATRIX_ROWS + NEO_MATRIX_PROGRESSIVE)

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
#define KPK_ARDUINO_V3 1
#else
#define KPK_ARDUINO_V3 0
#endif

enum KPKInput : uint8_t {
  KPK_JOY_UP, KPK_JOY_DOWN, KPK_JOY_LEFT, KPK_JOY_RIGHT, KPK_JOY_CLICK,
  KPK_BTN_A, KPK_BTN_B, KPK_BTN_RESET,
  KPK_INPUT_COUNT
};

typedef void (*KPKCallback)();
typedef void (*KPKAnalogCallback)(uint16_t value);

class KanoPixelKit {
 public:
  KanoPixelKit();

  // brightness 0-255 (13 is about the 0.05 default of the CircuitPython library).
  // maxMilliamps caps total LED current via FastLED (0 = no limit).
  void begin(uint8_t brightness = 13, uint16_t maxMilliamps = 500);

  // ---- LEDs -------------------------------------------------------------
  static uint16_t indexFromCoordinate(int16_t x, int16_t y) { return y * KPK_WIDTH + x; }
  void setPixel(int16_t x, int16_t y, CRGB color);
  // hue 0-360 degrees, saturation 0.0-1.0, value 0.0-1.0
  void setPixelHSV(int16_t x, int16_t y, float hue, float sat, float val);
  static CRGB hsvToRgb(float hue, float sat, float val);
  void setBackground(CRGB color);
  void clear();
  void setBrightness(uint8_t brightness);        // 0-255
  void setBrightnessFraction(float brightness);  // 0.0-1.0
  void render();                                 // push the buffer to the LEDs
  void show() { render(); }

  // ---- Shapes (Adafruit_GFX under the hood, full 24-bit color) ----------
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, CRGB color);
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, CRGB color);
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, CRGB color);
  void drawCircle(int16_t cx, int16_t cy, int16_t r, CRGB color);
  void fillCircle(int16_t cx, int16_t cy, int16_t r, CRGB color);

  // ---- Text (Adafruit_GFX built-in 5x7 font) -----------------------------
  void drawText(int16_t x, int16_t y, const char* text, CRGB color = CRGB::White);
  // Blocking right-to-left scroll. Polls inputs while scrolling.
  void scroll(const char* text, CRGB color = CRGB::White,
              CRGB background = CRGB::Black, uint16_t intervalMs = 100);

  // ---- Controls ---------------------------------------------------------
  // Call update() often (every loop). Handles debounce, press detection, callbacks.
  void update();
  bool isDown(KPKInput input) const { return _down[input]; }
  bool wasPressed(KPKInput input);               // true once per press
  void onPress(KPKInput input, KPKCallback cb) { _cb[input] = cb; }

  uint16_t dial()       { return analogRead(KPK_DIAL_PIN); }   // 0-4095
  uint16_t microphone() { return analogRead(KPK_MIC_PIN); }    // 0-4095
  float dialFraction()  { return dial() / 4095.0f; }
  void onDial(KPKAnalogCallback cb)       { _onDial = cb; _dialLast = dial(); }
  void onMicrophone(KPKAnalogCallback cb) { _onMic = cb;  _micLast = microphone(); }

  uint8_t  debounceMs = 10;
  uint16_t analogChangeThreshold = 16;  // min ADC change before onDial/onMicrophone fire

  // ---- Buzzer -----------------------------------------------------------
  void beep(uint16_t frequency, uint16_t durationMs);  // blocking
  void buzzerOn(uint16_t frequency);
  void buzzerOff();

  // ---- Utility ----------------------------------------------------------
  // Restart into the ROM serial bootloader (untested; see README).
  void rebootToDownloadMode();

  CRGB leds[KPK_NUM_LEDS];       // raw buffer, strip order = row-major from top-left
  FastLED_NeoMatrix matrix;      // Adafruit_GFX surface over the same buffer

 private:
  void _ink(CRGB c);
  void _endInk();
  static uint32_t _pack(CRGB c) {
    return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
  }

  bool _down[KPK_INPUT_COUNT]    = {};
  bool _pressed[KPK_INPUT_COUNT] = {};
  uint32_t _lastChange[KPK_INPUT_COUNT] = {};
  KPKCallback _cb[KPK_INPUT_COUNT] = {};
  KPKAnalogCallback _onDial = nullptr;
  KPKAnalogCallback _onMic  = nullptr;
  uint16_t _dialLast = 0;
  uint16_t _micLast  = 0;
};
