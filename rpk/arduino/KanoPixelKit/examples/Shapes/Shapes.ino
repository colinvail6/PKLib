// Draws a few shapes to check orientation: the red pixel should be top-left (pixel 0)
// and the blue pixel bottom-right (pixel 127).
#include <KanoPixelKit.h>

KanoPixelKit kit;

void setup() {
  kit.begin(20);
  kit.clear();

  kit.drawRect(0, 0, KPK_WIDTH, KPK_HEIGHT, CRGB(0, 40, 0));
  kit.drawLine(2, 6, 13, 1, CRGB::Purple);
  kit.fillCircle(8, 4, 2, CRGB::Yellow);
  kit.setPixel(0, 0, CRGB::Red);
  kit.setPixel(KPK_WIDTH - 1, KPK_HEIGHT - 1, CRGB::Blue);
  kit.render();
}

void loop() {}
