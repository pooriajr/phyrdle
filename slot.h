#ifndef SLOT_H
#define SLOT_H

#include <Arduino.h>
#include "adc_average.h"
#include "stable_letter.h"
#include "letter_identify.h"  // Include the letter identification header

// Slot states
enum slotState {
  EMPTY,    // no tile in the slot, show a dim white light
  FULL,     // a tile in this slot but other slots are empty, show a bright white light
  MISPLACED, // the letter is in the word, but not here, orange light
  CORRECT,  // this letter is here, green light
  ABSENT,   // this letter isn't in the word, red light
  WIN,      // win, game over, rainbow
  INVALID   // word doesn't exist in the database, blink red lights 
};

// Slot class
class Slot {
  public: 
    int pin;
    slotState state;
    String letter;
    AdcAverage adcAverage;
    StableLetter stableLetter;
    int rawValue = 0;
    int signalValue; // Store the current analog signal value
    
    // Constructor with default values
    Slot() : pin(0), state(EMPTY), letter(""), signalValue(0) {}
    
    // Constructor with pin
    Slot(int p) : pin(p), state(EMPTY), letter(""), signalValue(0) {}

    void reset() {
      state = EMPTY;
      letter = "";
      signalValue = 0;
      rawValue = 0;
      adcAverage.reset();
      stableLetter = StableLetter();
    }
    
    // Method to read analog signal and identify letter
    void readLetter() {
      // Discard the first conversion after switching ADC inputs.
      (void)analogRead(pin);
      rawValue = analogRead(pin);
      signalValue = adcAverage.update(rawValue, millis(), EMPTY_SLOT_MAX_ADC);
      const String reading = identify(signalValue);
      const char accepted = stableLetter.update(reading.length() ? reading[0] : 0);
      if (accepted) letter = accepted;
      else letter = "";
      state = letter.length() > 0 ? FULL : EMPTY;
    }
};

#endif // SLOT_H
