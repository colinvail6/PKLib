// Joystick moves a dot, A cycles color, B clears, click beeps, dial sets brightness.
#include <KanoPixelKit.h>

KanoPixelKit kit;
int px = 8, py = 4;
uint8_t hue = 0;

void setup() {
  kit.begin();
}

void loop() {
  kit.update();

  if (kit.wasPressed(KPK_JOY_UP)    && py > 0)              py--;
  if (kit.wasPressed(KPK_JOY_DOWN)  && py < KPK_HEIGHT - 1) py++;
  if (kit.wasPressed(KPK_JOY_LEFT)  && px > 0)              px--;
  if (kit.wasPressed(KPK_JOY_RIGHT) && px < KPK_WIDTH - 1)  px++;
  if (kit.wasPressed(KPK_BTN_A))     hue += 32;
  if (kit.wasPressed(KPK_BTN_B))     kit.clear();
  if (kit.wasPressed(KPK_JOY_CLICK)) kit.beep(880, 80);

  kit.setBrightnessFraction(max(0.02f, kit.dialFraction()));
  kit.setPixel(px, py, CHSV(hue, 255, 255));
  kit.render();
  delay(10);
}
