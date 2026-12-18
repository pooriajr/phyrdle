#pragma once

#include <stdio.h>

// The sketch supplies the same slots, LED configuration and inter-scan delay
// in both modes. Keep pre-debounce calibration data separate from game events.
constexpr uint8_t DIAG_WINDOW = 16;

struct SlotDiagnostic {
  uint16_t samples[DIAG_WINDOW] = {};
  uint8_t next = 0, count = 0;
  uint16_t low = 1023, high = 0;
  uint8_t changes = 0;
  char accepted = 0;
  bool alert = false;
  uint32_t alertAt = 0;
  bool seenChange = false;

  void observe(const Slot &slot) {
    const uint16_t value = slot.signalValue;
    low = min(low, value);
    high = max(high, value);
    const uint32_t now = millis();
    if (alert && uint32_t(now - alertAt) >= 1000) alert = false;
    if (accepted != slot.letter) {
      // Direct swaps or rapid toggles matter even if the original letter
      // returns before the next LED refresh or serial report.
      if ((accepted && slot.letter) || (seenChange && count < DIAG_WINDOW)) {
        alert = true;
        alertAt = now;
      }
      seenChange = true;
      accepted = slot.letter;
      ++changes;
      next = count = 0;
    }
    samples[next] = value;
    next = (next + 1) % DIAG_WINDOW;
    if (count < DIAG_WINDOW) ++count;
  }

  CRGB color() const {
    if (alert || accepted == '?') return CRGB::Red;
    if (count < DIAG_WINDOW) return CRGB::Blue;
    uint16_t lo = 1023, hi = 0;
    for (uint16_t value : samples) {
      lo = min(lo, value);
      hi = max(hi, value);
    }
    // Noise rejected by the game warrants a warning, not a false change.
    if (identify(lo) != accepted || identify(hi) != accepted) return CRGB::Yellow;
    if (!accepted) {
      const uint8_t white = LightFeedback::NEUTRAL_WHITE;
      return CRGB(white, white, white);
    }
    return diagnosticStatus(lo, hi) == 'G' ? CRGB::Green : CRGB::Yellow;
  }

  // Calibration measures the full envelope, even if debounce masks a crossing.
  static char diagnosticStatus(uint16_t lo, uint16_t hi) {
    const int8_t range = letterRange(lo);
    if (range == -2 || letterRange(hi) != range) return 'R';
    if (range == -1) return 'E';
    const uint16_t lower = pgm_read_word(&LETTER_ADC_RANGES[range].minimum);
    const uint16_t upper = pgm_read_word(&LETTER_ADC_RANGES[range].maximum);
    const uint16_t clearance = min(lo - lower, upper - hi);
    return upper > lower && clearance * 4 >= upper - lower ? 'G' : 'Y';
  }
};

SlotDiagnostic diagnostics[SLOT_COUNT];
// Holding one tile still requests a single, nonblocking letter readout.
// Blue positions encode its alphabet number (1, 2, 4, 8, 16 left to right).
inline void showHeldLetter() {
  static int8_t held = -1;
  static uint32_t since = 0;
  int8_t occupied = -1;
  for (int i = 0; i < SLOT_COUNT; ++i) {
    const SlotDiagnostic &d = diagnostics[i];
    if (d.alert || d.count < DIAG_WINDOW || d.accepted == '?' ||
        (d.accepted && occupied != -1)) {
      held = -1;
      return;
    }
    if (d.accepted) occupied = i;
  }
  if (held != occupied) {
    held = occupied;
    since = millis();
  }
  const uint32_t elapsed = millis() - since;
  if (held < 0 || elapsed < 2000 || elapsed >= 3500) return;
  const uint8_t number = diagnostics[held].accepted - 'A' + 1;
  for (int i = 0; i < SLOT_COUNT; ++i)
    leds[i] = (number & (1u << i)) ? CRGB::Blue : CRGB::Black;
}

inline void scanDiagnostic() {
  for (Slot &slot : slots) slot.readLetter();
  for (int i = 0; i < SLOT_COUNT; ++i) {
    diagnostics[i].observe(slots[i]);
    leds[i] = diagnostics[i].color();
  }
  showHeldLetter();
  showIfChanged();
}

// Only setup calls this. Allow a few extra scans for contact noise at boot.
// The normal game resets the slots before its first scan.
inline bool debugAtPowerOn() {
  const char key[] = "DEBUG";
  static_assert(sizeof(key) == SLOT_COUNT + 1, "Boot key must fill the board");
  for (uint8_t scan = 0; scan < DIAG_WINDOW; ++scan) {
    bool match = true;
    for (int i = 0; i < SLOT_COUNT; ++i) {
      slots[i].readLetter();
      if (slots[i].letter != key[i]) match = false;
    }
    if (match) return true;
    if (scan == 4 && !slots[0].letter && slots[0].signalValue <= EMPTY_SLOT_MAX_ADC) return false;
    delay(CHECK_INTERVAL);
  }
  return false;
}

#if defined(PHYRDLE_RESISTOR_DIAGNOSTIC) && PHYRDLE_RESISTOR_DIAGNOSTIC
char diagTx[224];
uint8_t diagTxLength = 0, diagTxPosition = 0;
unsigned long diagLastLog = 0;

void diagnosticSerialDrain() {
  const int available = Serial.availableForWrite();
  const int remaining = diagTxLength - diagTxPosition;
  const int count = min(available, remaining);
  if (count > 0) {
    Serial.write((const uint8_t *)diagTx + diagTxPosition, count);
    diagTxPosition += count;
  }
}

void diagnosticLog() {
  char game[SLOT_COUNT + 1] = {};
  int length = 0;
  for (int i = 0; i < SLOT_COUNT; ++i) {
    SlotDiagnostic &d = diagnostics[i];
    const uint16_t value = slots[i].signalValue;
    const char letter = identify(value);
    game[i] = d.accepted ? d.accepted : '-';
    length += snprintf_P(diagTx + length, sizeof(diagTx) - length,
        PSTR("%sslot%d=%u(%c,%c,%u,%u)"), i ? " | " : "", i+1, value,
        letter ? letter : '-', d.diagnosticStatus(d.low, d.high), d.low, d.high);
    d.low = 1023;
    d.high = 0;
  }
  length += snprintf_P(diagTx + length, sizeof(diagTx) - length,
                       PSTR(" game=%s changes="), game);
  for (int i = 0; i < SLOT_COUNT; ++i) {
    length += snprintf_P(diagTx + length, sizeof(diagTx) - length,
                         PSTR("%s%d"), i ? "," : "", diagnostics[i].changes);
    diagnostics[i].changes = 0;
  }
  length += snprintf_P(diagTx + length, sizeof(diagTx) - length, PSTR(" filter=mean8\n"));
  diagTxLength = min((int)sizeof(diagTx) - 1, length);
  diagTxPosition = 0;
}

void setup() {
  setupLighting();
  fill_solid(leds, NUM_LEDS, CRGB::Blue);
  showIfChanged();
  analogReference(DEFAULT);
  Serial.begin(9600);
  Serial.print(F("Resistor diagnostic: "));
  Serial.println(HARDWARE_PROFILE_NAME);
}

void loop() {
  scanDiagnostic();
  diagnosticSerialDrain();
  const unsigned long now = millis();
  if (now - diagLastLog >= 1000 && diagTxPosition == diagTxLength) {
    diagLastLog = now;
    diagnosticLog();
  }
  delay(CHECK_INTERVAL);
}
#endif
