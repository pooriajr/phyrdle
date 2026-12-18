#pragma once
#include <array>
#include <cstring>
#include <cstdint>
#include <cassert>

#define E2END 1023
struct FakeEEPROM {
  std::array<uint8_t, E2END + 1> bytes;
  unsigned writes = 0;
  FakeEEPROM() { bytes.fill(0xff); }
  uint8_t read(int address) const { return bytes.at(address); }
  void update(int address, uint8_t value) {
    if (read(address) != value) {
      bytes.at(address) = value;
      ++writes;
    }
  }
  template<class T> void get(int address, T &value) const {
    assert(address + sizeof(T) <= bytes.size());
    std::memcpy(&value, &bytes[address], sizeof(T));
  }
  template<class T> void put(int address, const T &value) {
    const auto *data = reinterpret_cast<const uint8_t *>(&value);
    for (size_t i = 0; i < sizeof(T); ++i) update(address + i, data[i]);
  }
};
inline FakeEEPROM EEPROM;
