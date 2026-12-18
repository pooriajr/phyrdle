#ifndef LIGHTING_H
#define LIGHTING_H

#include <Arduino.h>
#include <FastLED.h>
#include "light_feedback.h"
#include "slot.h"  // Include slot.h to access the slot states

// FastLED setup
#ifndef USE_FOUR_PIN_LED_STRIP
#define USE_FOUR_PIN_LED_STRIP false // fallback value, to change, set in arduino_sketch.ino
#endif

#ifndef THREE_PIN_LED_DATA_PIN
#define THREE_PIN_LED_DATA_PIN 2
#endif

#ifndef FOUR_PIN_LED_DATA_PIN
#define FOUR_PIN_LED_DATA_PIN 11
#endif

#ifndef FOUR_PIN_LED_CLOCK_PIN
#define FOUR_PIN_LED_CLOCK_PIN 13
#endif

#define NUM_LEDS    5     // Number of LEDs in the strip
#define THREE_PIN_LED_TYPE WS2812B
#define FOUR_PIN_LED_TYPE APA102
#define THREE_PIN_COLOR_ORDER GRB
#define FOUR_PIN_COLOR_ORDER BGR

// Define the LED array directly in this file
CRGB leds[NUM_LEDS];

// Empty and occupied slots share a quiet baseline after recognition.
LightFeedback lightFeedback;

// Variables for rainbow animation
uint8_t gHue = 0; // rotating "base color" used by rainbow effect
uint32_t lastRainbowFrameAt = 0;
const uint8_t NORMAL_BRIGHTNESS = 50;
const uint8_t RAINBOW_BRIGHTNESS = 200;
const uint16_t RAINBOW_FRAME_MS = 100;
constexpr uint16_t STARTUP_FADE_MS = 1000;
constexpr uint16_t STARTUP_PEAK_MS = 350;
constexpr uint8_t STARTUP_PEAK_WHITE = 220;
constexpr uint16_t WIN_DURATION_MS = 8000;
constexpr uint16_t WIN_FADE_MS = 1200;
constexpr uint16_t WIN_DARK_MS = 500;
constexpr uint16_t WIN_FADE_END_MS = WIN_DURATION_MS - WIN_DARK_MS;

// Initialize the LED strip
void setupLighting() {
  // Initialize FastLED
#if USE_FOUR_PIN_LED_STRIP
  FastLED.addLeds<FOUR_PIN_LED_TYPE, FOUR_PIN_LED_DATA_PIN, FOUR_PIN_LED_CLOCK_PIN, FOUR_PIN_COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
#else
  FastLED.addLeds<THREE_PIN_LED_TYPE, THREE_PIN_LED_DATA_PIN, THREE_PIN_COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
#endif
  FastLED.setBrightness(NORMAL_BRIGHTNESS);
  // Each mode sends its own first frame immediately after setup.
}

// FastLED applies global brightness when transmitting, so it is part of
// the frame even when the RGB buffer itself has not changed.
void showIfChanged() {
  static CRGB previous[NUM_LEDS];
  static uint8_t brightness;
  static bool sent = false;
  if (sent && brightness == FastLED.getBrightness() &&
      memcmp(previous, leds, sizeof(leds)) == 0) return;
  memcpy(previous, leds, sizeof(leds));
  brightness = FastLED.getBrightness();
  sent = true;
  FastLED.show();
}

// Fade only the idle display. A recognized tile takes priority immediately.
bool updateStartupFade(const Slot (&slots)[NUM_LEDS], uint32_t elapsed) {
  if (elapsed >= STARTUP_FADE_MS) return false;
  for (const Slot &slot : slots) {
    if (slot.letter) return false;
  }
  // Cubic smoothstep in fixed point. Both ramps flatten at the peak.
  const bool rising = elapsed < STARTUP_PEAK_MS;
  const uint32_t t = rising ? elapsed * 256 / STARTUP_PEAK_MS
                            : (STARTUP_FADE_MS - elapsed) * 256 /
                              (STARTUP_FADE_MS - STARTUP_PEAK_MS);
  const uint32_t eased = (t * t * (768 - 2 * t) + 32768) >> 16;
  const uint8_t base = rising ? 0 : LightFeedback::NEUTRAL_WHITE;
  const uint8_t white = base + (((STARTUP_PEAK_WHITE - base) * eased + 128) >> 8);
  fill_solid(leds, NUM_LEDS, CRGB(white, white, white));
  showIfChanged();
  return true;
}

// Forward declaration of helper function
void updateLEDForSlot(int ledIndex, Slot &slot, uint32_t now);

// Update LEDs based on slot states
// Maps each slot directly to the corresponding LED (slot 1 to LED 1, slot 2 to LED 2, etc.)
void updateSlotLEDs(Slot slots[], int slotCount) {
  // Clear all LEDs first
  FastLED.clear();

  const uint32_t now = millis();
  char letters[LightFeedback::SLOT_COUNT] = {};
  bool valid = slotCount == LightFeedback::SLOT_COUNT;
  bool denied = slotCount == LightFeedback::SLOT_COUNT;
  for (int i = 0; i < min(slotCount, int(LightFeedback::SLOT_COUNT)); ++i) {
    letters[i] = slots[i].letter;
    const slotState state = slots[i].state;
    denied = denied && state == INVALID;
    valid = valid && (state == ABSENT || state == MISPLACED ||
                      state == CORRECT);
  }
  lightFeedback.update(letters, valid, now, denied);

  // Update LEDs for each slot
  // Only update if we have enough slots and LEDs
  int maxSlots = min(slotCount, NUM_LEDS);
  
  for (int i = 0; i < maxSlots; i++) {
    updateLEDForSlot(i, slots[i], now);
  }
  
  // Update the LED strip
  showIfChanged();
}

// Helper function to update a single LED based on slot state
void updateLEDForSlot(int ledIndex, Slot &slot, uint32_t now) {
  const uint8_t white = lightFeedback.neutralBrightness(ledIndex, now);
  const bool result = slot.state == ABSENT || slot.state == MISPLACED ||
                      slot.state == CORRECT;
  if (result && !lightFeedback.isRevealed(ledIndex, now)) {
    leds[ledIndex] = CRGB(white, white, white);
    return;
  }
  switch (slot.state) {
    case EMPTY:
    case FULL:
    case WIN: // Winning guesses use the rainbow renderer directly.
      leds[ledIndex] = CRGB(white, white, white);
      break;
    case MISPLACED:
      leds[ledIndex] = CRGB::DarkOrange;
      break;
    case CORRECT:
      leds[ledIndex] = CRGB::Green;
      break;
    case ABSENT:
      leds[ledIndex] = CRGB(LightFeedback::ABSENT_WHITE,
                            LightFeedback::ABSENT_WHITE,
                            LightFeedback::ABSENT_WHITE);
      break;
    case INVALID:
      leds[ledIndex] = CRGB(lightFeedback.deniedBrightness(now), 0, 0);
      break;
    default:
      leds[ledIndex] = CRGB::Black;
      break;
  }
}

// Reveal the animated rainbow from left to right as soon as a win is detected.
void updateRainbowAnimation(uint32_t now, uint32_t winStarted) {
  const uint32_t elapsed = now - winStarted;
  if (elapsed >= WIN_FADE_END_MS) {
    FastLED.clear();
    showIfChanged();
    return;
  }
  const bool fading = elapsed >= WIN_FADE_END_MS - WIN_FADE_MS;
  // Hold the last hue during the fade to avoid visible color steps.
  if (!fading && uint32_t(now - lastRainbowFrameAt) >= RAINBOW_FRAME_MS) {
    gHue += 10;
    lastRainbowFrameAt = now;
  }
  uint8_t brightness = RAINBOW_BRIGHTNESS;
  if (fading) {
    const uint32_t remaining = WIN_FADE_END_MS - elapsed;
    // Ease down to the dimmest nonzero level before the dark interval.
    brightness = 1 + remaining * remaining * (RAINBOW_BRIGHTNESS - 1) /
                     (uint32_t(WIN_FADE_MS) * WIN_FADE_MS);
  }
  FastLED.setBrightness(brightness);
  fill_rainbow(leds, NUM_LEDS, gHue, 15);

  // Keep slots ahead of the sweep at their original neutral brightness, even
  // though the rainbow uses a higher global brightness.
  const uint8_t neutral = uint16_t(LightFeedback::NEUTRAL_WHITE) *
                          NORMAL_BRIGHTNESS / RAINBOW_BRIGHTNESS;
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    if (!LightFeedback::rainbowSlotVisible(i, elapsed)) {
      leds[i] = CRGB(neutral, neutral, neutral);
    }
  }
  showIfChanged();
}

// Light up specific LEDs (first, third, and fifth) - keeping this for testing
void lightSpecificLEDs() {
  // Clear all LEDs first
  FastLED.clear();
  
  // Light up the first, third, and fifth LEDs
  leds[0] = CRGB::Red;    // First LED (index 0) - Red
  leds[2] = CRGB::Green;  // Third LED (index 2) - Green
  leds[4] = CRGB::Blue;   // Fifth LED (index 4) - Blue
  
  // Update the LED strip
  showIfChanged();
}

// Set all LEDs to a specific color
void setAllLEDs(CRGB color) {
  fill_solid(leds, NUM_LEDS, color);
  showIfChanged();
}

// Set a specific LED to a color
void setLED(int index, CRGB color) {
  if (index >= 0 && index < NUM_LEDS) {
    leds[index] = color;
    showIfChanged();
  }
}

#endif // LIGHTING_H 
