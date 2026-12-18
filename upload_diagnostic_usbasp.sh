#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
if [[ "${1:-}" == --help || "${1:-}" == -h ]]; then
  printf 'Resistor diagnostic uploader (USBasp, ATmega328PB 8 MHz)\n'
  printf 'Usage: ./upload_diagnostic_usbasp.sh [PROFILE | --last | --list] [--compile-only | --no-compile] [--no-verify]\n'
  printf '%s\n' '--no-verify skips readback verification for this upload only.'
  printf '%s\n' '--compile-only saves a build without programming the board.'
  printf '%s\n' '--no-compile uploads the last compiled diagnostic build without prompting.'
  printf 'USBasp upload at -B 0.5 with fallback to 1, 5 and 10.\n'
  printf 'Profiles are discovered automatically from profiles/*.h; use --list to see them.\n'
  printf 'No arguments: profile picker; Enter recalls the last successful diagnostic profile.\n'
  printf 'Red: accepted instability or invalid. Yellow: edge or filtered noise. Green: stable.\n'
  printf 'Dim white: empty. Blue: settling. Wait for white between tiles.\n'
  exit 0
fi
export PHYRDLE_UPLOAD_DIAGNOSTIC=1
exec "$SCRIPT_DIR/upload_usbasp.sh" "$@"
