#include <avr/power.h>

// Use the internal 8 MHz oscillator without division before Arduino starts.
#if !defined(__AVR_ATmega328PB__) || F_CPU != 8000000L
#error "Select MiniCore ATmega328PB with the internal 8 MHz clock"
#endif

void initClockPrescaler() __attribute__((naked, section(".init3"), used));
void initClockPrescaler() {
  clock_prescale_set(clock_div_1);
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
#define LOG_INTERVAL 1000 // 1 second in milliseconds
#define ENABLE_RUNTIME_DIAGNOSTICS false

// Variables to track win state
bool diagnosticMode = false;
bool startupFading = true;
uint32_t startupStarted = 0;
bool gameWon = false;
unsigned long winTimestamp = 0;
unsigned long lastLogTimestamp = 0; // For controlling log frequency

Dictionary dictionary;
char targetWord[WORD_LENGTH + 1];

void setup() {
  setupLighting();
  updateStartupFade(slots, 0);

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
  // Start the ramp after seed collection so the first visible frame is dim.
  startupStarted = millis();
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
  if (gameWon && (currentTime - winTimestamp >= WIN_DURATION_MS)) {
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
  if (startupFading) {
    startupFading = updateStartupFade(slots, currentTime - startupStarted);
  }
  if (!gameWon && !startupFading) updateSlotLEDs(slots, SLOT_COUNT);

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
  resetGuess(slots);
  gameWon = false;
  lightFeedback.reset();

  // Reset logging timestamp
  lastLogTimestamp = millis();

  // Reset LED brightness back to normal
  FastLED.setBrightness(NORMAL_BRIGHTNESS);

  // Resume an unplayed target or draw the next one.
  dictionary.randomWord(targetWord);

  // Always log the new target word
  Serial.print("New target word: ");
  Serial.println(targetWord);
}

#endif // PHYRDLE_RESISTOR_DIAGNOSTIC
