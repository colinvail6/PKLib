#include <KanoPixelKit.h>

KanoPixelKit kit;

void setup() {
  kit.begin();
}

void loop() {
  kit.scroll("Hello Pixel Kit", CRGB::Orange);
}
