#!/usr/bin/env bash
set -euo pipefail

SKETCH_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
STATE_FILE="$SKETCH_DIR/.usbasp-profile"
# MiniCore provides the ATmega328PB headers, interrupt vectors, and pin mapping.
# This target uses the internal 8 MHz oscillator, with no runtime clock divider.
FQBN="MiniCore:avr:328:variant=modelPB,clock=8MHz_internal,bootloader=no_bootloader,LTO=Os_flto"
DIAGNOSTIC="${PHYRDLE_UPLOAD_DIAGNOSTIC:-0}"
EXTRA_FLAGS=""
BUILD_DIR="$SKETCH_DIR/build/upload-usbasp"
VERIFY=true
NO_COMPILE=0
COMPILE_ONLY=0
args=()
for arg in "$@"; do
  case "$arg" in
    --no-verify) VERIFY=false ;;
    --no-compile) NO_COMPILE=1 ;;
    --compile-only) COMPILE_ONLY=1 ;;
    *) args+=("$arg") ;;
  esac
done
if [[ "$NO_COMPILE" == 1 && "$COMPILE_ONLY" == 1 ]]; then
  echo 'Choose either --compile-only or --no-compile.' >&2
  exit 2
fi
if [[ ${#args[@]} -gt 0 ]]; then set -- "${args[@]}"; else set --; fi
if [[ "$DIAGNOSTIC" == 1 ]]; then
  STATE_FILE="$SKETCH_DIR/.usbasp-diagnostic-profile"
  EXTRA_FLAGS=" -DPHYRDLE_RESISTOR_DIAGNOSTIC=1"
  BUILD_DIR="$SKETCH_DIR/build/upload-usbasp-diagnostic"
fi

# Derive CLI names from filenames (yageo_10k.h -> yageo-10k).
profile_names=()
profile_files=()
for file in "$SKETCH_DIR"/profiles/*.h; do
  [[ -f "$file" ]] || continue
  filename="${file##*/}"
  stem="${filename%.h}"
  if [[ ! "$stem" =~ ^[A-Za-z0-9_][A-Za-z0-9_-]*$ ]]; then
    printf 'Unsupported profile filename: %s (use letters, numbers, underscores or hyphens).\n' "$filename" >&2
    exit 2
  fi
  name="${stem//_/-}"
  for existing in "${profile_names[@]-}"; do
    if [[ "$existing" == "$name" ]]; then
      printf 'Duplicate profile CLI name: %s\n' "$name" >&2; exit 2
    fi
  done
  profile_names+=("$name")
  profile_files+=("$filename")
done
if [[ ${#profile_names[@]} -eq 0 ]]; then
  printf 'No .h profiles found in %s/profiles.\n' "$SKETCH_DIR" >&2; exit 2
fi

usage() {
  printf 'Usage: %s [PROFILE | --last | --list] [--compile-only | --no-compile] [--no-verify]\n' "${0##*/}"
  printf '%s\n' '--no-verify skips readback verification for this upload only.'
  printf '%s\n' '--compile-only saves a build without programming the board.'
  printf '%s\n' '--no-compile reuses the last compiled build for this mode without prompting.'
  printf 'Without arguments, choose a profile; Enter accepts the remembered choice.\n'
  printf 'Profiles discovered in profiles/:\n'
  printf '  %s\n' "${profile_names[@]}"
  printf 'Accepts a listed name, filename, or menu number. --last reuses the remembered profile.\n'
  printf 'Compiles for ATmega328PB at 8 MHz using MiniCore, uploads via USBasp at -B 0.5, then retries at 1, 5 and 10 if needed.\n'
}

find_profile() {
  local input="${1%.h}" i
  input="${input//_/-}"
  for ((i=0; i<${#profile_names[@]}; i++)); do
    if [[ "$input" == "${profile_names[$i]}" || "$input" == "$((i+1))" ]]; then
      selected_index="$i"; return 0
    fi
  done
  return 1
}

if [[ $# -gt 1 ]]; then usage >&2; exit 2; fi
case "${1:-}" in
  --help|-h) usage; exit 0 ;;
  --list) printf '%s\n' "${profile_names[@]}"; exit 0 ;;
esac
if [[ "$NO_COMPILE" == 1 ]]; then
  if [[ ! -f "$BUILD_DIR/arduino_sketch.ino.hex" || ! -f "$BUILD_DIR/profile" ]]; then
    printf 'No saved build for this mode. Run once without --no-compile first.\n' >&2
    exit 1
  fi
  if [[ ! -f "$BUILD_DIR/fqbn" || "$(cat "$BUILD_DIR/fqbn")" != "$FQBN" ]]; then
    printf 'Saved build does not match the ATmega328PB target. Run without --no-compile to rebuild.\n' >&2
    exit 1
  fi
  compiled_profile="$(cat "$BUILD_DIR/profile")"
  if [[ $# -eq 0 ]]; then set -- "$compiled_profile"; fi
fi
previous="${profile_names[0]}"
if find_profile yageo-10k; then previous=yageo-10k; fi
if [[ -f "$STATE_FILE" ]]; then
  saved="$(cat "$STATE_FILE")"
  if find_profile "$saved"; then
    previous="${profile_names[$selected_index]}"
  else
    printf 'Remembered profile %s is missing. Choose an available profile.\n' "$saved" >&2
    if [[ "${1:-}" == --last ]]; then exit 2; fi
  fi
fi

if [[ $# -eq 0 ]]; then
  printf 'Hardware profiles:\n'
  for ((i=0; i<${#profile_names[@]}; i++)); do
    printf '  %s) %s\n' "$((i+1))" "${profile_names[$i]}"
  done
  printf 'Choose number or name [%s]: ' "$previous"
  if ! IFS= read -r choice; then
    printf '\nNo selection received. Use --last or pass a profile name.\n' >&2
    exit 2
  fi
  choice="${choice:-$previous}"
elif [[ "$1" == --last ]]; then
  choice="$previous"
else
  choice="$1"
fi
if ! find_profile "$choice"; then
  printf 'Unknown profile: %s\n' "$choice" >&2
  usage >&2; exit 2
fi
choice="${profile_names[$selected_index]}"
profile_file="${profile_files[$selected_index]}"
command -v arduino-cli >/dev/null || { printf 'arduino-cli is required on PATH.\n' >&2; exit 1; }

if [[ "$DIAGNOSTIC" == 1 ]]; then printf 'Mode: resistor diagnostic\n'; fi
if [[ "$NO_COMPILE" == 1 ]]; then
  if [[ "$choice" != "$compiled_profile" ]]; then
    printf 'Saved build uses profile %s, not %s. Run without --no-compile to change profiles.\n' "$compiled_profile" "$choice" >&2
    exit 2
  fi
  printf 'Using last compiled build: %s\n' "$choice"
else
  if [[ "$DIAGNOSTIC" != 1 ]]; then
    python3 "$SKETCH_DIR/words/build_dictionary.py"
  fi
  # Select FastLED explicitly instead of depending on automatic library discovery.
  arduino_user_dir="$(arduino-cli config get directories.user)"
  fastled_dir=""
  for candidate in "$arduino_user_dir/libraries/FastLED" \
    "$HOME/Documents/Arduino/libraries/FastLED" "$HOME/Arduino/libraries/FastLED"; do
    if [[ -f "$candidate/src/FastLED.h" ]]; then
      fastled_dir="$candidate"
      break
    fi
  done
  if [[ -z "$fastled_dir" ]]; then
    printf 'FastLED was not found. Arduino sketchbook: %s\n' "$arduino_user_dir" >&2
    printf 'Install it with: arduino-cli lib install FastLED@3.10.2\n' >&2
    printf 'If already installed on macOS, check that your terminal can access the Arduino folder in Documents.\n' >&2
    exit 1
  fi
  if ! head -c 1 "$fastled_dir/src/FastLED.h" >/dev/null; then
    printf 'Cannot read FastLED at %s. Check folder permissions and terminal access to Documents.\n' "$fastled_dir" >&2
    exit 1
  fi
  printf 'FastLED library: %s\n' "$fastled_dir"
  # Keep dependency files at a stable path. Only publish output from a
  # successful build, so a compile error cannot corrupt --no-compile.
  CACHE_DIR="$BUILD_DIR-cache/$choice"
  mkdir -p "$CACHE_DIR"
  TEMP_BUILD="$(mktemp -d "$SKETCH_DIR/build/usbasp.XXXXXX")"
  trap 'rm -rf -- "$TEMP_BUILD"' EXIT
  printf 'Compiling %s for %s at 8 MHz...\n' "$choice" "$FQBN"
  TIMEFORMAT='Compile: %3R s'
  time arduino-cli compile --fqbn "$FQBN" \
    --library "$fastled_dir" \
    --build-property build.f_cpu=8000000L \
    --build-property "build.extra_flags=-DPHYRDLE_PROFILE_FILE=profiles/$profile_file$EXTRA_FLAGS" \
    --build-path "$CACHE_DIR" "$SKETCH_DIR"
  # MiniCore's export hook also writes a listing in the source directory.
  # Stage only the files needed by the programmer from the completed build.
  cp "$CACHE_DIR/arduino_sketch.ino.hex" "$CACHE_DIR/arduino_sketch.ino.eep" "$TEMP_BUILD/"
  printf '%s\n' "$choice" > "$TEMP_BUILD/profile"
  printf '%s\n' "$FQBN" > "$TEMP_BUILD/fqbn"
  rm -rf -- "$BUILD_DIR"
  mv -- "$TEMP_BUILD" "$BUILD_DIR"
fi
if [[ "$COMPILE_ONLY" == 1 ]]; then
  printf 'Build saved in %s\n' "$BUILD_DIR"
  exit 0
fi
TIMEFORMAT='Upload and verification: %3R s'
upload_status='verified'
verify_flag=--verify
if [[ "$VERIFY" == false ]]; then
  TIMEFORMAT='Upload without verification: %3R s'
  upload_status='completed without verification'
  verify_flag=--verify=false
  printf 'Warning: skipping flash readback verification for this upload.\n' >&2
fi

upload_firmware() {
  local period="$1"
  printf 'Uploading %s via USBasp (-B %s)...\n' "$choice" "$period"
  time arduino-cli upload --fqbn "$FQBN" --programmer usbasp \
    --upload-property "program.extra_params=-Pusb -B $period" \
    --input-dir "$BUILD_DIR" "$verify_flag" "$SKETCH_DIR"
}

# Try 8 MHz targets first, then slower clocks for factory CKDIV8 boards.
for period in 0.5 1 5 10; do
  if upload_firmware "$period"; then
    printf '%s\n' "$choice" > "$STATE_FILE"
    printf 'Upload %s at -B %s. Remembered profile: %s\n' "$upload_status" "$period" "$choice"
    # Fall back to the terminal bell if macOS audio is unavailable.
    afplay /System/Library/Sounds/Glass.aiff 2>/dev/null || printf '\a'
    exit 0
  else
    status=$?
    # Do not retry an interrupted upload or hide the final failure.
    if (( status >= 128 )) || [[ "$period" == 10 ]]; then exit "$status"; fi
    printf 'Upload failed at -B %s. Retrying at a slower ISP clock.\n' "$period" >&2
  fi
done
