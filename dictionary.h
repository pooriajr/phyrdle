#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <Arduino.h>
#include "answer_cycle.h"

const int WORD_LENGTH = 5;

class Dictionary {
 public:
  // Targets come from the reviewed, distinct-letter pool. RNG is seeded in setup().
  void randomWord(char (&word)[WORD_LENGTH + 1]) {
    getWordAt(AnswerCycle::draw(), word);
  }

  bool isValid(const String &word) {
    return word.length() == WORD_LENGTH && isValid(word.c_str());
  }

  bool isValid(const char *word) {
    char lower[WORD_LENGTH + 1];
    for (int i = 0; i < WORD_LENGTH; ++i) {
      char letter = word[i];
      if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
      if (letter < 'a' || letter > 'z') return false;
      lower[i] = letter;
    }
    lower[WORD_LENGTH] = '\0';
    return !word[WORD_LENGTH] && WordSet::isValidGuess(lower);
  }

  // Preserve the game's uppercase target-word API.
  void getWordAt(int index, char (&word)[WORD_LENGTH + 1]) {
    if (index < 0 || !WordSet::answerAt(index, word)) {
      word[0] = 0;
      return;
    }
    for (int i = 0; i < WORD_LENGTH; ++i) word[i] += 'A' - 'a';
  }
};

#endif // DICTIONARY_H
