# KanoPixelKit

Arduino library for the Kano Pixel Kit (ESP32, 16x8 WS2812 matrix), built on
FastLED and FastLED NeoMatrix. API modeled on Kano's CircuitPython `pixelkit.py`.

Requires: FastLED, FastLED NeoMatrix, Adafruit GFX Library. Board: ESP32 (arduino-esp32 2.x or 3.x).

## Layout
Pixel 0 is top-left, pixel 127 is bottom-right, rows run left to right, not serpentine.

## Pins (GPIO)
| Function | GPIO | | Function | GPIO |
|---|---|---|---|---|
| LED data | 4 | | Button A | 23 |
| Dial | 36 | | Button B | 18 |
| Microphone | 39 | | Button "reset" | 5 |
| Joystick up | 35 | | Buzzer | 22 |
| Joystick down | 34 | | Joystick left / right | 26 / 25 |
| Joystick click | 27 | | | |

Every pin and the LED color order can be overridden with build flags, e.g. `-DKPK_LED_PIN=38`.

## Notes
- Inputs are active low. GPIO34/35 have no internal pull-ups; the others use INPUT_PULLUP.
- `dial()` and `microphone()` return 12-bit values (0-4095), not CircuitPython's 16-bit range.
- Hue in `setPixelHSV` is 0-360 degrees; colors differ slightly from CircuitPython's colorwheel.
- `rebootToDownloadMode()` sets the ESP32 force-download bit and restarts. Untested.
