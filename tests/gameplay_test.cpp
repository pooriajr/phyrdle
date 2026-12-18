#define PHYRDLE_PROFILE_FILE profiles/eco_10k_mean8_calibrated.h
#include "../gameplay.h"
#include "../lighting.h"
#include <cassert>

int main() {
  Slot slots[] = {Slot(0), Slot(1), Slot(2), Slot(3), Slot(4)};
  Dictionary dictionary;
  const auto first = AnswerCycle::draw();
  assert(!scoreGuess(slots, "HEART", false));
  assert(AnswerCycle::draw() == first);
  setupLighting();
  auto render = [&]() { updateSlotLEDs(slots, WORD_LENGTH); };
  auto scan = [&]() {
    nowMs += 7;
    return scanGuess(slots);
  };
  render();
  render();
  assert(FastLED.shows == 1);
  assert(identify(8) == 0 && identify(9) == 'A');

  // CRANE against REACT has misplaced, correct and absent letters.
  const int crane[] = {70, 741, 17, 565, 171};
  std::copy_n(crane, WORD_LENGTH, inputs);
  for (int i=0; i<4; ++i) assert(!scan());
  assert(scan());
  assert(!scoreGuess(slots, "REACT", dictionary.isValid("CRANE")));
  render();
  for (int i=0; i<100; ++i) {
    assert(!scan());
    render();
  }
  assert(slots[0].state == MISPLACED && slots[2].state == CORRECT);
  assert(slots[3].state == ABSENT && leds[2].g == CRGB::Green.g);
  int sent = FastLED.shows;
  assert(sent > 1);
  render();
  assert(FastLED.shows == sent);

  // Remove A and check that every cached score is discarded.
  inputs[2] = 0;
  for (int i=0; i<5; ++i) assert(!scan());
  render();
  for (auto &slot : slots) assert(slot.state == (slot.letter ? FULL : EMPTY));

  inputs[2] = 1018; // CRZNE
  for (int i=0; i<4; ++i) assert(!scan());
  assert(scan());
  assert(!scoreGuess(slots, "REACT", dictionary.isValid("CRZNE")));
  render();
  sent = FastLED.shows;
  nowMs += 100;
  render();
  assert(slots[0].state == INVALID && FastLED.shows == sent+1);
  nowMs += 1000;
  render();
  sent = FastLED.shows;
  nowMs += 200;
  render();
  assert(FastLED.shows == sent);

  // Replace Z directly, then keep the winning tiles through a reset.
  inputs[2] = 17;
  int changes = 0;
  for (int i=0; i<20; ++i) {
    if (scan()) {
      ++changes;
      assert(slots[2].letter == 'A');
      assert(scoreGuess(slots, "CRANE", true));
    }
  }
  assert(changes == 1);
  lastRainbowFrameAt = nowMs;
  updateRainbowAnimation(nowMs, nowMs);
  sent = FastLED.shows;
  updateRainbowAnimation(nowMs+5, nowMs);
  assert(FastLED.shows == sent);
  updateRainbowAnimation(nowMs+100, nowMs);
  assert(FastLED.shows == sent+1);
  FastLED.setBrightness(NORMAL_BRIGHTNESS);
  showIfChanged();
  assert(FastLED.shows == sent+2);

  resetGuess(slots);
  const auto next = AnswerCycle::draw();
  assert(AnswerCycle::COUNT == 1 || next != first);
  for (int i=0; i<4; ++i) assert(!scan());
  assert(AnswerCycle::draw() == next);
  assert(scan());
  assert(!scoreGuess(slots, "REACT", true));
  assert(slots[0].state == MISPLACED);
  for (int i=0; i<20; ++i) assert(!scan());
  const auto afterRestart = AnswerCycle::draw();
  assert(AnswerCycle::COUNT == 1 || afterRestart != next);
}
