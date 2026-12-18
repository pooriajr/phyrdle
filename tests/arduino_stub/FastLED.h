#pragma once
#include <algorithm>
#include <stdint.h>
#include <cstring>
using std::min;
using std::max;

// Record transmissions without simulating the strip's electrical timing.
struct CRGB {
  uint8_t r, g, b;
  CRGB(uint8_t r=0, uint8_t g=0, uint8_t b=0) : r(r), g(g), b(b) {}
  static const CRGB Red, Green, Blue, Black, Yellow, DarkOrange;
};
inline const CRGB CRGB::Red(255,0,0), CRGB::Green(0,128,0), CRGB::Blue(0,0,255),
                  CRGB::Black(0,0,0), CRGB::Yellow(255,255,0), CRGB::DarkOrange(255,140,0);
enum { WS2812B, GRB, TypicalLEDStrip };
struct Strip {
  int shows = 0;
  uint8_t brightness = 0;
  CRGB *pixels = nullptr;
  int count = 0;
  template<int, int, int> Strip &addLeds(CRGB *data, int n) {
    pixels = data;
    count = n;
    return *this;
  }
  void setCorrection(int) {}
  void clear() { std::fill_n(pixels, count, CRGB::Black); }
  void setBrightness(uint8_t value) { brightness = value; }
  uint8_t getBrightness() const { return brightness; }
  void show() { ++shows; }
};
inline Strip FastLED;
inline void fill_solid(CRGB *p, int n, CRGB color) { std::fill_n(p,n,color); }
inline void fill_rainbow(CRGB *p, int n, uint8_t hue, int step) {
  for (int i=0; i<n; ++i) p[i] = CRGB(hue+i*step,255,0);
}
