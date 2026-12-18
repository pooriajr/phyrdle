#include "../gameplay.h"
#include "../lighting.h"
#include <cassert>
#include <cstdio>

// Run the actual diagnostic loop against the same inputs as a game scan.
#define F(x) x
#define PSTR(x) x
#define snprintf_P std::snprintf
constexpr int DEFAULT = 0, SLOT_COUNT = 5, CHECK_INTERVAL = 5;
Slot slots[] = {Slot(0), Slot(1), Slot(2), Slot(3), Slot(4)};
Slot game[] = {Slot(0), Slot(1), Slot(2), Slot(3), Slot(4)};
void delay(int ms) { nowMs += ms; }
void analogReference(int) {}
struct {
  void begin(int) {}
  void print(const char *) {}
  void println(const char *) {}
  int availableForWrite() { return 8; }
  void write(const uint8_t *, int n) { assert(n <= 8); }
} Serial;

#define PHYRDLE_RESISTOR_DIAGNOSTIC 1
#include "../resistor_diagnostic.h"

static bool same(CRGB a, CRGB b) {
  return a.r == b.r && a.g == b.g && a.b == b.b;
}

static void scan(int count) {
  while (count--) {
    scanGuess(game);
    loop();
    for (int i=0; i<SLOT_COUNT; ++i) {
      assert(game[i].signalValue == slots[i].signalValue);
      assert(game[i].letter == diagnostics[i].accepted);
    }
  }
}

int main() {
  assert(!debugAtPowerOn());
  for (int i=0; i<5; ++i) {
    for (auto row : LETTER_ADC_RANGES) {
      if (row.letter == "DEBUG"[i]) inputs[i] = (row.minimum + row.maximum) / 2;
    }
  }
  for (Slot &slot : slots) slot.reset();
  assert(debugAtPowerOn());
  for (int i=0; i<4; ++i) assert(!scanGuess(game));
  assert(scanGuess(game));
  assert(scoreGuess(game, "DEBUG", true));
  for (Slot &slot : game) slot.reset();
  inputs[4] = 0;
  for (Slot &slot : slots) slot.reset();
  assert(!debugAtPowerOn());
  for (Slot &slot : slots) slot.reset();
  for (int &value : inputs) value = 0;
  setup();
  scan(16);
  assert(!diagnostics[0].accepted);
  const auto &first = LETTER_ADC_RANGES[0];
  const int tile = (first.minimum + first.maximum) / 2;
  inputs[0] = tile;
  scan(4);
  assert(!diagnostics[0].accepted && same(leds[0], CRGB::Yellow));
  scan(1);
  assert(diagnostics[0].accepted == first.letter);
  scan(16);
  assert(same(leds[0], CRGB::Green));
  inputs[0] = EMPTY_SLOT_MAX_ADC;
  scan(4);
  assert(diagnostics[0].accepted == first.letter);
  assert(same(leds[0], CRGB::Yellow));
  diagnosticLog();
  std::string log(diagTx, diagTxLength);
  assert(log.find("(-,R,") != std::string::npos);
  assert(log.find(std::string("game=") + first.letter + "---- changes=1,0,0,0,0 filter=mean8\n") != std::string::npos);

  // A fifth empty scan drops the tile. Its quick return must stay visible.
  scan(1);
  assert(!diagnostics[0].accepted);
  inputs[0] = tile;
  scan(5);
  assert(same(leds[0], CRGB::Red) && diagnostics[0].changes == 2);
  scan(150);
  assert(same(leds[0], CRGB::Red));
  scan(51);
  assert(same(leds[0], CRGB::Green));

  // An empty fifth slot must not complete a guess after a four-scan spike.
  for (int i=0; i<4; ++i) inputs[i] = tile;
  scan(30);
  inputs[4] = tile;
  scan(4);
  assert(!game[4].letter && same(leds[4], CRGB::Yellow));
  scan(1);
  assert(game[4].letter == first.letter);
  inputs[4] = 0;
  scan(5);
  assert(!game[4].letter && same(leds[4], CRGB::Red));

  // The single-tile readout works in any order and leaves normal colors intact.
  for (int &value : inputs) value = 0;
  scan(220);
  for (int i=0; i<26; ++i) {
    auto row = LETTER_ADC_RANGES[i];
    inputs[i%5] = (row.minimum + row.maximum) / 2;
    scan(430);
    int number = 0;
    constexpr int weights[] = {1, 2, 4, 8, 16};
    for (int slot=0; slot<SLOT_COUNT; ++slot)
      if (same(leds[slot], CRGB::Blue)) number += weights[slot];
    assert(number == row.letter - 'A' + 1);
    scan(310);
    assert(same(leds[i%5], CRGB::Green));
    inputs[i%5] = 0;
    scan(25);
  }

  // Exercise every ADC value, including gaps and both sides of each boundary.
  for (int adc=0; adc<=1023; ++adc) {
    for (int i=0; i<5; ++i) inputs[i] = (adc + 197*i) % 1024;
    scan(12);
    for (int i=0; i<5; ++i) {
      assert(diagnostics[i].accepted == identify(inputs[i]));
      if (game[i].letter == '?') assert(same(leds[i], CRGB::Red));
    }
  }
  std::puts(HARDWARE_PROFILE_NAME);
}
