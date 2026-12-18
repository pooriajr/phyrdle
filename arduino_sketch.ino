#include <avr/power.h>

// Default to dividing the Nano's 16 MHz crystal by two. The ATmega328PB USBasp
// build selects clock_div_1 for its internal 8 MHz oscillator. Set the clock
// before Arduino initializes so timers, serial, and FastLED agree with F_CPU.
#if F_CPU != 8000000L
#error "Phyrdle must be compiled with F_CPU=8000000L"
#endif

#ifndef PHYRDLE_CLOCK_PRESCALER
#define PHYRDLE_CLOCK_PRESCALER clock_div_2
#endif

void initClockPrescaler() __attribute__((naked, section(".init3"), used));
void initClockPrescaler() {
  clock_prescale_set(PHYRDLE_CLOCK_PRESCALER);
}

// LED strip selection:
//   false = 3-pin WS2812B strip on THREE_PIN_LED_DATA_PIN
//   true  = 4-pin APA102/DotStar-style strip with DI/CI pins below
#define USE_FOUR_PIN_LED_STRIP false
#define THREE_PIN_LED_DATA_PIN 2
#define FOUR_PIN_LED_DATA_PIN 11  // DI
#define FOUR_PIN_LED_CLOCK_PIN 13 // CI

#include "lighting.h" // Include the lighting header

constexpr unsigned long CHECK_INTERVAL = 5; // delay after each complete scan
Slot slots[] = {Slot(A0), Slot(A1), Slot(A2), Slot(A3), Slot(A6)};
constexpr int SLOT_COUNT = sizeof(slots) / sizeof(slots[0]);
static_assert(SLOT_COUNT == NUM_LEDS, "One LED per slot");

#include "resistor_diagnostic.h"

#if !defined(PHYRDLE_RESISTOR_DIAGNOSTIC) || !PHYRDLE_RESISTOR_DIAGNOSTIC

#include "gameplay.h"

#include "logging.h"
#include "rng_seed.h"

#define WIN_ANIMATION_INTERVAL 5 // Keep the rainbow entry sweep responsive
#define WIN_TIMEOUT 8000  // 8 seconds in milliseconds
#define LOG_INTERVAL 1000 // 1 second in milliseconds
#define ENABLE_RUNTIME_DIAGNOSTICS false

// Variables to track win state
bool diagnosticMode = false;
bool gameWon = false;
unsigned long winTimestamp = 0;
unsigned long lastLogTimestamp = 0; // For controlling log frequency

Dictionary dictionary;
String targetWord;

void setup() {
  // Show the normal idle frame while the random seed is collected.
  setupLighting();
  updateSlotLEDs(slots, SLOT_COUNT);

  analogReference(DEFAULT);
  Serial.begin(9600);
  Serial.print(F("Hardware profile: "));
  Serial.println(HARDWARE_PROFILE_NAME);

  if (debugAtPowerOn()) {
    diagnosticMode = true;
    fill_solid(leds, NUM_LEDS, CRGB::Blue);
    showIfChanged();
    delay(500);
    return;
  }

  seedRandomOnce();
  resetGame();
}

void loop() {
  if (diagnosticMode) {
    scanDiagnostic();
    delay(CHECK_INTERVAL);
    return;
  }

  // Current time
  unsigned long currentTime = millis();

  // Check if we're in a win state and if the timeout has elapsed
  if (gameWon && (currentTime - winTimestamp >= WIN_TIMEOUT)) {
    // Reset the game after win timeout
    resetGame();
    Serial.println("Game reset with new word after win!");
  }

  // If game is won, update with rainbow animation and skip the rest of the loop
  if (gameWon) {
    // Use the rainbow animation instead of the regular LED update
    updateRainbowAnimation(currentTime, winTimestamp);
    delay(WIN_ANIMATION_INTERVAL);
    return;
  }

  if (scanGuess(slots)) check_word();
  if (!gameWon) updateSlotLEDs(slots, SLOT_COUNT);

  // Log only once per second
  if (ENABLE_RUNTIME_DIAGNOSTICS &&
      currentTime - lastLogTimestamp >= LOG_INTERVAL) {
    // Print target word
    Serial.print("Target word: ");
    Serial.println(targetWord);

    // Use the logging function to print slot states and identified letters
    printSlotStates(slots, SLOT_COUNT);

    // Update the last log timestamp
    lastLogTimestamp = currentTime;
  }

  // Add a delay to avoid flooding the serial monitor
  delay(CHECK_INTERVAL);
}

void check_word() {
  char guess[WORD_LENGTH + 1] = {};
  for (int i = 0; i < WORD_LENGTH; ++i) guess[i] = slots[i].letter;
  const bool valid = dictionary.isValid(guess);

  if (scoreGuess(slots, targetWord, valid)) {
    gameWon = true;
    winTimestamp = millis();
    gHue = 0;
    lastRainbowFrameAt = winTimestamp;
    updateRainbowAnimation(winTimestamp, winTimestamp);
  }

  Serial.print(F("Word: "));
  Serial.print(guess);
  Serial.println(valid ? F(" - Status: VALID") : F(" - Status: INVALID"));
  if (gameWon) Serial.println(F("Game won! Resetting in 8 seconds..."));
}

// Function to reset the game with a new word
void resetGame() {
  // Reset game state
  gameWon = false;
  lightFeedback.reset();

  // Reset logging timestamp
  lastLogTimestamp = millis();

  // Reset LED brightness back to normal
  FastLED.setBrightness(NORMAL_BRIGHTNESS);

  // Pick a new target word. The RNG is seeded once in setup().
  targetWord = dictionary.randomWord();

  // Always log the new target word
  Serial.print("New target word: ");
  Serial.println(targetWord);

  // Reset all slots to EMPTY state
  for (int i = 0; i < SLOT_COUNT; i++) {
    slots[i].reset();
  }
}

#endif // PHYRDLE_RESISTOR_DIAGNOSTIC
