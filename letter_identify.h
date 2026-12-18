#ifndef LETTER_IDENTIFY_H
#define LETTER_IDENTIFY_H

#include <Arduino.h>
#include "hardware_profile.h"

// -1 = empty, -2 = unrecognized, otherwise the first matching profile row.
inline int8_t letterRange(int analogReading) {
  if (analogReading <= EMPTY_SLOT_MAX_ADC) return -1;
  for (uint8_t i = 0; i < LETTER_ADC_RANGE_COUNT; i++) {
    if (analogReading >= pgm_read_word(&LETTER_ADC_RANGES[i].minimum) &&
        analogReading <= pgm_read_word(&LETTER_ADC_RANGES[i].maximum)) return i;
  }
  return -2;
}

inline char identify(int analogReading) {
  const int8_t range = letterRange(analogReading);
  if (range < 0) return range == -1 ? 0 : '?';
  return pgm_read_byte(&LETTER_ADC_RANGES[range].letter);
}

#endif // LETTER_IDENTIFY_H
