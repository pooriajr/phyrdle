#pragma once
// Host substitutes for Arduino hardware and strings. Real AVR compilation is
// checked separately with arduino-cli and the installed Arduino core.
#include <cstdlib>
#include <string>

class String {
 public:
  String(const char *value) : value_(value) {}
  unsigned int length() const { return value_.size(); }
  char operator[](unsigned int index) const { return value_[index]; }
  const char *c_str() const { return value_.c_str(); }
 private:
  std::string value_;
};

inline long random(long upper) { return std::rand() % upper; }

#include <stdint.h>
inline int inputs[5] = {};
inline uint32_t nowMs = 0;
inline int analogRead(int pin) { return inputs[pin]; }
inline uint32_t millis() { return nowMs; }
