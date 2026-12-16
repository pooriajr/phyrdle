#ifndef STABLE_LETTER_H
#define STABLE_LETTER_H
#include <stdint.h>

// Filter after decoding so both occupancy and letter changes are debounced.
// Zero represents an empty slot.
class StableLetter {
  static const uint8_t REQUIRED = 5;
  char accepted = 0;
  char candidate = 0;
  uint8_t count = 0;

public:
  char update(char reading) {
    if (reading != candidate) {
      candidate = reading;
      count = 0;
    }
    if (count < REQUIRED && ++count == REQUIRED) accepted = candidate;
    return accepted;
  }
};
#endif
