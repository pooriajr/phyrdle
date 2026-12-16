#include "../stable_letter.h"
#include "../adc_average.h"
#include "../light_feedback.h"
#include <cassert>

int main() {
  AdcAverage adc;
  StableLetter slot;
  LightFeedback lights;
  uint32_t now = 0;
  auto scan = [&](uint16_t raw, char expected) {
    now += 7;
    auto value = adc.update(raw, now, 8);
    char letters[] = {'S','T','R','E', slot.update(value <= 8 ? 0 : value <= 31 ? 'A' : 'B')};
    assert(letters[4] == expected);
    lights.update(letters, expected == 'A', now, expected == 'B');
  };
  for (int i=0; i<20; ++i) {
    scan(0, 0);
    for (int j=0; j<4; ++j) scan(12, 0);
  }
  for (int i=0; i<4; ++i) scan(8, 0);
  for (int i=0; i<4; ++i) scan(17, 0);
  for (int i=0; i<100; ++i) scan(17, 'A');
  for (int i=0; i<20; ++i) {
    for (int j=0; j<4; ++j) scan(7, 'A');
    scan(17, 'A');
    assert(lights.isRevealed(4, now));
  }
  for (int i=0; i<4; ++i) scan(0, 'A');
  scan(0, 0);
  for (int i=0; i<4; ++i) scan(46, 0);
  scan(46, 'B');
}
