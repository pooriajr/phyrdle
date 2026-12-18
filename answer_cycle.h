#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include "src/wordset/WordSet.h"

// Bytes 0..3 belong to rng_seed.h. One bit per target, indexed in the
// same alphabetical order as WordSet::answerAt. No RAM copy is required.
namespace AnswerCycle {
constexpr int LIST_ID = 4;      // uint32_t
constexpr int LAST_INDEX = 8;   // uint16_t, only written at cycle end
constexpr int USED_VALUE = 10;  // 0x00 or 0xff
constexpr int BITS = 11;
constexpr uint16_t COUNT = WORDSET_ANSWER_COUNT;
constexpr uint16_t BYTES = (COUNT + 7) / 8;
static_assert(COUNT > 0, "At least one target is required");
static_assert(BITS + BYTES <= E2END + 1, "Target history exceeds EEPROM");

inline uint16_t draw() {
  uint32_t id;
  EEPROM.get(LIST_ID, id);
  const uint32_t expected = WORDSET_TARGET_ID;
  if (id != expected) {
    // Erased EEPROM is already all ones. Commit the new list ID last.
    for (uint16_t i = 0; i < BYTES; ++i) EEPROM.update(BITS + i, 0xff);
    EEPROM.update(USED_VALUE, 0);
    EEPROM.put(LAST_INDEX, uint16_t(0xffff));
    EEPROM.put(LIST_ID, expected);
  }

  uint8_t used = EEPROM.read(USED_VALUE);
  uint16_t left = 0;
  for (uint16_t i = 0; i < BYTES; ++i) {
    uint8_t available = EEPROM.read(BITS + i) ^ used;
    if (i == BYTES - 1 && COUNT % 8) available &= (1u << (COUNT % 8)) - 1;
    while (available) {
      available &= available - 1;
      ++left;
    }
  }
  if (!left) {
    // All target bits now match 'used'. Flip their meaning instead of
    // clearing the whole bitmap or rewriting every EEPROM cell at once.
    used ^= 0xff;
    EEPROM.update(USED_VALUE, used);
    left = COUNT;
  }

  uint16_t skip;
  uint16_t last;
  EEPROM.get(LAST_INDEX, last);
  if (id == 0xffffffffUL && WORDSET_OPENING_INDEX < COUNT) {
    // On erased EEPROM every target is available. Mark HEART like any draw.
    skip = WORDSET_OPENING_INDEX;
  } else if (left == COUNT && COUNT > 1 && last < COUNT) {
    // Don't instantly win again if the last winning tiles are still in place.
    skip = random(COUNT - 1);
    if (skip >= last) ++skip;
  } else {
    skip = random(left);
  }

  // Choose the skip-th available target. Even the final draw is bounded.
  for (uint16_t i = 0; i < BYTES; ++i) {
    const uint8_t bits = EEPROM.read(BITS + i);
    const uint8_t available = bits ^ used;
    for (uint8_t b = 0; b < 8; ++b) {
      const uint8_t mask = 1u << b;
      if (!(available & mask)) continue;
      if (skip) {
        --skip;
        continue;
      }
      const uint16_t index = i * 8 + b;
      if (left == 1) EEPROM.put(LAST_INDEX, index);
      EEPROM.update(BITS + i, bits ^ mask);
      return index;
    }
  }
  return COUNT; // Unreachable for a consistent bitmap.
}
} // namespace AnswerCycle
