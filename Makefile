.PHONY: compile upload dictionary dictionary-check test-dictionary test-light-feedback
.DEFAULT_GOAL := compile

FQBN := arduino:avr:nano
PORT ?= /dev/cu.usbserial-10
CPU_FREQUENCY := 8000000L
TEST_CXX ?= c++

dictionary:
	python3 words/build_dictionary.py

dictionary-check:
	python3 words/build_dictionary.py --check

test-dictionary: dictionary-check
	python3 tests/test_answer_selection.py
	@set -e; test_binary=$$(mktemp /tmp/phyrdle-dictionary.XXXXXX); \
	trap 'rm -f "$$test_binary"' EXIT; \
	$(TEST_CXX) -O2 -std=c++17 -Wall -Wextra -pedantic -Itests/arduino_stub \
		tests/dictionary_test.cpp src/wordset/WordSet.cpp -o "$$test_binary"; \
	"$$test_binary"

test-light-feedback:
	@set -e; test_binary=$$(mktemp /tmp/tactle-light-feedback.XXXXXX); \
	trap 'rm -f "$$test_binary"' EXIT; \
	$(TEST_CXX) -std=c++11 -Wall -Wextra -Werror -pedantic \
		tests/light_feedback_test.cpp -o "$$test_binary"; \
	"$$test_binary"

compile: dictionary
	arduino-cli compile --fqbn $(FQBN) --build-property build.f_cpu=$(CPU_FREQUENCY) arduino_sketch.ino

upload: compile
	arduino-cli upload --port $(PORT) --fqbn $(FQBN) arduino_sketch.ino

.PHONY: test test-input test-calibration test-gameplay
test: test-dictionary test-light-feedback test-input test-calibration test-gameplay

test-calibration:
	python3 tests/test_profile_calibration.py

test-input:
	@set -e; test_binary=$$(mktemp /tmp/tactle-input.XXXXXX); \
	trap 'rm -f "$$test_binary"' EXIT; \
	for source in tests/adc_average_test.cpp tests/stable_letter_test.cpp; do \
		$(TEST_CXX) -std=c++17 -Wall -Wextra -pedantic "$$source" -o "$$test_binary"; \
		"$$test_binary"; echo "$$source passed"; \
	done

test-gameplay:
	@set -e; test_binary=$$(mktemp /tmp/tactle-gameplay.XXXXXX); \
	trap 'rm -f "$$test_binary"' EXIT; \
	$(TEST_CXX) -std=c++17 -Wall -Wextra -pedantic -Itests/arduino_stub \
		tests/gameplay_test.cpp src/wordset/WordSet.cpp -o "$$test_binary"; \
	"$$test_binary"; echo "Gameplay tests passed"

.PHONY: test-diagnostic
test: test-diagnostic
test-diagnostic:
	@set -e; test_binary=$$(mktemp /tmp/tactle-diagnostic.XXXXXX); \
	trap 'rm -f "$$test_binary"' EXIT; \
	for profile in profiles/*.h; do \
		$(TEST_CXX) -std=c++17 -Wall -Wextra -pedantic -Itests/arduino_stub \
			-DPHYRDLE_PROFILE_FILE=$$profile tests/diagnostic_test.cpp -o "$$test_binary"; \
		"$$test_binary"; \
	done
