#pragma once

#include "dictionary.h"
#include "slot.h"

// Return true only for a newly completed or edited guess. Unchanged scans
// preserve the last score in the slots while the LEDs continue animating.
inline bool scanGuess(Slot (&slots)[WORD_LENGTH]) {
  bool changed = false;
  bool complete = true;
  for (Slot &slot : slots) {
    if (slot.readLetter()) changed = true;
    if (!slot.letter) complete = false;
  }
  if (!changed) return false;
  if (!complete) {
    for (Slot &slot : slots) slot.state = slot.letter ? FULL : EMPTY;
  }
  return complete;
}

// Rescan every tile so a word left in place counts once in the new round.
inline void resetGuess(Slot (&slots)[WORD_LENGTH]) {
  for (Slot &slot : slots) slot.reset();
}

// The physical set has one tile per letter. A match anywhere else is orange.
inline bool scoreGuess(Slot (&slots)[WORD_LENGTH], const char (&target)[WORD_LENGTH + 1], bool valid) {
  if (valid) AnswerCycle::markPlayed();
  bool won = valid;
  for (int i = 0; i < WORD_LENGTH; ++i) {
    Slot &slot = slots[i];
    if (!valid) {
      slot.state = INVALID;
    } else if (slot.letter == target[i]) {
      slot.state = CORRECT;
    } else {
      won = false;
      slot.state = ABSENT;
      for (int j = 0; j < WORD_LENGTH; ++j) {
        if (slot.letter == target[j]) {
          slot.state = MISPLACED;
          break;
        }
      }
    }
  }
  if (won) {
    for (Slot &slot : slots) slot.state = WIN;
  }
  return won;
}
